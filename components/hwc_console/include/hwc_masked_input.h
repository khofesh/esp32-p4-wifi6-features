/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure line editor with optional masking, used by wifi_set. Injectable read
 * and echo callbacks keep it host-testable and independent of the UART.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "cred_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Read one byte (0-255) or a negative value on end of input. */
typedef int (*hwc_char_read_fn)(void *ctx);

/** Write a NUL-terminated string to the terminal. */
typedef void (*hwc_char_write_fn)(void *ctx, const char *text);

typedef enum {
    HWC_LINE_OK = 0,
    HWC_LINE_ABORTED = -2,
    HWC_LINE_TOO_LONG = CRED_E_PASS_LONG,
} hwc_line_status_t;

/**
 * @brief Read one line, optionally echoing '*' instead of the content.
 *
 * Printable characters are stored until cap-1. One more character is refused
 * without echo and the result becomes HWC_LINE_TOO_LONG on Enter. Backspace
 * removes one character and echoes "\\b \\b". Ctrl-C aborts and zeroes the
 * buffer.
 *
 * @param[out] buf Destination buffer.
 * @param[in] cap Capacity including the NUL terminator.
 * @param[out] out_len Number of stored bytes on HWC_LINE_OK. May be NULL.
 * @param[in] mask true to echo '*' for each character.
 * @return HWC_LINE_OK, HWC_LINE_ABORTED or HWC_LINE_TOO_LONG.
 */
hwc_line_status_t hwc_line_edit(char *buf, size_t cap, size_t *out_len, bool mask,
                                hwc_char_read_fn read_char, hwc_char_write_fn write_text,
                                void *ctx);

/** Wipe memory in a way the optimizer cannot remove. */
void hwc_secure_wipe(void *buf, size_t len);

#ifdef __cplusplus
}
#endif
