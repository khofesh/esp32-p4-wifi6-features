/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Wi-Fi station check: credential precondition, esp_event state machine,
 * bounded retry/backoff and reporting. Never aborts or resets (FR-004).
 */
#include "check_wifi.h"

#include <stdio.h>
#include <string.h>

#include "cred_store.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "wifi_logic.h"

static const char *TAG = "check_wifi";

#define BIT_CONNECTED BIT0
#define BIT_DISCONNECTED BIT1
#define BIT_GOT_IP BIT2

#if CONFIG_HWC_WIFI_MIN_AUTH_WPA3
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA3_PSK
#elif CONFIG_HWC_WIFI_MIN_AUTH_WPA2_WPA3
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA2_WPA3_PSK
#else
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA2_PSK
#endif

static EventGroupHandle_t s_events;
static bool s_handlers_registered;
static volatile int s_disconnect_reason;
static char s_ip[16];

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) {
        xEventGroupSetBits(s_events, BIT_CONNECTED);
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *event = (wifi_event_sta_disconnected_t *)data;
        s_disconnect_reason = event != NULL ? event->reason : -1;
        ESP_LOGI(TAG, "disconnected, reason=%d", s_disconnect_reason);
        xEventGroupSetBits(s_events, BIT_DISCONNECTED);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)data;
        esp_ip4addr_ntoa(&event->ip_info.ip, s_ip, sizeof(s_ip));
        xEventGroupSetBits(s_events, BIT_GOT_IP);
    }
}

static esp_err_t ensure_events(void)
{
    if (s_events == NULL) {
        s_events = xEventGroupCreate();
        if (s_events == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }
    if (!s_handlers_registered) {
        esp_err_t err = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                            wifi_event_handler, NULL, NULL);
        if (err != ESP_OK) {
            return err;
        }
        err = esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler,
                                                  NULL, NULL);
        if (err != ESP_OK) {
            return err;
        }
        s_handlers_registered = true;
    }
    return ESP_OK;
}

static void wipe(void *buf, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *)buf;
    while (len-- > 0) {
        *p++ = 0;
    }
}

static uint32_t elapsed_ms_since(uint64_t start_us)
{
    uint64_t elapsed = (uint64_t)esp_timer_get_time() - start_us;
    return (uint32_t)((elapsed + 999) / 1000);
}

static void fail(hwc_report_t *report, hwc_reason_t reason, const char *detail)
{
    report->result = HWC_FAIL;
    report->reason = reason;
    if (detail != NULL) {
        snprintf(report->detail, sizeof(report->detail), "%s", detail);
    }
}

static hwc_result_t fill_success(hwc_report_t *report)
{
    wifi_ap_record_t ap;
    memset(&ap, 0, sizeof(ap));
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK) {
        // IP is there but the AP record is not; still a successful check.
        snprintf(report->detail, sizeof(report->detail), "ip=%s", s_ip);
        return HWC_PASS;
    }

    hwc_wifi_phy_flags_t flags = {
        .phy_11ax = ap.phy_11ax,
        .phy_11n = ap.phy_11n,
        .phy_11g = ap.phy_11g,
        .phy_11b = ap.phy_11b,
    };
    snprintf(report->detail, sizeof(report->detail), "ip=%s rssi=%d ch=%u band=%s auth=%s phy=%s",
             s_ip, ap.rssi, (unsigned)ap.primary, hwc_wifi_band_from_channel(ap.primary),
             hwc_wifi_authmode_string(ap.authmode), hwc_wifi_phy_string(flags));
    return HWC_PASS;
}

