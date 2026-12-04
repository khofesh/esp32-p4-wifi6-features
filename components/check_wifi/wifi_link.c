/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Event-driven station link. Credentials are re-read from cred_store on every
 * attempt so wifi_set/wifi_erase take effect without a reboot. A C6 reset is
 * logged and restarts the same capped backoff (research R11).
 */
#include "wifi_link.h"

#include <string.h>

#include "check_wifi.h"
#include "cred_store.h"
#include "esp_event.h"
#include "esp_hosted_event.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "sdkconfig.h"
#include "wifi_logic.h"

static const char *TAG = "wifi_link";

#if CONFIG_HWC_WIFI_MIN_AUTH_WPA3
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA3_PSK
#elif CONFIG_HWC_WIFI_MIN_AUTH_WPA2_WPA3
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA2_WPA3_PSK
#else
#define HWC_MIN_AUTHMODE WIFI_AUTH_WPA2_PSK
#endif

static void (*s_on_ip)(const esp_ip4_addr_t *ip);
static esp_timer_handle_t s_timer;
static volatile uint32_t s_attempt;
static volatile bool s_suspended;
static volatile bool s_started;
static volatile bool s_transport_down;

static void wipe(void *buf, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *)buf;
    while (len-- > 0) {
        *p++ = 0;
    }
}

static esp_err_t apply_config(void)
{
    wifi_config_t config;
    memset(&config, 0, sizeof(config));
    cred_error_t cred = cred_store_apply_to_wifi_config(&config);
    if (cred == CRED_E_NOT_PROVISIONED) {
        ESP_LOGW(TAG, "no Wi-Fi credentials; use wifi_set");
        return ESP_ERR_NOT_FOUND;
    }
    if (cred != CRED_OK) {
        ESP_LOGW(TAG, "credential storage unavailable");
        return ESP_FAIL;
    }
    config.sta.threshold.authmode = HWC_MIN_AUTHMODE;
    config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    config.sta.pmf_cfg.capable = true;
    config.sta.pmf_cfg.required = false;
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
    wipe(&config, sizeof(config));
    return err;
}

static void schedule_reconnect(void)
{
    if (!s_started || s_suspended || s_transport_down || s_timer == NULL) {
        return;
    }
    uint32_t attempt = s_attempt;
    uint32_t delay_ms = hwc_wifi_link_backoff_ms(attempt);
    if (s_attempt != UINT32_MAX) {
        s_attempt++;
    }
    esp_timer_stop(s_timer);
    esp_err_t err = esp_timer_start_once(s_timer, (uint64_t)delay_ms * 1000u);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "reconnect timer start failed: %s", esp_err_to_name(err));
        return;
    }
    ESP_LOGI(TAG, "reconnect in %u ms (attempt %u)", (unsigned)delay_ms, (unsigned)(attempt + 1));
}

static void reconnect_timer_cb(void *arg)
{
    (void)arg;
    if (!s_started || s_suspended || s_transport_down) {
        return;
    }
    esp_err_t err = apply_config();
    if (err != ESP_OK) {
        schedule_reconnect();
        return;
    }
    err = esp_wifi_start();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "esp_wifi_start failed: %s", esp_err_to_name(err));
        schedule_reconnect();
        return;
    }
    err = esp_wifi_connect();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_connect failed: %s", esp_err_to_name(err));
        schedule_reconnect();
    }
}

static void restart_after_coprocessor_reset(const char *reason)
{
    s_transport_down = false;
    esp_err_t err = apply_config();
    if (err != ESP_OK) {
        schedule_reconnect();
        return;
    }
    err = esp_wifi_start();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "%s: esp_wifi_start failed: %s", reason, esp_err_to_name(err));
    }
    schedule_reconnect();
}

