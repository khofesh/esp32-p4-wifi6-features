/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "wp_path.h"

#include <stdio.h>
#include <string.h>

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

esp_err_t wp_path_decode(const char *in, char *out, size_t out_len)
{
    if (in == NULL || out == NULL || out_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t written = 0;
    for (size_t i = 0; in[i] != '\0'; i++) {
        unsigned char value = (unsigned char)in[i];
        if (value == '%') {
            if (in[i + 1] == '\0' || in[i + 2] == '\0') {
                return ESP_ERR_INVALID_ARG;
            }
            int hi = hex_value(in[i + 1]);
            int lo = hi >= 0 ? hex_value(in[i + 2]) : -1;
            if (hi < 0 || lo < 0) {
                return ESP_ERR_INVALID_ARG;
            }
            value = (unsigned char)((hi << 4) | lo);
            if (value == 0) {
                return ESP_ERR_INVALID_ARG;
            }
            i += 2;
        }
        if (written + 1 >= out_len) {
            return ESP_ERR_INVALID_SIZE;
        }
        out[written++] = (char)value;
    }
    out[written] = '\0';
    return ESP_OK;
}

bool wp_path_valid(const char *path)
{
    if (path == NULL || path[0] != '/') {
        return false;
    }
    size_t len = strlen(path);
    if (len >= WP_PATH_MAX) {
        return false;
    }
    if (len == 1) {
        return true;
    }
    if (path[len - 1] == '/') {
        return false;
    }

    const char *segment = path + 1;
    while (*segment != '\0') {
        const char *end = strchr(segment, '/');
        size_t seg_len = end != NULL ? (size_t)(end - segment) : strlen(segment);
        if (seg_len == 0) {
            return false;
        }
        if ((seg_len == 1 && segment[0] == '.') ||
            (seg_len == 2 && segment[0] == '.' && segment[1] == '.')) {
            return false;
        }
        for (size_t i = 0; i < seg_len; i++) {
            unsigned char c = (unsigned char)segment[i];
            if (c == '\\' || c == ':' || c < 0x20 || c == 0x7f) {
                return false;
            }
        }
        if (end == NULL) {
            break;
        }
        segment = end + 1;
    }
    return true;
}

esp_err_t wp_path_to_fs(const char *path, const char *mount, char *out, size_t out_len)
{
    if (!wp_path_valid(path) || mount == NULL || out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    int written = snprintf(out, out_len, "%s%s", mount, path);
    if (written < 0 || (size_t)written >= out_len) {
        return ESP_ERR_INVALID_SIZE;
    }
    return ESP_OK;
}

bool wp_is_hidden(const char *name, uint8_t attrib)
{
    if (name == NULL || name[0] == '\0') {
        return true;
    }
    if ((attrib & (WP_FAT_ATTRIB_HIDDEN | WP_FAT_ATTRIB_SYSTEM)) != 0) {
        return true;
    }
    return name[0] == '.';
}

bool wp_is_playable(const char *name, bool is_dir)
{
    if (name == NULL || is_dir) {
        return false;
    }
    size_t len = strlen(name);
    if (len < 4) {
        return false;
    }
    const char *dot = strrchr(name, '.');
    if (dot == NULL) {
        return false;
    }
    const char *slash = strrchr(name, '/');
    if (slash != NULL && dot < slash) {
        return false;
    }
    if (strlen(dot) != 4) {
        return false;
    }
    return (dot[1] == 'w' || dot[1] == 'W') && (dot[2] == 'a' || dot[2] == 'A') &&
           (dot[3] == 'v' || dot[3] == 'V');
}
