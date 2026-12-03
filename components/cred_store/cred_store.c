/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Encrypted, write-only Wi-Fi credential store. See research R2/R8.
 */
#include "cred_store.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_efuse.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "nvs_sec_provider.h"
#include "sdkconfig.h"

static const char *TAG = "cred_store";

_Static_assert(CONFIG_HWC_CRED_HMAC_KEY_BLOCK == CONFIG_NVS_SEC_HMAC_EFUSE_KEY_ID,
               "HWC_CRED_HMAC_KEY_BLOCK must equal NVS_SEC_HMAC_EFUSE_KEY_ID");

#define CRED_PARTITION "wifi_cred"
#define CRED_NAMESPACE "hwc_wifi"
#define CRED_KEY "cred"
#define CRED_BLOB_VERSION 1

typedef struct __attribute__((packed)) {
    uint8_t version;
    uint8_t ssid_len;
    uint8_t ssid[CRED_SSID_MAX];
    uint8_t pass_len;
    char pass[CRED_PASS_MAX];
} cred_blob_t;

typedef struct {
    cred_state_t state;
    cred_unavailable_cause_t cause;
    bool opened;
    nvs_handle_t handle;
    char ssid[CRED_SSID_MAX + 1];
    bool password_set;
} store_t;

static store_t s_store = {
    .state = CRED_STATE_UNAVAILABLE,
    .cause = CRED_UNAVAILABLE_STORAGE,
};

static void wipe(void *buf, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *)buf;
    while (len-- > 0) {
        *p++ = 0;
    }
}

static void set_unavailable(cred_unavailable_cause_t cause)
{
    s_store.state = CRED_STATE_UNAVAILABLE;
    s_store.cause = cause;
    s_store.opened = true;
    s_store.password_set = false;
    s_store.ssid[0] = '\0';
}

static cred_error_t refresh_from_blob(void)
{
    cred_blob_t blob;
    size_t len = sizeof(blob);
    esp_err_t err = nvs_get_blob(s_store.handle, CRED_KEY, &blob, &len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_store.state = CRED_STATE_NOT_PROVISIONED;
        s_store.password_set = false;
        s_store.ssid[0] = '\0';
        return CRED_OK;
    }
    if (err != ESP_OK || len != sizeof(blob)) {
        ESP_LOGE(TAG, "credential blob read failed: %s (len=%u)", esp_err_to_name(err),
                 (unsigned)len);
        s_store.state = CRED_STATE_NOT_PROVISIONED;
        s_store.password_set = false;
        s_store.ssid[0] = '\0';
        wipe(&blob, sizeof(blob));
        return CRED_OK;
    }
    if (blob.version != CRED_BLOB_VERSION || blob.ssid_len == 0 || blob.ssid_len > CRED_SSID_MAX ||
        blob.pass_len < CRED_PASS_MIN || blob.pass_len > CRED_PASS_MAX) {
        ESP_LOGE(TAG, "unsupported credential record (version=%u)", blob.version);
        s_store.state = CRED_STATE_NOT_PROVISIONED;
        s_store.password_set = false;
        s_store.ssid[0] = '\0';
        wipe(&blob, sizeof(blob));
        return CRED_OK;
    }

    memcpy(s_store.ssid, blob.ssid, blob.ssid_len);
    s_store.ssid[blob.ssid_len] = '\0';
    s_store.password_set = true;
    s_store.state = CRED_STATE_PROVISIONED;
    wipe(&blob, sizeof(blob));
    return CRED_OK;
}

esp_err_t cred_store_open(void)
{
    if (s_store.opened) {
        return s_store.state == CRED_STATE_UNAVAILABLE ? ESP_ERR_INVALID_STATE : ESP_OK;
    }

    esp_efuse_block_t block = (esp_efuse_block_t)(EFUSE_BLK_KEY0 + CONFIG_HWC_CRED_HMAC_KEY_BLOCK);
    if (esp_efuse_get_key_purpose(block) != ESP_EFUSE_KEY_PURPOSE_HMAC_UP) {
        ESP_LOGW(TAG, "eFuse key block %d is not an HMAC_UP key: one-time setup not done",
                 CONFIG_HWC_CRED_HMAC_KEY_BLOCK);
        set_unavailable(CRED_UNAVAILABLE_ONE_TIME_SETUP);
        return ESP_ERR_NOT_FOUND;
    }

    nvs_sec_config_hmac_t scheme_cfg = {
        .hmac_key_id = (hmac_key_id_t)CONFIG_HWC_CRED_HMAC_KEY_BLOCK,
    };
    nvs_sec_scheme_t *scheme = NULL;
    esp_err_t err = nvs_sec_provider_register_hmac(&scheme_cfg, &scheme);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_sec_provider_register_hmac failed: %s", esp_err_to_name(err));
        set_unavailable(CRED_UNAVAILABLE_STORAGE);
        return err;
    }

    nvs_sec_cfg_t sec_cfg;
    memset(&sec_cfg, 0, sizeof(sec_cfg));
    err = nvs_flash_read_security_cfg_v2(scheme, &sec_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "reading NVS security config failed: %s", esp_err_to_name(err));
        set_unavailable(CRED_UNAVAILABLE_STORAGE);
        return err;
    }

    err = nvs_flash_secure_init_partition(CRED_PARTITION, &sec_cfg);
    wipe(&sec_cfg, sizeof(sec_cfg));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "opening encrypted partition failed: %s", esp_err_to_name(err));
        set_unavailable(CRED_UNAVAILABLE_STORAGE);
        return err;
    }

    err = nvs_open(CRED_NAMESPACE, NVS_READWRITE, &s_store.handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open(%s) failed: %s", CRED_NAMESPACE, esp_err_to_name(err));
        set_unavailable(CRED_UNAVAILABLE_STORAGE);
        return err;
    }

    s_store.opened = true;
    s_store.cause = CRED_UNAVAILABLE_NONE;
    refresh_from_blob();
    ESP_LOGI(TAG, "credential store open, state=%s", cred_state_name(s_store.state));
    return ESP_OK;
}

