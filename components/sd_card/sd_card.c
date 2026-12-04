/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * SD card lifetime extracted from the storage check. The SDMMC controller is
 * shared with esp_hosted (slot 1), so only slot 0 is ever released.
 */
#include "sd_card.h"

#include <stdio.h>
#include <string.h>

#include "board.h"
#include "driver/sdmmc_host.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "freertos/semphr.h"
#include "sd_protocol_defs.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"

static const char *TAG = "sd_card";

static SemaphoreHandle_t s_state_mutex;
static SemaphoreHandle_t s_use_mutex;
static bool s_locks_ready;
static bool s_mounted;
static sdmmc_card_t *s_card;
static sd_pwr_ctrl_handle_t s_ldo;
static char s_last_error[48];

static void ensure_locks(void)
{
    if (!s_locks_ready) {
        s_state_mutex = xSemaphoreCreateMutex();
        s_use_mutex = xSemaphoreCreateMutex();
        s_locks_ready = s_state_mutex != NULL && s_use_mutex != NULL;
    }
}

static esp_err_t mount_locked(void)
{
    if (s_mounted) {
        return ESP_OK;
    }

    sd_pwr_ctrl_ldo_config_t ldo_config = {
        .ldo_chan_id = (uint8_t)board_sd_ldo_channel(),
    };
    esp_err_t err = sd_pwr_ctrl_new_on_chip_ldo(&ldo_config, &s_ldo);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "on-chip LDO init failed: %s", esp_err_to_name(err));
        snprintf(s_last_error, sizeof(s_last_error), "card power control init failed");
        s_ldo = NULL;
        return err;
    }

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.slot = SDMMC_HOST_SLOT_0;
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;
    host.init = board_sdmmc_host_acquire;
    host.pwr_ctrl_handle = s_ldo;
#ifdef SDMMC_HOST_FLAG_DEINIT_ARG
    host.flags |= SDMMC_HOST_FLAG_DEINIT_ARG;
    host.deinit_p = sdmmc_host_deinit_slot;
#endif

    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
#ifdef CONFIG_SOC_SDMMC_USE_GPIO_MATRIX
    slot.clk = board_pin_get(BOARD_PIN_SD_CLK);
    slot.cmd = board_pin_get(BOARD_PIN_SD_CMD);
    slot.d0 = board_pin_get(BOARD_PIN_SD_D0);
    slot.d1 = board_pin_get(BOARD_PIN_SD_D1);
    slot.d2 = board_pin_get(BOARD_PIN_SD_D2);
    slot.d3 = board_pin_get(BOARD_PIN_SD_D3);
#endif

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
#ifdef CONFIG_HWC_STORAGE_FORMAT_IF_MOUNT_FAILED
        .format_if_mount_failed = true,
#else
        .format_if_mount_failed = false,
#endif
        .max_files = 8,
        .allocation_unit_size = 16 * 1024,
    };

    err = esp_vfs_fat_sdmmc_mount(SD_CARD_MOUNT_POINT, &host, &slot, &mount_config, &s_card);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mount failed: %s", esp_err_to_name(err));
        sd_pwr_ctrl_del_on_chip_ldo(s_ldo);
        s_ldo = NULL;
        s_card = NULL;
        return err;
    }
    s_mounted = true;
    ESP_LOGI(TAG, "card mounted at %s", SD_CARD_MOUNT_POINT);
    return ESP_OK;
}

static esp_err_t unmount_locked(void)
{
    if (!s_mounted || s_card == NULL) {
        return ESP_OK;
    }

    // The slot-only release intentionally keeps slot 1 (esp_hosted) alive.
    // IDF's sd_host_del_sdmmc_controller() logs an ERROR for that expected
    // condition even though sdmmc_host_deinit_slot() converts it to ESP_OK.
    esp_log_level_t sd_host_level = esp_log_level_get("SD_HOST");
    esp_log_level_set("SD_HOST", ESP_LOG_NONE);
    esp_err_t err = esp_vfs_fat_sdcard_unmount(SD_CARD_MOUNT_POINT, s_card);
    esp_log_level_set("SD_HOST", sd_host_level);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "unmount failed: %s", esp_err_to_name(err));
    }

    if (s_ldo != NULL) {
        sd_pwr_ctrl_del_on_chip_ldo(s_ldo);
        s_ldo = NULL;
    }
    s_card = NULL;
    s_mounted = false;
    ESP_LOGI(TAG, "card unmounted");
    return err;
}

esp_err_t sd_card_mount(void)
{
    return sd_card_ensure();
}

esp_err_t sd_card_ensure(void)
{
    ensure_locks();
    if (!s_locks_ready) {
        return ESP_ERR_NO_MEM;
    }

    xSemaphoreTake(s_use_mutex, portMAX_DELAY);
    xSemaphoreTake(s_state_mutex, portMAX_DELAY);
    s_last_error[0] = '\0';
    esp_err_t err = ESP_OK;
    if (s_mounted) {
        err = sdmmc_get_status(s_card);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "card status failed: %s; remounting", esp_err_to_name(err));
            unmount_locked();
        }
    }
    if (!s_mounted) {
        err = mount_locked();
    }
    xSemaphoreGive(s_state_mutex);
    xSemaphoreGive(s_use_mutex);
    return err;
}

esp_err_t sd_card_unmount(void)
{
    ensure_locks();
    if (!s_locks_ready) {
        return ESP_ERR_NO_MEM;
    }

    xSemaphoreTake(s_use_mutex, portMAX_DELAY);
    xSemaphoreTake(s_state_mutex, portMAX_DELAY);
    esp_err_t err = unmount_locked();
    xSemaphoreGive(s_state_mutex);
    xSemaphoreGive(s_use_mutex);
    return err;
}

bool sd_card_is_mounted(void)
{
    if (s_state_mutex == NULL) {
        return s_mounted;
    }
    xSemaphoreTake(s_state_mutex, portMAX_DELAY);
    bool mounted = s_mounted;
    xSemaphoreGive(s_state_mutex);
    return mounted;
}

const char *sd_card_mount_point(void)
{
    return SD_CARD_MOUNT_POINT;
}

const char *sd_card_fatfs_drive(void)
{
    return SD_CARD_FATFS_DRIVE;
}

const char *sd_card_last_error(void)
{
    return s_last_error;
}

sdmmc_card_t *sd_card_handle(void)
{
    return s_card;
}

esp_err_t sd_card_lock(TickType_t wait)
{
    ensure_locks();
    if (!s_locks_ready) {
        return ESP_ERR_NO_MEM;
    }
    return xSemaphoreTake(s_use_mutex, wait) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

void sd_card_unlock(void)
{
    if (s_use_mutex != NULL) {
        xSemaphoreGive(s_use_mutex);
    }
}
