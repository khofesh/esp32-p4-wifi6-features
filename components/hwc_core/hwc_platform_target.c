/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * ESP32-P4 implementation of the runner clock.
 */
#include <stdint.h>

#include "esp_timer.h"

uint64_t hwc_platform_now_us(void)
{
    return (uint64_t)esp_timer_get_time();
}