cred_error_t cred_store_set(const char *ssid, size_t ssid_len, const char *pass)
{
    if (cred_store_open() != ESP_OK || s_store.state == CRED_STATE_UNAVAILABLE) {
        return CRED_E_STORAGE;
    }

    cred_error_t validation = cred_validate_ssid(ssid, ssid_len);
    if (validation != CRED_OK) {
        return validation;
    }
    size_t pass_len = pass != NULL ? strlen(pass) : 0;
    validation = cred_validate_pass(pass, pass_len);
    if (validation != CRED_OK) {
        return validation;
    }

    cred_blob_t blob;
    memset(&blob, 0, sizeof(blob));
    blob.version = CRED_BLOB_VERSION;
    blob.ssid_len = (uint8_t)ssid_len;
    memcpy(blob.ssid, ssid, ssid_len);
    blob.pass_len = (uint8_t)pass_len;
    memcpy(blob.pass, pass, pass_len);

    esp_err_t err = nvs_set_blob(s_store.handle, CRED_KEY, &blob, sizeof(blob));
    if (err == ESP_OK) {
        err = nvs_commit(s_store.handle);
    }
    wipe(&blob, sizeof(blob));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "storing credentials failed: %s", esp_err_to_name(err));
        return CRED_E_STORAGE;
    }

    memcpy(s_store.ssid, ssid, ssid_len);
    s_store.ssid[ssid_len] = '\0';
    s_store.password_set = true;
    s_store.state = CRED_STATE_PROVISIONED;
    ESP_LOGI(TAG, "credentials stored (ssid length %u)", (unsigned)ssid_len);
    return CRED_OK;
}

cred_error_t cred_store_erase(void)
{
    if (cred_store_open() != ESP_OK || s_store.state == CRED_STATE_UNAVAILABLE) {
        return CRED_E_STORAGE;
    }

    esp_err_t err = nvs_erase_key(s_store.handle, CRED_KEY);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = ESP_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(s_store.handle);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "erasing credentials failed: %s", esp_err_to_name(err));
        return CRED_E_STORAGE;
    }

    s_store.state = CRED_STATE_NOT_PROVISIONED;
    s_store.password_set = false;
    s_store.ssid[0] = '\0';
    ESP_LOGI(TAG, "credentials erased");
    return CRED_OK;
}

cred_error_t cred_store_status(cred_status_t *status)
{
    if (status == NULL) {
        return CRED_E_STORAGE;
    }
    memset(status, 0, sizeof(*status));

    if (cred_store_open() != ESP_OK && s_store.state == CRED_STATE_UNAVAILABLE) {
        status->state = CRED_STATE_UNAVAILABLE;
        status->cause = s_store.cause;
        return CRED_OK;
    }

    status->state = s_store.state;
    status->cause = s_store.cause;
    status->password_set = s_store.password_set;
    if (s_store.state == CRED_STATE_PROVISIONED) {
        snprintf(status->ssid, sizeof(status->ssid), "%s", s_store.ssid);
    }
    return CRED_OK;
}

cred_error_t cred_store_apply_to_wifi_config(wifi_config_t *config)
{
    if (config == NULL) {
        return CRED_E_STORAGE;
    }
    if (cred_store_open() != ESP_OK || s_store.state == CRED_STATE_UNAVAILABLE) {
        return CRED_E_STORAGE;
    }
    if (s_store.state != CRED_STATE_PROVISIONED) {
        return CRED_E_NOT_PROVISIONED;
    }

    cred_blob_t blob;
    size_t len = sizeof(blob);
    esp_err_t err = nvs_get_blob(s_store.handle, CRED_KEY, &blob, &len);
    if (err != ESP_OK || len != sizeof(blob) || blob.version != CRED_BLOB_VERSION ||
        blob.ssid_len == 0 || blob.ssid_len > CRED_SSID_MAX || blob.pass_len < CRED_PASS_MIN ||
        blob.pass_len > CRED_PASS_MAX) {
        wipe(&blob, sizeof(blob));
        return CRED_E_STORAGE;
    }

    memset(&config->sta, 0, sizeof(config->sta));
    memcpy(config->sta.ssid, blob.ssid, blob.ssid_len);
    if (blob.ssid_len < CRED_SSID_MAX) {
        config->sta.ssid[blob.ssid_len] = '\0';
    }
    memcpy(config->sta.password, blob.pass, blob.pass_len);
    config->sta.password[blob.pass_len] = '\0';

    wipe(&blob, sizeof(blob));
    return CRED_OK;
}
