/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure path rules and card-entry filters (host-tested).
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WP_PATH_MAX 512

/* FatFs attribute bits (ff.h AM_HID / AM_SYS). */
#define WP_FAT_ATTRIB_HIDDEN 0x02
#define WP_FAT_ATTRIB_SYSTEM 0x04

/** Percent-decode `in` into `out`. Rejects bad escapes, %00 and truncation. */
esp_err_t wp_path_decode(const char *in, char *out, size_t out_len);

/** Enforce the data-model path rules on an already decoded path. */
bool wp_path_valid(const char *path);

/** Join a decoded card path with the VFS mount point. */
esp_err_t wp_path_to_fs(const char *path, const char *mount, char *out, size_t out_len);

/** Exclude AM_HID, AM_SYS and dot-files. */
bool wp_is_hidden(const char *name, uint8_t attrib);

/** True for a file whose extension is .wav, any case. */
bool wp_is_playable(const char *name, bool is_dir);

#ifdef __cplusplus
}
#endif
