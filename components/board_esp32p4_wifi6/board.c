/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target-only board services. The pin data itself lives in board_pins.c so it
 * can be unit-tested on the Linux host.
 */
#include "board.h"

#include "driver/sdmmc_host.h"
#include "esp_log.h"

static const char *TAG = "board";

esp_err_t board_sdmmc_host_acquire(void)
{
    static bool s_host_acquired;

    if (s_host_acquired) {
        return ESP_OK;
    }

    esp_err_t err = sdmmc_host_init();
    if (err == ESP_OK || err == ESP_ERR_INVALID_STATE) {
        // ESP_ERR_INVALID_STATE means esp_hosted already brought the shared
        // controller up. That is success for us (research R12).
        s_host_acquired = true;
        ESP_LOGI(TAG, "SDMMC host acquired (shared with esp_hosted)");
        return ESP_OK;
    }
    ESP_LOGE(TAG, "sdmmc_host_init failed: %s", esp_err_to_name(err));
    return err;
}