static void event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *event = (wifi_event_sta_disconnected_t *)data;
        int reason = event != NULL ? event->reason : -1;
        ESP_LOGI(TAG, "disconnected, reason=%d", reason);
        if (!s_suspended && !s_transport_down) {
            schedule_reconnect();
        }
        return;
    }
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)data;
        s_attempt = 0;
        if (s_timer != NULL) {
            esp_timer_stop(s_timer);
        }
        char ip[16] = {0};
        if (event != NULL) {
            esp_ip4addr_ntoa(&event->ip_info.ip, ip, sizeof(ip));
        }
        ESP_LOGI(TAG, "ip=%s", ip);
        if (s_on_ip != NULL && event != NULL) {
            s_on_ip(&event->ip_info.ip);
        }
        return;
    }
    if (base == ESP_HOSTED_EVENT) {
        if (id == ESP_HOSTED_EVENT_TRANSPORT_DOWN || id == ESP_HOSTED_EVENT_TRANSPORT_FAILURE) {
            ESP_LOGW(TAG, "hosted transport down");
            s_transport_down = true;
            if (s_timer != NULL) {
                esp_timer_stop(s_timer);
            }
            return;
        }
        if (id == ESP_HOSTED_EVENT_CP_INIT) {
            esp_hosted_event_init_t *event = (esp_hosted_event_init_t *)data;
            int reason = event != NULL ? (int)event->reason : -1;
            ESP_LOGW(TAG, "coproc_reset reason=%d", reason);
            restart_after_coprocessor_reset("cp_init");
            return;
        }
        if (id == ESP_HOSTED_EVENT_TRANSPORT_UP) {
            ESP_LOGI(TAG, "hosted transport up");
            restart_after_coprocessor_reset("transport_up");
        }
    }
}

static esp_err_t create_timer(void)
{
    if (s_timer != NULL) {
        return ESP_OK;
    }
    const esp_timer_create_args_t args = {
        .callback = reconnect_timer_cb,
        .name = "wifi_link",
    };
    return esp_timer_create(&args, &s_timer);
}

esp_err_t wifi_link_start(void (*on_ip)(const esp_ip4_addr_t *ip))
{
    s_on_ip = on_ip;
    if (s_started) {
        return ESP_OK;
    }
    esp_err_t err = wifi_hosted_init_once();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_hosted bring-up failed: %s", esp_err_to_name(err));
        return err;
    }
    err = create_timer();
    if (err != ESP_OK) {
        return err;
    }
    err = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event_handler, NULL,
                                              NULL);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event_handler, NULL,
                                              NULL);
    if (err != ESP_OK) {
        return err;
    }
    err = esp_event_handler_instance_register(ESP_HOSTED_EVENT, ESP_EVENT_ANY_ID, event_handler,
                                              NULL, NULL);
    if (err != ESP_OK) {
        return err;
    }

    s_started = true;
    s_suspended = false;
    s_transport_down = false;
    s_attempt = 0;

    err = apply_config();
    if (err == ESP_ERR_NOT_FOUND) {
        ESP_LOGW(TAG, "link idle until credentials are provisioned");
        schedule_reconnect();
        return ESP_OK;
    }
    if (err != ESP_OK) {
        schedule_reconnect();
        return err;
    }
    err = esp_wifi_connect();
    if (err != ESP_OK) {
        schedule_reconnect();
    }
    return ESP_OK;
}

void wifi_link_suspend(void)
{
    s_suspended = true;
    if (s_timer != NULL) {
        esp_timer_stop(s_timer);
    }
}

void wifi_link_resume(void)
{
    if (!s_started) {
        return;
    }
    s_suspended = false;
    s_transport_down = false;
    s_attempt = 0;
    if (s_timer != NULL) {
        esp_timer_stop(s_timer);
    }
    if (apply_config() != ESP_OK) {
        schedule_reconnect();
        return;
    }
    esp_err_t err = esp_wifi_start();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "esp_wifi_start failed: %s", esp_err_to_name(err));
        schedule_reconnect();
        return;
    }
    err = esp_wifi_connect();
    if (err != ESP_OK) {
        schedule_reconnect();
    }
}
