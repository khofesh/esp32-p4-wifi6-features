/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Boot sequence: info line -> credentials -> co-processor -> boot run ->
 * summary -> REPL. The main task is 10 KiB, priority 1, pinned to CPU0 by
 * CONFIG_ESP_MAIN_TASK_AFFINITY_CPU0 (research R11).
 */
#include <stdio.h>

#include "check_audio.h"
#include "check_storage.h"
#include "check_wifi.h"
#include "cred_store.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hwc.h"
#include "hwc_console.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "app_main";

#ifdef CONFIG_HWC_CHECK_STORAGE
#define HWC_STORAGE_ENABLED true
#else
#define HWC_STORAGE_ENABLED false
#endif
#ifdef CONFIG_HWC_CHECK_WIFI
#define HWC_WIFI_ENABLED true
#else
#define HWC_WIFI_ENABLED false
#endif
#ifdef CONFIG_HWC_CHECK_AUDIO
#define HWC_AUDIO_ENABLED true
#else
#define HWC_AUDIO_ENABLED false
#endif

#if CONFIG_HWC_TEST_SENTINEL
void hwc_test_sentinel_provision(void);
#endif

static void print_cred_state(void)
{
    cred_status_t status;
    if (cred_store_open() == ESP_OK && cred_store_status(&status) == CRED_OK) {
        if (status.state == CRED_STATE_PROVISIONED) {
            hwc_print_info("cred_state=provisioned ssid=\"%s\"", status.ssid);
            return;
        }
        if (status.state == CRED_STATE_NOT_PROVISIONED) {
            hwc_print_info("cred_state=not_provisioned");
            ESP_LOGW(TAG, "Wi-Fi credentials not provisioned: run 'wifi_set' in your own terminal "
                          "(see docs/provisioning.md)");
            return;
        }
        hwc_print_info("cred_state=unavailable");
        ESP_LOGW(TAG, "secure credential storage unavailable: %s",
                 cred_unavailable_cause_text(status.cause));
        return;
    }

    hwc_print_info("cred_state=unavailable");
    cred_status_t fallback;
    if (cred_store_status(&fallback) == CRED_OK) {
        ESP_LOGW(TAG, "secure credential storage unavailable: %s",
                 cred_unavailable_cause_text(fallback.cause));
    }
}

static void register_checks(void)
{
    hwc_check_t storage = {
        .name = "storage",
        .enabled = HWC_STORAGE_ENABLED,
        .timeout_ms = 10000,
        .run = storage_check_run,
    };
    hwc_check_t wifi = {
        .name = "wifi",
        .enabled = HWC_WIFI_ENABLED,
        .timeout_ms = 30000,
        .run = wifi_check_run,
    };
    hwc_check_t audio = {
        .name = "audio",
        .enabled = HWC_AUDIO_ENABLED,
        .timeout_ms = 15000,
        .run = audio_check_run,
    };
    hwc_register(&storage);
    hwc_register(&wifi);
    hwc_register(&audio);
}

void app_main(void)
{
    hwc_print_info("proto=1");

    // Plain default NVS (no secrets, no encryption autogenerate path). The
    // encrypted wifi_cred partition is opened separately by cred_store.
    esp_err_t nvs_err = nvs_flash_init_partition("nvs");
    if (nvs_err != ESP_OK && nvs_err != ESP_ERR_NVS_NO_FREE_PAGES &&
        nvs_err != ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "plain nvs init: %s", esp_err_to_name(nvs_err));
    }

    print_cred_state();

#if CONFIG_HWC_TEST_SENTINEL
    hwc_test_sentinel_provision();
#endif

#if CONFIG_HWC_CHECK_WIFI
    // Hosted bring-up happens before the boot storage check; both use the
    // shared SDMMC controller (research R12).
    if (wifi_hosted_init_once() == ESP_OK) {
        wifi_hosted_refresh_fw_version();
    }
#endif
    hwc_print_info("coproc_fw=%s", wifi_hosted_fw_version());

    register_checks();

    hwc_run_t run;
    if (hwc_run_all(HWC_TRIGGER_BOOT, &run)) {
        hwc_print_info("stack_hwm task=main bytes=%u", (unsigned)uxTaskGetStackHighWaterMark(NULL));
    }

    // hwc_console_start() prints HWC:READY only after the console UART driver
    // is installed, so a harness cannot lose the first command in the gap.
    hwc_console_start();

    // The REPL task keeps running; app_main idles.
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
