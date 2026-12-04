/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "wifi_logic.h"

#include <stddef.h>

/* Values from esp_wifi_types_generic.h; repeated here to keep this file pure. */
#define REASON_AUTH_EXPIRE 2
#define REASON_4WAY_HANDSHAKE_TIMEOUT 15
#define REASON_NO_AP_FOUND 201
#define REASON_AUTH_FAIL 202
#define REASON_ASSOC_FAIL 203
#define REASON_HANDSHAKE_TIMEOUT 204
#define REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY 210
#define REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD 211
#define REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD 212

/* WIFI_AUTH_* values. */
#define AUTH_OPEN 0
#define AUTH_WEP 1
#define AUTH_WPA_PSK 2
#define AUTH_WPA2_PSK 3
#define AUTH_WPA_WPA2_PSK 4
#define AUTH_WPA2_ENTERPRISE 5
#define AUTH_WPA3_PSK 6
#define AUTH_WPA2_WPA3_PSK 7
#define AUTH_WAPI_PSK 8
#define AUTH_WPA3_ENT_192 9
#define AUTH_WPA3_EXT_PSK 10
#define AUTH_WPA3_EXT_PSK_MIXED_MODE 11
#define AUTH_DPP 12

uint32_t hwc_wifi_backoff_delay_ms(uint32_t retry_index)
{
    switch (retry_index) {
    case 0:
        return 500;
    case 1:
        return 1000;
    case 2:
        return 2000;
    default:
        return 4000;
    }
}

uint32_t hwc_wifi_link_backoff_ms(uint32_t attempt)
{
    switch (attempt) {
    case 0:
        return 1000;
    case 1:
        return 2000;
    case 2:
        return 4000;
    case 3:
        return 8000;
    case 4:
        return 16000;
    default:
        return 30000;
    }
}

bool hwc_wifi_retry_allowed(uint32_t retry_index, uint32_t max_retry, uint32_t elapsed_ms,
                            uint32_t deadline_ms, uint32_t *delay_ms)
{
    uint32_t delay = hwc_wifi_backoff_delay_ms(retry_index);
    if (delay_ms != NULL) {
        *delay_ms = delay;
    }
    if (retry_index >= max_retry) {
        return false;
    }
    if (elapsed_ms + delay > deadline_ms) {
        return false;
    }
    return true;
}

hwc_reason_t hwc_wifi_map_disconnect_reason(int reason_code, bool sae)
{
    (void)sae;
    switch (reason_code) {
    case REASON_NO_AP_FOUND:
    case REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD:
        return HWC_REASON_AP_NOT_FOUND;
    case REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
    case REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
        return HWC_REASON_SECURITY_UNSUPPORTED;
    case REASON_AUTH_EXPIRE:
    case REASON_4WAY_HANDSHAKE_TIMEOUT:
    case REASON_AUTH_FAIL:
    case REASON_ASSOC_FAIL:
    case REASON_HANDSHAKE_TIMEOUT:
        return HWC_REASON_AUTH_FAILED;
    default:
        return reason_code >= 200 ? HWC_REASON_AP_NOT_FOUND : HWC_REASON_AUTH_FAILED;
    }
}

const char *hwc_wifi_band_from_channel(uint8_t channel)
{
    if (channel >= 1 && channel <= 14) {
        return "2.4GHz";
    }
    if (channel >= 32) {
        return "5GHz";
    }
    return "unknown";
}

const char *hwc_wifi_phy_string(hwc_wifi_phy_flags_t flags)
{
    if (flags.phy_11ax) {
        return "11ax";
    }
    if (flags.phy_11n) {
        return "11n";
    }
    if (flags.phy_11g) {
        return "11g";
    }
    if (flags.phy_11b) {
        return "11b";
    }
    return "unknown";
}

const char *hwc_wifi_authmode_string(int authmode)
{
    switch (authmode) {
    case AUTH_OPEN:
        return "OPEN";
    case AUTH_WEP:
        return "WEP";
    case AUTH_WPA_PSK:
        return "WPA_PSK";
    case AUTH_WPA2_PSK:
        return "WPA2_PSK";
    case AUTH_WPA_WPA2_PSK:
        return "WPA_WPA2_PSK";
    case AUTH_WPA2_ENTERPRISE:
        return "WPA2_ENTERPRISE";
    case AUTH_WPA3_PSK:
        return "WPA3_PSK";
    case AUTH_WPA2_WPA3_PSK:
        return "WPA2_WPA3_PSK";
    case AUTH_WAPI_PSK:
        return "WAPI_PSK";
    case AUTH_WPA3_ENT_192:
        return "WPA3_ENT_192";
    case AUTH_WPA3_EXT_PSK:
        return "WPA3_EXT_PSK";
    case AUTH_WPA3_EXT_PSK_MIXED_MODE:
        return "WPA3_EXT_PSK_MIXED_MODE";
    case AUTH_DPP:
        return "DPP";
    default:
        return "UNKNOWN";
    }
}
