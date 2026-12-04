/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure player state reducer (host-tested). No IDF dependencies.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_PATH_MAX 512
#define PLAYER_MESSAGE_MAX 128

typedef enum {
    PLAYER_STATE_STOPPED = 0,
    PLAYER_STATE_PLAYING,
    PLAYER_STATE_PAUSED,
    PLAYER_STATE_ERROR,
} player_state_code_t;

typedef enum {
    PLAYER_OK = 0,
    PLAYER_ERR_BAD_PATH,
    PLAYER_ERR_BAD_REQUEST,
    PLAYER_ERR_NOT_FOUND,
    PLAYER_ERR_SD_UNAVAILABLE,
    PLAYER_ERR_UNSUPPORTED_FORMAT,
    PLAYER_ERR_CORRUPT_FILE,
    PLAYER_ERR_AUDIO_FAILED,
    PLAYER_ERR_INVALID_STATE,
    PLAYER_ERR_SELFTEST_RUNNING,
    PLAYER_ERR_INTERNAL,
} player_err_t;

typedef enum {
    PLAYER_EVENT_PLAY = 0,
    PLAYER_EVENT_PAUSE,
    PLAYER_EVENT_RESUME,
    PLAYER_EVENT_STOP,
    PLAYER_EVENT_END,
    PLAYER_EVENT_FAIL,
    PLAYER_EVENT_SELFTEST_START,
    PLAYER_EVENT_SELFTEST_END,
    PLAYER_EVENT_SET_VOLUME,
} player_event_type_t;

typedef struct {
    player_event_type_t type;
    const char *path;     /* PLAY */
    uint32_t duration_ms; /* PLAY success */
    uint8_t volume;       /* SET_VOLUME */
    player_err_t error;   /* PLAY failure (not PLAYER_OK), FAIL */
    const char *error_message;
} player_event_t;

typedef enum {
    PLAYER_ACTION_OPEN_FILE = 1u << 0,
    PLAYER_ACTION_CLOSE_FILE = 1u << 1,
    PLAYER_ACTION_PA_OFF = 1u << 2,
    PLAYER_ACTION_CODEC_CLOSE = 1u << 3,
    PLAYER_ACTION_PA_ON = 1u << 4,
} player_action_flag_t;

typedef struct {
    uint32_t flags;
    const char *open_path;
} player_action_t;

typedef struct {
    player_state_code_t state;
    char file[PLAYER_PATH_MAX];
    uint32_t position_ms;
    uint32_t duration_ms;
    uint8_t volume;
    player_err_t error;
    char error_message[PLAYER_MESSAGE_MAX];
    bool selftest;
} player_state_t;

/** Stable token for the JSON API, e.g. "unsupported_format". */
const char *player_err_token(player_err_t err);

/** Stable token for the state, e.g. "playing". */
const char *player_state_token(player_state_code_t state);

/** Reset to stopped with the given volume. */
void player_state_init(player_state_t *state, uint8_t volume);

/** True for an absolute card path that satisfies the path rules. */
bool player_path_valid(const char *path);

/**
 * @brief Apply one event.
 *
 * @param[in,out] state Current state.
 * @param[in] event Event to apply.
 * @param[out] action Side effects the task must perform. May be NULL.
 * @return PLAYER_OK on success, or the command/transition error.
 */
player_err_t player_state_apply(player_state_t *state, const player_event_t *event,
                                player_action_t *action);

#ifdef __cplusplus
}
#endif
