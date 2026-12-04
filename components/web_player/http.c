/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * HTTP API and embedded page. All POSTs require X-Player: 1 to block blind
 * cross-site requests (research R12).
 */
#include "web_player.h"

#include "esp_http_server.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_log.h"
#include "sd_card.h"
#include "sdkconfig.h"
#include "wav_player.h"
#include "wp_json.h"
#include "wp_path.h"

static const char *TAG = "web_player";

#define STATE_JSON_MAX 4096
#define LIST_QUERY_MAX 1600

extern const char index_html_start[] asm("_binary_index_html_start");
extern const char app_js_start[] asm("_binary_app_js_start");
extern const char style_css_start[] asm("_binary_style_css_start");

static httpd_handle_t s_server;
static volatile bool s_selftest;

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

static esp_err_t send_state(httpd_req_t *req, const player_state_t *state)
{
    char body[STATE_JSON_MAX];
    wp_json_t json;
    wp_json_init(&json, body, sizeof(body));
    wp_json_state(&json, state, sd_card_is_mounted());
    if (!wp_json_ok(&json)) {
        return send_error(req, "500 Internal Server Error", "audio_failed",
                          "State could not be encoded");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

static const char *status_for(player_err_t err)
{
    switch (err) {
    case PLAYER_OK:
        return "200 OK";
    case PLAYER_ERR_BAD_PATH:
    case PLAYER_ERR_BAD_REQUEST:
        return "400 Bad Request";
    case PLAYER_ERR_NOT_FOUND:
        return "404 Not Found";
    case PLAYER_ERR_INVALID_STATE:
        return "409 Conflict";
    case PLAYER_ERR_UNSUPPORTED_FORMAT:
    case PLAYER_ERR_CORRUPT_FILE:
        return "415 Unsupported Media Type";
    case PLAYER_ERR_AUDIO_FAILED:
    case PLAYER_ERR_INTERNAL:
        return "500 Internal Server Error";
    case PLAYER_ERR_SD_UNAVAILABLE:
    case PLAYER_ERR_SELFTEST_RUNNING:
    default:
        return "503 Service Unavailable";
    }
}

static const char *code_for(player_err_t err)
{
    return err == PLAYER_ERR_INTERNAL ? "audio_failed" : player_err_token(err);
}

static esp_err_t send_command_result(httpd_req_t *req, const wav_cmd_result_t *res)
{
    if (res->error == PLAYER_OK) {
        return send_state(req, &res->state);
    }
    const char *message = res->message;
    switch (res->error) {
    case PLAYER_ERR_INVALID_STATE:
        message = "Nothing is playing";
        break;
    case PLAYER_ERR_SELFTEST_RUNNING:
        message = "Self-test running";
        break;
    case PLAYER_ERR_BAD_PATH:
        message = "Invalid path";
        break;
    case PLAYER_ERR_BAD_REQUEST:
        message = "Bad request";
        break;
    case PLAYER_ERR_INTERNAL:
        message = "Player error";
        break;
    default:
        if (message[0] == '\0') {
            message = code_for(res->error);
        }
        break;
    }
    return send_error(req, status_for(res->error), code_for(res->error), message);
}

static bool player_header_ok(httpd_req_t *req)
{
    char value[8];
    if (httpd_req_get_hdr_value_str(req, "X-Player", value, sizeof(value)) != ESP_OK) {
        return false;
    }
    return strcmp(value, "1") == 0;
}

static esp_err_t reject_without_header(httpd_req_t *req)
{
    return send_error(req, "403 Forbidden", "forbidden", "Missing X-Player header");
}

static esp_err_t gate_selftest(httpd_req_t *req)
{
    if (!s_selftest) {
        return ESP_OK;
    }
    return send_error(req, "503 Service Unavailable", "selftest_running", "Self-test running");
}

static esp_err_t read_body(httpd_req_t *req, char *buffer, size_t cap, size_t *out_len)
{
    size_t total = req->content_len;
    if (total >= cap) {
        return ESP_ERR_INVALID_SIZE;
    }
    size_t received = 0;
    while (received < total) {
        int n = httpd_req_recv(req, buffer + received, total - received);
        if (n == HTTPD_SOCK_ERR_TIMEOUT) {
            continue;
        }
        if (n <= 0) {
            return ESP_FAIL;
        }
        received += (size_t)n;
    }
    buffer[received] = '\0';
    if (out_len != NULL) {
        *out_len = received;
    }
    return ESP_OK;
}

static esp_err_t static_get(httpd_req_t *req, const char *data, const char *type)
{
    httpd_resp_set_type(req, type);
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, data, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t index_get(httpd_req_t *req)
{
    return static_get(req, index_html_start, "text/html; charset=utf-8");
}

static esp_err_t app_js_get(httpd_req_t *req)
{
    return static_get(req, app_js_start, "application/javascript; charset=utf-8");
}

static esp_err_t style_css_get(httpd_req_t *req)
{
    return static_get(req, style_css_start, "text/css; charset=utf-8");
}

static esp_err_t list_get(httpd_req_t *req)
{
    esp_err_t err = gate_selftest(req);
    if (err != ESP_OK) {
        return err;
    }

    char decoded[WP_PATH_MAX];
    size_t query_len = httpd_req_get_url_query_len(req);
    if (query_len == 0) {
        snprintf(decoded, sizeof(decoded), "/");
    } else {
        char query[LIST_QUERY_MAX];
        char raw[LIST_QUERY_MAX];
        if (query_len + 1 > sizeof(query) ||
            httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK) {
            return send_error(req, "400 Bad Request", "bad_request", "Query too long");
        }
        if (httpd_query_key_value(query, "path", raw, sizeof(raw)) != ESP_OK) {
            snprintf(decoded, sizeof(decoded), "/");
        } else if (wp_path_decode(raw, decoded, sizeof(decoded)) != ESP_OK ||
                   !wp_path_valid(decoded)) {
            return send_error(req, "400 Bad Request", "bad_path", "Invalid path");
        }
    }
    if (!wp_path_valid(decoded)) {
        return send_error(req, "400 Bad Request", "bad_path", "Invalid path");
    }
    if (sd_card_ensure() != ESP_OK) {
        return send_error(req, "503 Service Unavailable", "sd_unavailable",
                          "SD card not available");
    }
    return wp_list_send(req, decoded);
}

static esp_err_t state_get(httpd_req_t *req)
{
    player_state_t state;
    wav_player_get_state(&state);
    return send_state(req, &state);
}

static esp_err_t play_post(httpd_req_t *req)
{
    if (!player_header_ok(req)) {
        return reject_without_header(req);
    }
    esp_err_t err = gate_selftest(req);
    if (err != ESP_OK) {
        return err;
    }
    if (req->content_len == 0 || req->content_len >= PLAYER_PATH_MAX) {
        return send_error(req, "400 Bad Request", "bad_request", "Invalid path");
    }

    wav_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type = WAV_CMD_PLAY;
    err = read_body(req, cmd.path, sizeof(cmd.path), NULL);
    if (err != ESP_OK) {
        return send_error(req, "400 Bad Request", "bad_request", "Body could not be read");
    }
    if (!wp_path_valid(cmd.path)) {
        return send_error(req, "400 Bad Request", "bad_path", "Invalid path");
    }

    player_state_t state;
    wav_player_get_state(&state);
    cmd.volume = state.volume;

    wav_cmd_result_t res;
    if (wav_player_cmd(&cmd, &res, pdMS_TO_TICKS(3000)) != ESP_OK) {
        return send_error(req, "500 Internal Server Error", "audio_failed",
                          "Player did not answer");
    }
    return send_command_result(req, &res);
}

static esp_err_t simple_post(httpd_req_t *req, wav_cmd_type_t type)
{
    if (!player_header_ok(req)) {
        return reject_without_header(req);
    }
    esp_err_t err = gate_selftest(req);
    if (err != ESP_OK) {
        return err;
    }
    wav_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type = type;
    wav_cmd_result_t res;
    if (wav_player_cmd(&cmd, &res, pdMS_TO_TICKS(3000)) != ESP_OK) {
        return send_error(req, "500 Internal Server Error", "audio_failed",
                          "Player did not answer");
    }
    return send_command_result(req, &res);
}

static esp_err_t pause_post(httpd_req_t *req)
{
    return simple_post(req, WAV_CMD_PAUSE);
}

static esp_err_t resume_post(httpd_req_t *req)
{
    return simple_post(req, WAV_CMD_RESUME);
}

static esp_err_t stop_post(httpd_req_t *req)
{
    return simple_post(req, WAV_CMD_STOP);
}

static esp_err_t volume_post(httpd_req_t *req)
{
    if (!player_header_ok(req)) {
        return reject_without_header(req);
    }
    if (req->content_len == 0 || req->content_len > 8) {
        return send_error(req, "400 Bad Request", "bad_request", "Volume must be 0-100");
    }
    char body[16];
    esp_err_t err = read_body(req, body, sizeof(body), NULL);
    if (err != ESP_OK) {
        return send_error(req, "400 Bad Request", "bad_request", "Body could not be read");
    }
    errno = 0;
    char *end = NULL;
    long value = strtol(body, &end, 10);
    if (errno != 0 || end == body || *end != '\0' || value < 0 || value > 100) {
        return send_error(req, "400 Bad Request", "bad_request", "Volume must be 0-100");
    }

    wav_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type = WAV_CMD_SET_VOLUME;
    cmd.volume = (uint8_t)value;
    wav_cmd_result_t res;
    if (wav_player_cmd(&cmd, &res, pdMS_TO_TICKS(3000)) != ESP_OK) {
        return send_error(req, "500 Internal Server Error", "audio_failed",
                          "Player did not answer");
    }
    return send_command_result(req, &res);
}

esp_err_t web_player_start(void)
{
    if (s_server != NULL) {
        return ESP_OK;
    }
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = CONFIG_WEB_PLAYER_PORT;
    config.max_uri_handlers = 10;
    config.stack_size = 8192;
    config.task_priority = 3;
    config.core_id = 0;
    config.lru_purge_enable = true;

    esp_err_t err = httpd_start(&s_server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd_start failed: %s", esp_err_to_name(err));
        s_server = NULL;
        return err;
    }

    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = index_get},
        {.uri = "/app.js", .method = HTTP_GET, .handler = app_js_get},
        {.uri = "/style.css", .method = HTTP_GET, .handler = style_css_get},
        {.uri = "/api/list", .method = HTTP_GET, .handler = list_get},
        {.uri = "/api/state", .method = HTTP_GET, .handler = state_get},
        {.uri = "/api/play", .method = HTTP_POST, .handler = play_post},
        {.uri = "/api/pause", .method = HTTP_POST, .handler = pause_post},
        {.uri = "/api/resume", .method = HTTP_POST, .handler = resume_post},
        {.uri = "/api/stop", .method = HTTP_POST, .handler = stop_post},
        {.uri = "/api/volume", .method = HTTP_POST, .handler = volume_post},
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) {
        err = httpd_register_uri_handler(s_server, &uris[i]);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "register %s failed: %s", uris[i].uri, esp_err_to_name(err));
            httpd_stop(s_server);
            s_server = NULL;
            return err;
        }
    }

    ESP_LOGI(TAG, "HTTP server on port %d", CONFIG_WEB_PLAYER_PORT);
    return ESP_OK;
}

void web_player_set_selftest(bool running)
{
    s_selftest = running;
}
