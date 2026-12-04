/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "unity.h"
#include "wifi_logic.h"

TEST_CASE("backoff schedule is 500, 1000, 2000, 4000, 4000 ms", "[wifi][logic]")
{
    TEST_ASSERT_EQUAL_UINT32(500, hwc_wifi_backoff_delay_ms(0));
    TEST_ASSERT_EQUAL_UINT32(1000, hwc_wifi_backoff_delay_ms(1));
    TEST_ASSERT_EQUAL_UINT32(2000, hwc_wifi_backoff_delay_ms(2));
    TEST_ASSERT_EQUAL_UINT32(4000, hwc_wifi_backoff_delay_ms(3));
    TEST_ASSERT_EQUAL_UINT32(4000, hwc_wifi_backoff_delay_ms(4));
    TEST_ASSERT_EQUAL_UINT32(4000, hwc_wifi_backoff_delay_ms(9));
}

TEST_CASE("link backoff is 1, 2, 4, 8, 16, 30 s and caps at 30 s", "[wifi][logic]")
{
    TEST_ASSERT_EQUAL_UINT32(1000, hwc_wifi_link_backoff_ms(0));
    TEST_ASSERT_EQUAL_UINT32(2000, hwc_wifi_link_backoff_ms(1));
    TEST_ASSERT_EQUAL_UINT32(4000, hwc_wifi_link_backoff_ms(2));
    TEST_ASSERT_EQUAL_UINT32(8000, hwc_wifi_link_backoff_ms(3));
    TEST_ASSERT_EQUAL_UINT32(16000, hwc_wifi_link_backoff_ms(4));
    TEST_ASSERT_EQUAL_UINT32(30000, hwc_wifi_link_backoff_ms(5));
    TEST_ASSERT_EQUAL_UINT32(30000, hwc_wifi_link_backoff_ms(1000));
    TEST_ASSERT_EQUAL_UINT32(30000, hwc_wifi_link_backoff_ms(UINT32_MAX));
}

TEST_CASE("retry stops at the configured count and at the deadline", "[wifi][logic]")
{
    uint32_t delay = 0;

    TEST_ASSERT_TRUE(hwc_wifi_retry_allowed(0, 5, 0, 30000, &delay));
    TEST_ASSERT_EQUAL_UINT32(500, delay);

    TEST_ASSERT_TRUE(hwc_wifi_retry_allowed(4, 5, 20000, 30000, &delay));
    TEST_ASSERT_EQUAL_UINT32(4000, delay);

    TEST_ASSERT_FALSE(hwc_wifi_retry_allowed(4, 5, 29000, 30000, &delay));
    TEST_ASSERT_FALSE(hwc_wifi_retry_allowed(5, 5, 0, 30000, &delay));
    TEST_ASSERT_FALSE(hwc_wifi_retry_allowed(0, 0, 0, 30000, &delay));
    TEST_ASSERT_FALSE(hwc_wifi_retry_allowed(0, 5, 30000, 30000, &delay));
}

TEST_CASE("disconnect reasons map to the contract tokens", "[wifi][logic]")
{
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AP_NOT_FOUND, hwc_wifi_map_disconnect_reason(201, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AP_NOT_FOUND, hwc_wifi_map_disconnect_reason(212, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_SECURITY_UNSUPPORTED,
                          hwc_wifi_map_disconnect_reason(210, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_SECURITY_UNSUPPORTED,
                          hwc_wifi_map_disconnect_reason(211, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AUTH_FAILED, hwc_wifi_map_disconnect_reason(202, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AUTH_FAILED, hwc_wifi_map_disconnect_reason(15, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AUTH_FAILED, hwc_wifi_map_disconnect_reason(204, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AUTH_FAILED, hwc_wifi_map_disconnect_reason(2, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_AUTH_FAILED, hwc_wifi_map_disconnect_reason(203, true));
}

TEST_CASE("channel maps to band", "[wifi][logic]")
{
    TEST_ASSERT_EQUAL_STRING("2.4GHz", hwc_wifi_band_from_channel(1));
    TEST_ASSERT_EQUAL_STRING("2.4GHz", hwc_wifi_band_from_channel(14));
    TEST_ASSERT_EQUAL_STRING("5GHz", hwc_wifi_band_from_channel(36));
    TEST_ASSERT_EQUAL_STRING("5GHz", hwc_wifi_band_from_channel(149));
}

TEST_CASE("PHY flags map to the fastest reported mode", "[wifi][logic]")
{
    hwc_wifi_phy_flags_t ax = {.phy_11ax = true, .phy_11n = true, .phy_11g = true};
    hwc_wifi_phy_flags_t n = {.phy_11n = true, .phy_11g = true};
    hwc_wifi_phy_flags_t g = {.phy_11g = true, .phy_11b = true};
    hwc_wifi_phy_flags_t b = {.phy_11b = true};
    hwc_wifi_phy_flags_t none = {0};

    TEST_ASSERT_EQUAL_STRING("11ax", hwc_wifi_phy_string(ax));
    TEST_ASSERT_EQUAL_STRING("11n", hwc_wifi_phy_string(n));
    TEST_ASSERT_EQUAL_STRING("11g", hwc_wifi_phy_string(g));
    TEST_ASSERT_EQUAL_STRING("11b", hwc_wifi_phy_string(b));
    TEST_ASSERT_EQUAL_STRING("unknown", hwc_wifi_phy_string(none));
}

TEST_CASE("authmode formats as a stable name", "[wifi][logic]")
{
    TEST_ASSERT_EQUAL_STRING("OPEN", hwc_wifi_authmode_string(0));
    TEST_ASSERT_EQUAL_STRING("WPA2_PSK", hwc_wifi_authmode_string(3));
    TEST_ASSERT_EQUAL_STRING("WPA3_PSK", hwc_wifi_authmode_string(6));
    TEST_ASSERT_EQUAL_STRING("WPA2_WPA3_PSK", hwc_wifi_authmode_string(7));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", hwc_wifi_authmode_string(99));
}
