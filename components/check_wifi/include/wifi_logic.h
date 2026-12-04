/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure Wi-Fi logic: backoff schedule, disconnect mapping, band/PHY/auth
 * formatting. No IDF headers, so it builds on the Linux host.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "hwc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HWC_WIFI_DEADLINE_MS 30000
#define HWC_WIFI_NO_IP_TIMEOUT_MS 10000

/** Delay before retry N: 500, 1000, 2000, 4000, 4000 ms. */
uint32_t hwc_wifi_backoff_delay_ms(uint32_t retry_index);

/**
 * @brief Long-lived reconnect backoff: 1, 2, 4, 8, 16, 30 s, then 30 s.
 *
 * @param[in] attempt Zero-based reconnect attempt; UINT32_MAX is accepted.
 */
uint32_t hwc_wifi_link_backoff_ms(uint32_t attempt);

/**
 * @brief Decide whether another retry fits before the deadline.
 *
 * @param[in] retry_index Zero-based retry that just failed.
 * @param[in] max_retry CONFIG_HWC_WIFI_MAX_RETRY.
 * @param[in] elapsed_ms Time since the run started.
 * @param[in] deadline_ms Overall deadline (30000).
 * @param[out] delay_ms Delay to wait before reconnecting.
 */
bool hwc_wifi_retry_allowed(uint32_t retry_index, uint32_t max_retry, uint32_t elapsed_ms,
                            uint32_t deadline_ms, uint32_t *delay_ms);

/** Map an esp_wifi disconnect reason code to a report reason. */
hwc_reason_t hwc_wifi_map_disconnect_reason(int reason_code, bool sae);

/** "2.4GHz" for channels 1-14, "5GHz" for channel >= 32. */
const char *hwc_wifi_band_from_channel(uint8_t channel);

typedef struct {
    bool phy_11ax;
    bool phy_11n;
    bool phy_11g;
    bool phy_11b;
} hwc_wifi_phy_flags_t;

/** "11ax" | "11n" | "11g" | "11b" | "unknown". */
const char *hwc_wifi_phy_string(hwc_wifi_phy_flags_t flags);

/** Stable name for WIFI_AUTH_* values, e.g. "WPA3_PSK". */
const char *hwc_wifi_authmode_string(int authmode);

#ifdef __cplusplus
}
#endif
