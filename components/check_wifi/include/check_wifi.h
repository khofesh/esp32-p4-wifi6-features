/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#pragma once

#include "esp_err.h"
#include "hwc.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Run the Wi-Fi check. Never aborts; returns a reason on failure. */
hwc_result_t wifi_check_run(hwc_report_t *report);

/** Bring up esp_netif/esp_event/esp_wifi once. Idempotent. */
esp_err_t wifi_hosted_init_once(void);

/** Cached co-processor firmware version string ("x.y.z" or "unavailable"). */
const char *wifi_hosted_fw_version(void);

/**
 * @brief Fetch and cache the co-processor firmware version.
 *
 * The underlying RPC has a one-second response timeout, so this cannot hang.
 * @return ESP_OK on success.
 */
esp_err_t wifi_hosted_refresh_fw_version(void);

#ifdef __cplusplus
}
#endif