hwc_result_t wifi_check_run(hwc_report_t *report)
{
    cred_status_t status;
    if (cred_store_status(&status) != CRED_OK) {
        fail(report, HWC_REASON_SECURE_STORAGE_UNAVAILABLE, "storage error");
        return HWC_FAIL;
    }
    if (status.state == CRED_STATE_UNAVAILABLE) {
        fail(report, HWC_REASON_SECURE_STORAGE_UNAVAILABLE,
             cred_unavailable_cause_text(status.cause));
        return HWC_FAIL;
    }
    if (status.state != CRED_STATE_PROVISIONED) {
        fail(report, HWC_REASON_NOT_PROVISIONED, "use 'wifi_set' in your own terminal");
        return HWC_FAIL;
    }

    esp_err_t err = wifi_hosted_init_once();
    if (err != ESP_OK) {
        fail(report, HWC_REASON_COPROCESSOR_UNAVAILABLE, "esp_hosted bring-up failed");
        return HWC_FAIL;
    }
    if (ensure_events() != ESP_OK) {
        fail(report, HWC_REASON_COPROCESSOR_UNAVAILABLE, "event registration failed");
        return HWC_FAIL;
    }

    wifi_config_t config;
    memset(&config, 0, sizeof(config));
    cred_error_t cred = cred_store_apply_to_wifi_config(&config);
    if (cred == CRED_E_NOT_PROVISIONED) {
        fail(report, HWC_REASON_NOT_PROVISIONED, "use 'wifi_set' in your own terminal");
        return HWC_FAIL;
    }
    if (cred != CRED_OK) {
        fail(report, HWC_REASON_SECURE_STORAGE_UNAVAILABLE, "storage error");
        return HWC_FAIL;
    }
    config.sta.threshold.authmode = HWC_MIN_AUTHMODE;
    config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    config.sta.pmf_cfg.capable = true;
    config.sta.pmf_cfg.required = false;

    // A run is always a fresh association.
    esp_wifi_disconnect();
    vTaskDelay(pdMS_TO_TICKS(50));

    err = esp_wifi_set_config(WIFI_IF_STA, &config);
    wipe(config.sta.password, sizeof(config.sta.password));
    wipe(&config, sizeof(config));
    if (err != ESP_OK) {
        fail(report, HWC_REASON_COPROCESSOR_UNAVAILABLE, "esp_wifi_set_config failed");
        return HWC_FAIL;
    }

    s_disconnect_reason = -1;
    s_ip[0] = '\0';

    uint64_t start_us = esp_timer_get_time();
    uint32_t retry = 0;
    hwc_reason_t last_reason = HWC_REASON_AP_NOT_FOUND;

    for (;;) {
        // Clear before every attempt; stale bits from the previous attempt
        // would otherwise make the next wait return immediately.
        xEventGroupClearBits(s_events, BIT_CONNECTED | BIT_DISCONNECTED | BIT_GOT_IP);
        err = esp_wifi_connect();
        if (err != ESP_OK) {
            fail(report, HWC_REASON_COPROCESSOR_UNAVAILABLE, "esp_wifi_connect failed");
            return HWC_FAIL;
        }

        uint32_t elapsed = elapsed_ms_since(start_us);
        if (elapsed >= HWC_WIFI_DEADLINE_MS) {
            esp_wifi_disconnect();
            fail(report, last_reason, "connection deadline reached");
            return HWC_FAIL;
        }
        uint32_t remaining = HWC_WIFI_DEADLINE_MS - elapsed;
        uint32_t wait_ms =
            remaining < HWC_WIFI_NO_IP_TIMEOUT_MS ? remaining : HWC_WIFI_NO_IP_TIMEOUT_MS;
        EventBits_t bits = xEventGroupWaitBits(s_events, BIT_CONNECTED | BIT_DISCONNECTED, pdFALSE,
                                               pdFALSE, pdMS_TO_TICKS(wait_ms));

        if ((bits & BIT_DISCONNECTED) != 0) {
            last_reason = hwc_wifi_map_disconnect_reason(s_disconnect_reason, true);
            uint32_t delay_ms = 0;
            if (!hwc_wifi_retry_allowed(retry, CONFIG_HWC_WIFI_MAX_RETRY,
                                        elapsed_ms_since(start_us), HWC_WIFI_DEADLINE_MS,
                                        &delay_ms)) {
                esp_wifi_disconnect();
                fail(report, last_reason, "retries exhausted");
                return HWC_FAIL;
            }
            ESP_LOGI(TAG, "retry %u in %u ms", (unsigned)(retry + 1), (unsigned)delay_ms);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
            retry++;
            continue;
        }

        if ((bits & BIT_CONNECTED) != 0) {
            // Associated: the IP must arrive within 10 s.
            bits = xEventGroupWaitBits(s_events, BIT_GOT_IP | BIT_DISCONNECTED, pdFALSE, pdFALSE,
                                       pdMS_TO_TICKS(HWC_WIFI_NO_IP_TIMEOUT_MS));
            if ((bits & BIT_GOT_IP) != 0) {
                report->result = HWC_PASS;
                report->reason = HWC_REASON_NONE;
                return fill_success(report);
            }
            if ((bits & BIT_DISCONNECTED) != 0) {
                last_reason = hwc_wifi_map_disconnect_reason(s_disconnect_reason, true);
                uint32_t delay_ms = 0;
                if (!hwc_wifi_retry_allowed(retry, CONFIG_HWC_WIFI_MAX_RETRY,
                                            elapsed_ms_since(start_us), HWC_WIFI_DEADLINE_MS,
                                            &delay_ms)) {
                    esp_wifi_disconnect();
                    fail(report, last_reason, "retries exhausted");
                    return HWC_FAIL;
                }
                vTaskDelay(pdMS_TO_TICKS(delay_ms));
                retry++;
                continue;
            }
            esp_wifi_disconnect();
            fail(report, HWC_REASON_NO_IP, "associated without an address");
            return HWC_FAIL;
        }

        // No event within the window.
        if ((bits & BIT_GOT_IP) != 0) {
            report->result = HWC_PASS;
            report->reason = HWC_REASON_NONE;
            return fill_success(report);
        }
        last_reason = HWC_REASON_AP_NOT_FOUND;
        uint32_t delay_ms = 0;
        if (!hwc_wifi_retry_allowed(retry, CONFIG_HWC_WIFI_MAX_RETRY, elapsed_ms_since(start_us),
                                    HWC_WIFI_DEADLINE_MS, &delay_ms)) {
            esp_wifi_disconnect();
            fail(report, last_reason, "no response from AP");
            return HWC_FAIL;
        }
        ESP_LOGI(TAG, "retry %u in %u ms", (unsigned)(retry + 1), (unsigned)delay_ms);
        esp_wifi_disconnect();
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
        retry++;
    }
}
