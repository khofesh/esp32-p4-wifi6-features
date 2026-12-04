/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Directory listing streamed as one JSON entry per chunk. The card use lock is
 * held from f_opendir to f_closedir so an unmount cannot race the listing.
 */
#include "web_player.h"

#include "esp_http_server.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "ff.h"
#include "sd_card.h"
#include "wp_json.h"
#include "wp_path.h"

static const char *TAG = "wp_listing";

static esp_err_t send_error(httpd_req_t *req, const char *status, const char *code,
                            const char *message)
{
    char body[192];
    wp_json_t json;
    wp_json_init(&json, body, sizeof(body));
    wp_json_error(&json, code, message);
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

esp_err_t wp_list_send(httpd_req_t *req, const char *path)
{
    char fs_path[WP_PATH_MAX + 8];
    int written = snprintf(fs_path, sizeof(fs_path), "%s%s", sd_card_fatfs_drive(), path);
    if (written < 0 || (size_t)written >= sizeof(fs_path)) {
        return send_error(req, "400 Bad Request", "bad_path", "Invalid path");
    }
    if (sd_card_lock(portMAX_DELAY) != ESP_OK) {
        return send_error(req, "503 Service Unavailable", "sd_unavailable",
                          "SD card not available");
    }

    FF_DIR dir;
    FRESULT fr = f_opendir(&dir, fs_path);
    if (fr != FR_OK) {
        sd_card_unlock();
        if (fr == FR_NO_PATH || fr == FR_NO_FILE || fr == FR_INVALID_NAME) {
            return send_error(req, "404 Not Found", "not_found", "Folder not found");
        }
        ESP_LOGW(TAG, "f_opendir(%s) failed: %d", fs_path, (int)fr);
        return send_error(req, "503 Service Unavailable", "sd_unavailable",
                          "SD card not available");
    }

    httpd_resp_set_type(req, "application/json");
    char path_json[WP_PATH_MAX * 2 + 64];
    wp_json_t header;
    wp_json_init(&header, path_json, sizeof(path_json));
    wp_json_raw(&header, "{\"path\":");
    wp_json_str(&header, path);
    wp_json_raw(&header, ",\"entries\":[");
    bool ok = wp_json_ok(&header) && httpd_resp_send_chunk(req, path_json, header.len) == ESP_OK;

    bool first = true;
    char entry[2048];
    for (;;) {
        FILINFO info;
        memset(&info, 0, sizeof(info));
        fr = f_readdir(&dir, &info);
        if (fr != FR_OK || info.fname[0] == '\0') {
            break;
        }
        if (wp_is_hidden(info.fname, (uint8_t)info.fattrib)) {
            continue;
        }
        bool is_dir = (info.fattrib & AM_DIR) != 0;
        wp_json_t json;
        wp_json_init(&json, entry, sizeof(entry));
        if (!first) {
            wp_json_raw(&json, ",");
        }
        wp_json_entry(&json, info.fname, is_dir, is_dir ? 0 : (uint64_t)info.fsize,
                      wp_is_playable(info.fname, is_dir));
        if (!wp_json_ok(&json)) {
            ESP_LOGW(TAG, "entry does not fit the JSON buffer, skipped");
            continue;
        }
        if (httpd_resp_send_chunk(req, entry, json.len) != ESP_OK) {
            ok = false;
            break;
        }
        first = false;
    }
    if (fr != FR_OK) {
        ESP_LOGW(TAG, "f_readdir failed: %d", (int)fr);
    }
    f_closedir(&dir);
    sd_card_unlock();

    if (!ok) {
        return ESP_FAIL;
    }
    if (httpd_resp_send_chunk(req, "]}", 2) != ESP_OK) {
        return ESP_FAIL;
    }
    return httpd_resp_send_chunk(req, NULL, 0);
}
