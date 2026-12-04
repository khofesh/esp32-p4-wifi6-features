/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * WAV player task API. Commands are queued and answered synchronously.
 */
#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "player_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WAV_CMD_PLAY = 0,
    WAV_CMD_PAUSE,
    WAV_CMD_RESUME,
    WAV_CMD_STOP,
    WAV_CMD_SET_VOLUME,
    WAV_CMD_SUSPEND, /* internal: stop and enter self-test mode */
    WAV_CMD_RELEASE, /* internal: leave self-test mode */
} wav_cmd_type_t;

typedef struct {
    wav_cmd_type_t type;
    char path[PLAYER_PATH_MAX];
    uint8_t volume;
} wav_cmd_t;

typedef struct {
    player_err_t error;
    char message[PLAYER_MESSAGE_MAX];
    player_state_t state;
} wav_cmd_result_t;

/** Start the player tasks and allocate all buffers once. */
esp_err_t wav_player_start(void);

/** Queue a command and wait for its result. */
esp_err_t wav_player_cmd(const wav_cmd_t *cmd, wav_cmd_result_t *res, TickType_t wait);

/** Copy the current state. */
void wav_player_get_state(player_state_t *out);

/** Synchronous stop used before the self-test takes the hardware. */
void wav_player_suspend(void);

/** Clear the self-test gate after a run. */
void wav_player_release(void);

/** Default volume from Kconfig, before the first command. */
uint8_t wav_player_default_volume(void);

#ifdef __cplusplus
}
#endif
