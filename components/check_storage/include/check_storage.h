/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#pragma once

#include "hwc.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Run the SD card storage check. Never aborts; returns a reason on failure. */
hwc_result_t storage_check_run(hwc_report_t *report);

#ifdef __cplusplus
}
#endif
