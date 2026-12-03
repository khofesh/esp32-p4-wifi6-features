/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * One-time esp_hosted/esp_wifi bring-up and co-processor firmware reporting.
 */
#include "check_wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_hosted.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "wifi_hosted";

static bool s_initialized;
static esp_netif_t *s_sta_netif;
static char s_fw_version[24] = "unavailable";

esp_err_t wifi_hosted_init_once(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_netif_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "esp_event_loop_create_default failed: %s", esp_err_to_name(err));
        return err;
    }

    s_sta_netif = esp_netif_create_default_wifi_sta();
    if (s_sta_netif == NULL) {
        ESP_LOGE(TAG, "esp_netif_create_default_wifi_sta failed");
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&cfg);
    if (err == ESP_ERR_NVS_NOT_INITIALIZED) {
        // Plain default NVS path; no encrypted autogenerate path (research R2).
        esp_err_t nvs_err = nvs_flash_init_partition("nvs");
        if (nvs_err != ESP_OK) {
            ESP_LOGW(TAG, "plain nvs init failed: %s", esp_err_to_name(nvs_err));
        }
        err = esp_wifi_init(&cfg);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_mode failed: %s", esp_err_to_name(err));
        return err;
    }
    err = esp_wifi_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_start failed: %s", esp_err_to_name(err));
        return err;
    }

    s_initialized = true;
    ESP_LOGI(TAG, "Wi-Fi remote initialised through esp_hosted");
    return ESP_OK;
}

esp_err_t wifi_hosted_refresh_fw_version(void)
{
    esp_hosted_coprocessor_fwver_t version;
    memset(&version, 0, sizeof(version));

    // The RPC has a one-second response timeout, so this cannot hang.
    esp_err_t err = esp_hosted_get_coprocessor_fwversion(&version);
    if (err != ESP_OK) {
        snprintf(s_fw_version, sizeof(s_fw_version), "unavailable");
        return err;
    }

    snprintf(s_fw_version, sizeof(s_fw_version), "%u.%u.%u", (unsigned)version.major1,
             (unsigned)version.minor1, (unsigned)version.patch1);
    ESP_LOGI(TAG, "co-processor firmware %s", s_fw_version);
    return ESP_OK;
}

const char *wifi_hosted_fw_version(void)
{
    return s_fw_version;
}
