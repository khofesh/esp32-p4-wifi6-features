/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Test-only sentinel provisioning. This build OVERWRITES the stored
 * credentials with an obviously fake record so the harness can prove that no
 * part of a password ever reaches the serial capture. NEVER use it with real
 * credentials.
 */
#include "cred_store.h"
#include "esp_log.h"
#include "sdkconfig.h"

#if CONFIG_HWC_TEST_SENTINEL

static const char *TAG = "test_sentinel";

#define SENTINEL_SSID "hwc-sentinel-do-not-use"
#define SENTINEL_PASS "SENTINEL-PASSWORD-7f3a9c-DO-NOT-USE"

void hwc_test_sentinel_provision(void)
{
    ESP_LOGW(TAG, "TEST BUILD: overwriting stored credentials with a fake sentinel record");
    cred_error_t err = cred_store_set(SENTINEL_SSID, sizeof(SENTINEL_SSID) - 1, SENTINEL_PASS);
    if (err != CRED_OK) {
        ESP_LOGE(TAG, "sentinel provisioning failed: %s", cred_strerror(err));
        return;
    }
    ESP_LOGW(TAG, "sentinel provisioning done");
}

#endif
