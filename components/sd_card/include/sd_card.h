/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Shared SD card lifetime: mount, unmount, presence and a use lock that keeps
 * the card mounted for the duration of a listing or a playback read.
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "sdmmc_cmd.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SD_CARD_MOUNT_POINT "/sdcard"
#define SD_CARD_FATFS_DRIVE "0:"

/** Mount the card if it is not mounted. */
esp_err_t sd_card_mount(void);

/** Unmount the card; waits for in-flight users of sd_card_lock(). */
esp_err_t sd_card_unmount(void);

/** True while the FAT volume is mounted. */
bool sd_card_is_mounted(void);

/**
 * @brief Make sure the card is usable.
 *
 * Mounts when unmounted. When mounted, verifies the card status and, on
 * failure, unmounts and remounts once (FR-016).
 */
esp_err_t sd_card_ensure(void);

const char *sd_card_mount_point(void);
const char *sd_card_fatfs_drive(void);

/** Mounted card handle, or NULL. Valid while no unmount can run. */
sdmmc_card_t *sd_card_handle(void);

/** Detail for the last mount failure ("" when not available). */
const char *sd_card_last_error(void);

/** Take the use lock; the card cannot be unmounted until sd_card_unlock(). */
esp_err_t sd_card_lock(TickType_t wait);
void sd_card_unlock(void);

#ifdef __cplusplus
}
#endif
