/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "hwc_masked_input.h"

#include <string.h>

void hwc_secure_wipe(void *buf, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *)buf;
    while (len-- > 0) {
        *p++ = 0;
    }
}

hwc_line_status_t hwc_line_edit(char *buf, size_t cap, size_t *out_len, bool mask,
                                hwc_char_read_fn read_char, hwc_char_write_fn write_text, void *ctx)
{
    if (buf == NULL || cap < 2 || read_char == NULL || write_text == NULL) {
        return HWC_LINE_ABORTED;
    }

    size_t len = 0;
    bool too_long = false;
    buf[0] = '\0';

    for (;;) {
        int ch = read_char(ctx);
        if (ch < 0) {
            hwc_secure_wipe(buf, cap);
            return HWC_LINE_ABORTED;
        }

        if (ch == '\r' || ch == '\n') {
            write_text(ctx, "\r\n");
            if (too_long) {
                hwc_secure_wipe(buf, cap);
                return HWC_LINE_TOO_LONG;
            }
            buf[len] = '\0';
            if (out_len != NULL) {
                *out_len = len;
            }
            return HWC_LINE_OK;
        }

        if (ch == 0x03) { // Ctrl-C
            write_text(ctx, "\r\n");
            hwc_secure_wipe(buf, cap);
            return HWC_LINE_ABORTED;
        }

        if (ch == 0x08 || ch == 0x7F) { // backspace / DEL
            if (len > 0) {
                len--;
                buf[len] = '\0';
                write_text(ctx, "\b \b");
            }
            if (too_long) {
                too_long = false;
            }
            continue;
        }

        if (ch < 0x20 || ch > 0x7E) {
            continue;
        }

        if (len + 1 >= cap) {
            too_long = true; // refuse the character, do not echo it
            continue;
        }

        buf[len++] = (char)ch;
        buf[len] = '\0';
        if (mask) {
            write_text(ctx, "*");
        } else {
            char echo[2] = {(char)ch, '\0'};
            write_text(ctx, echo);
        }
    }
}
