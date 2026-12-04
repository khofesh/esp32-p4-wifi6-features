/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Long-lived Wi-Fi link for the web player: event-driven reconnect with a
 * capped backoff, suspended while the hardware self-test owns the radio.
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "esp_netif_ip_addr.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Start the reconnect loop. `on_ip` runs on every successful association. */
esp_err_t wifi_link_start(void (*on_ip)(const esp_ip4_addr_t *ip));

/** Stop reconnecting while the self-test runs. */
void wifi_link_suspend(void);

/** Resume immediately with a fresh attempt counter. */
void wifi_link_resume(void);

#ifdef __cplusplus
}
#endif
