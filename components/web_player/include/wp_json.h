/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Small fixed-buffer JSON writer. On overflow it sets ok=false and never
 * writes past the buffer.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "player_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    bool ok;
} wp_json_t;

void wp_json_init(wp_json_t *json, char *buf, size_t cap);

/** True when nothing has overflowed. */
bool wp_json_ok(const wp_json_t *json);

/** Append raw JSON text (caller guarantees valid JSON). */
bool wp_json_raw(wp_json_t *json, const char *text);

/** Append a JSON string literal with escaping. */
bool wp_json_str(wp_json_t *json, const char *text);

bool wp_json_u64(wp_json_t *json, uint64_t value);

bool wp_json_bool(wp_json_t *json, bool value);

/** Append the contract error object. */
bool wp_json_error(wp_json_t *json, const char *code, const char *message);

/** Append one Card Entry object. */
bool wp_json_entry(wp_json_t *json, const char *name, bool dir, uint64_t size, bool playable);

/** Append the GET /api/state object. */
bool wp_json_state(wp_json_t *json, const player_state_t *state, bool card);

#ifdef __cplusplus
}
#endif
