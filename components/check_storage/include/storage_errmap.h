/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure error mapping for the storage check (host-tested).
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "hwc.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Map esp_vfs_fat_sdmmc_mount() failure to a reason. */
hwc_reason_t storage_map_mount_error(esp_err_t err);

/** Map an errno from a file operation; `writing` selects the fallback token. */
hwc_reason_t storage_map_file_errno(int err_no, bool writing);

#ifdef __cplusplus
}
#endif
