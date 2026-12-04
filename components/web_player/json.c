/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "wp_json.h"

#include <stdio.h>
#include <string.h>

static bool reserve(wp_json_t *json, size_t bytes)
{
    if (!json->ok || json->buf == NULL || json->cap == 0) {
        json->ok = false;
        return false;
    }
    if (json->len + bytes >= json->cap) {
        json->ok = false;
        return false;
    }
    return true;
}

static bool put_bytes(wp_json_t *json, const char *data, size_t len)
{
    if (!reserve(json, len)) {
        return false;
    }
    memcpy(json->buf + json->len, data, len);
    json->len += len;
    json->buf[json->len] = '\0';
    return true;
}

void wp_json_init(wp_json_t *json, char *buf, size_t cap)
{
    if (json == NULL) {
        return;
    }
    json->buf = buf;
    json->cap = cap;
    json->len = 0;
    json->ok = buf != NULL && cap > 0;
    if (json->ok) {
        buf[0] = '\0';
    }
}

bool wp_json_ok(const wp_json_t *json)
{
    return json != NULL && json->ok;
}

bool wp_json_raw(wp_json_t *json, const char *text)
{
    if (text == NULL) {
        return false;
    }
    return put_bytes(json, text, strlen(text));
}

bool wp_json_str(wp_json_t *json, const char *text)
{
    if (text == NULL) {
        text = "";
    }
    if (!put_bytes(json, "\"", 1)) {
        return false;
    }
    for (const unsigned char *p = (const unsigned char *)text; *p != '\0'; p++) {
        char escaped[8];
        if (*p == '"' || *p == '\\') {
            escaped[0] = '\\';
            escaped[1] = (char)*p;
            if (!put_bytes(json, escaped, 2)) {
                return false;
            }
        } else if (*p < 0x20) {
            int n = snprintf(escaped, sizeof(escaped), "\\u%04x", (unsigned)*p);
            if (!put_bytes(json, escaped, (size_t)n)) {
                return false;
            }
        } else {
            if (!put_bytes(json, (const char *)p, 1)) {
                return false;
            }
        }
    }
    return put_bytes(json, "\"", 1);
}

bool wp_json_u64(wp_json_t *json, uint64_t value)
{
    char buffer[24];
    int n = snprintf(buffer, sizeof(buffer), "%llu", (unsigned long long)value);
    if (n < 0) {
        return false;
    }
    return put_bytes(json, buffer, (size_t)n);
}

bool wp_json_bool(wp_json_t *json, bool value)
{
    return put_bytes(json, value ? "true" : "false", value ? 4 : 5);
}

bool wp_json_error(wp_json_t *json, const char *code, const char *message)
{
    return wp_json_raw(json, "{\"error\":{\"code\":") && wp_json_str(json, code) &&
           wp_json_raw(json, ",\"message\":") && wp_json_str(json, message) &&
           wp_json_raw(json, "}}");
}

bool wp_json_entry(wp_json_t *json, const char *name, bool dir, uint64_t size, bool playable)
{
    if (!wp_json_raw(json, "{\"name\":") || !wp_json_str(json, name) ||
        !wp_json_raw(json, ",\"dir\":") || !wp_json_bool(json, dir)) {
        return false;
    }
    if (!dir) {
        if (!wp_json_raw(json, ",\"size\":") || !wp_json_u64(json, size) ||
            !wp_json_raw(json, ",\"playable\":") || !wp_json_bool(json, playable)) {
            return false;
        }
    }
    return wp_json_raw(json, "}");
}

bool wp_json_state(wp_json_t *json, const player_state_t *state, bool card)
{
    if (state == NULL) {
        return false;
    }
    if (!wp_json_raw(json, "{\"state\":") || !wp_json_str(json, player_state_token(state->state)) ||
        !wp_json_raw(json, ",\"file\":") || !wp_json_str(json, state->file) ||
        !wp_json_raw(json, ",\"position_ms\":") || !wp_json_u64(json, state->position_ms) ||
        !wp_json_raw(json, ",\"duration_ms\":") || !wp_json_u64(json, state->duration_ms) ||
        !wp_json_raw(json, ",\"volume\":") || !wp_json_u64(json, state->volume) ||
        !wp_json_raw(json, ",\"selftest\":") || !wp_json_bool(json, state->selftest) ||
        !wp_json_raw(json, ",\"card\":") || !wp_json_bool(json, card) ||
        !wp_json_raw(json, ",\"error\":")) {
        return false;
    }
    if (state->state == PLAYER_STATE_ERROR) {
        player_err_t err = state->error != PLAYER_OK ? state->error : PLAYER_ERR_INTERNAL;
        const char *message =
            state->error_message[0] != '\0' ? state->error_message : player_err_token(err);
        if (!wp_json_raw(json, "{\"code\":") || !wp_json_str(json, player_err_token(err)) ||
            !wp_json_raw(json, ",\"message\":") || !wp_json_str(json, message) ||
            !wp_json_raw(json, "}")) {
            return false;
        }
    } else if (!wp_json_raw(json, "null")) {
        return false;
    }
    return wp_json_raw(json, "}");
}
