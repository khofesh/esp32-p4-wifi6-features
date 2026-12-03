/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Linux-host implementation of the runner clock. Host tests normally inject a
 * fake clock; this default just advances one millisecond per reading.
 */
#include <stdint.h>

static uint64_t s_now_us;

uint64_t hwc_platform_now_us(void)
{
    s_now_us += 1000;
    return s_now_us;
}
