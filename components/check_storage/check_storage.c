/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * SD card check: detect, mount, write -> rename -> read -> verify -> delete,
 * unmount. Never formats unless explicitly configured, never aborts.
 */
#include "check_storage.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "board.h"
#include "driver/sdmmc_host.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sd_protocol_defs.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#include "sdkconfig.h"
#include "sdmmc_cmd.h"
#include "storage_errmap.h"

static const char *TAG = "check_storage";

#define MOUNT_POINT "/sdcard"
#define TEST_FILE MOUNT_POINT "/hwc_test.txt"
#define RENAMED_FILE MOUNT_POINT "/hwc_test.ren"
#define TEST_SIZE 512
#define DMA_ALIGNMENT 128

static uint32_t s_write_counter;

static hwc_result_t fail(hwc_report_t *report, hwc_reason_t reason, const char *text)
{
    report->result = HWC_FAIL;
    report->reason = reason;
    snprintf(report->detail, sizeof(report->detail), "%s", text);
    return HWC_FAIL;
}

static void fill_pattern(uint8_t *buffer, uint32_t counter)
{
    for (size_t i = 0; i < TEST_SIZE; i++) {
        buffer[i] = (uint8_t)((i * 31u) ^ (counter * 7u) ^ 0xA5u);
    }
}

static void format_card_detail(char *out, size_t out_len, const sdmmc_card_t *card)
{
    uint64_t bytes = (uint64_t)card->csd.capacity * (uint64_t)card->csd.sector_size;
    double gib = (double)bytes / (1024.0 * 1024.0 * 1024.0);
    const char *type;
    if (card->is_mmc) {
        type = "MMC";
    } else if ((card->ocr & SD_OCR_SDHC_CAP) != 0) {
        type = bytes > (64ULL * 1024ULL * 1024ULL * 1024ULL) ? "SDXC" : "SDHC";
    } else {
        type = "SDSC";
    }
    snprintf(out, out_len, "SD %s %s %.1fGB %dMHz %u-bit", type, card->cid.name, gib,
             card->real_freq_khz / 1000, (unsigned)(1U << card->log_bus_width));
}

hwc_result_t storage_check_run(hwc_report_t *report)
{
    sd_pwr_ctrl_handle_t ldo = NULL;
    sdmmc_card_t *card = NULL;
    uint8_t *dma_buffer = NULL;
    FILE *file = NULL;
    hwc_result_t result = HWC_FAIL;
    hwc_reason_t reason = HWC_REASON_NO_CARD;

    sd_pwr_ctrl_ldo_config_t ldo_config = {
        .ldo_chan_id = (uint8_t)board_sd_ldo_channel(),
    };
    esp_err_t err = sd_pwr_ctrl_new_on_chip_ldo(&ldo_config, &ldo);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "on-chip LDO init failed: %s", esp_err_to_name(err));
        fail(report, HWC_REASON_MOUNT_FAILED, "card power control init failed");
        return HWC_FAIL;
    }

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.slot = SDMMC_HOST_SLOT_0;
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;
    host.init = board_sdmmc_host_acquire;
    host.pwr_ctrl_handle = ldo;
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
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    err = esp_vfs_fat_sdmmc_mount(MOUNT_POINT, &host, &slot, &mount_config, &card);
    if (err != ESP_OK) {
        reason = storage_map_mount_error(err);
        ESP_LOGE(TAG, "mount failed (%s): %s", esp_err_to_name(err), hwc_reason_token(reason));
        // Only release slot 0; the host controller is shared with esp_hosted.
        fail(report, reason,
             reason == HWC_REASON_NO_CARD ? "no card detected"
                                          : "mount failed / unsupported filesystem");
        goto cleanup;
    }

    char card_detail[HWC_DETAIL_MAX];
    format_card_detail(card_detail, sizeof(card_detail), card);

    uint8_t expected[TEST_SIZE];
    fill_pattern(expected, s_write_counter++);

    dma_buffer =
        heap_caps_aligned_alloc(DMA_ALIGNMENT, TEST_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (dma_buffer == NULL) {
        fail(report, HWC_REASON_WRITE_FAILED, "DMA buffer allocation failed");
        goto cleanup;
    }
    memcpy(dma_buffer, expected, TEST_SIZE);

    unlink(RENAMED_FILE);
    errno = 0;
    file = fopen(TEST_FILE, "wb");
    if (file == NULL) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "opening test file for write failed");
        goto cleanup;
    }
    size_t written = fwrite(dma_buffer, 1, TEST_SIZE, file);
    if (written != TEST_SIZE || fflush(file) != 0) {
        int saved_errno = errno;
        reason = storage_map_file_errno(saved_errno, true);
        fclose(file);
        file = NULL;
        fail(report, reason, "writing test file failed");
        goto cleanup;
    }
    fclose(file);
    file = NULL;

    if (rename(TEST_FILE, RENAMED_FILE) != 0) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "renaming test file failed");
        goto cleanup;
    }

    memset(dma_buffer, 0, TEST_SIZE);
    errno = 0;
    file = fopen(RENAMED_FILE, "rb");
    if (file == NULL) {
        reason = storage_map_file_errno(errno, false);
        fail(report, reason, "opening test file for read failed");
        goto cleanup;
    }
    size_t read_back = fread(dma_buffer, 1, TEST_SIZE, file);
    fclose(file);
    file = NULL;
    if (read_back != TEST_SIZE) {
        fail(report, HWC_REASON_READ_FAILED, "short read");
        goto cleanup;
    }
    if (memcmp(expected, dma_buffer, TEST_SIZE) != 0) {
        fail(report, HWC_REASON_DATA_MISMATCH, "read-back data differs");
        goto cleanup;
    }

    if (unlink(RENAMED_FILE) != 0) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "deleting test file failed");
        goto cleanup;
    }

    result = HWC_PASS;
    reason = HWC_REASON_NONE;
    snprintf(report->detail, sizeof(report->detail), "%s", card_detail);
    ESP_LOGI(TAG, "storage check passed: %s", card_detail);

cleanup:
    if (file != NULL) {
        fclose(file);
    }
    if (dma_buffer != NULL) {
        heap_caps_free(dma_buffer);
    }
    if (card != NULL) {
        // The slot-only release intentionally keeps slot 1 (esp_hosted) alive.
        // IDF's sd_host_del_sdmmc_controller() logs an ERROR for that expected
        // condition even though sdmmc_host_deinit_slot() converts it to ESP_OK.
        esp_log_level_t sd_host_level = esp_log_level_get("SD_HOST");
        esp_log_level_set("SD_HOST", ESP_LOG_NONE);
        esp_err_t unmount_err = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
        esp_log_level_set("SD_HOST", sd_host_level);
        if (unmount_err != ESP_OK) {
            ESP_LOGW(TAG, "unmount failed: %s", esp_err_to_name(unmount_err));
        }
    }
    if (ldo != NULL) {
        sd_pwr_ctrl_del_on_chip_ldo(ldo);
    }

    if (result == HWC_PASS) {
        report->result = HWC_PASS;
        report->reason = HWC_REASON_NONE;
    }
    // Failure paths already set result/reason/detail through fail().
    return report->result;
}
