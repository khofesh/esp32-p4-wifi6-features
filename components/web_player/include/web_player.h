/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Public web player API. The listing helper is exposed for the target test
 * app and for http.c.
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

struct httpd_req;

/** Start the HTTP server on CONFIG_WEB_PLAYER_PORT. */
esp_err_t web_player_start(void);

/** Gate commands while a hardware self-test owns the peripherals. */
void web_player_set_selftest(bool running);

/** Send GET /api/list for an already validated card path. */
esp_err_t wp_list_send(struct httpd_req *req, const char *path);

#ifdef __cplusplus
}
#endif
