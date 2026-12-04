/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "player_state.h"

#include <stdio.h>
#include <string.h>

const char *player_err_token(player_err_t err)
{
    switch (err) {
    case PLAYER_OK:
        return "ok";
    case PLAYER_ERR_BAD_PATH:
        return "bad_path";
    case PLAYER_ERR_BAD_REQUEST:
        return "bad_request";
    case PLAYER_ERR_NOT_FOUND:
        return "not_found";
    case PLAYER_ERR_SD_UNAVAILABLE:
        return "sd_unavailable";
    case PLAYER_ERR_UNSUPPORTED_FORMAT:
        return "unsupported_format";
    case PLAYER_ERR_CORRUPT_FILE:
        return "corrupt_file";
    case PLAYER_ERR_AUDIO_FAILED:
        return "audio_failed";
    case PLAYER_ERR_INVALID_STATE:
        return "invalid_state";
    case PLAYER_ERR_SELFTEST_RUNNING:
        return "selftest_running";
    case PLAYER_ERR_INTERNAL:
    default:
        return "internal";
    }
}

const char *player_state_token(player_state_code_t state)
{
    switch (state) {
    case PLAYER_STATE_PLAYING:
        return "playing";
    case PLAYER_STATE_PAUSED:
        return "paused";
    case PLAYER_STATE_ERROR:
        return "error";
    case PLAYER_STATE_STOPPED:
    default:
        return "stopped";
    }
}

void player_state_init(player_state_t *state, uint8_t volume)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->state = PLAYER_STATE_STOPPED;
    state->volume = volume > 100 ? 100 : volume;
}

bool player_path_valid(const char *path)
{
    if (path == NULL || path[0] != '/') {
        return false;
    }
    size_t len = strlen(path);
    if (len >= PLAYER_PATH_MAX || (len > 1 && path[len - 1] == '/')) {
        return false;
    }
    const char *segment = path + 1;
    while (*segment != '\0') {
        const char *end = strchr(segment, '/');
        size_t seg_len = end != NULL ? (size_t)(end - segment) : strlen(segment);
        if (seg_len == 0) {
            return false;
        }
        if ((seg_len == 1 && segment[0] == '.') ||
            (seg_len == 2 && segment[0] == '.' && segment[1] == '.')) {
            return false;
        }
        for (size_t i = 0; i < seg_len; i++) {
            unsigned char c = (unsigned char)segment[i];
            if (c == '\\' || c == ':' || c < 0x20 || c == 0x7f) {
                return false;
            }
        }
        if (end == NULL) {
            break;
        }
        segment = end + 1;
    }
    return true;
}

static void set_error(player_state_t *state, player_err_t err, const char *message)
{
    state->error = err;
    if (message == NULL) {
        switch (err) {
        case PLAYER_ERR_BAD_PATH:
            message = "Invalid path";
            break;
        case PLAYER_ERR_NOT_FOUND:
            message = "File not found";
            break;
        case PLAYER_ERR_SD_UNAVAILABLE:
            message = "SD card not available";
            break;
        case PLAYER_ERR_UNSUPPORTED_FORMAT:
            message = "Unsupported format";
            break;
        case PLAYER_ERR_CORRUPT_FILE:
            message = "Not a valid WAV file";
            break;
        case PLAYER_ERR_AUDIO_FAILED:
            message = "Speaker could not be started";
            break;
        case PLAYER_ERR_SELFTEST_RUNNING:
            message = "Self-test running";
            break;
        case PLAYER_ERR_INVALID_STATE:
            message = "Nothing is playing";
            break;
        case PLAYER_ERR_BAD_REQUEST:
            message = "Bad request";
            break;
        default:
            message = "Internal error";
            break;
        }
    }
    snprintf(state->error_message, sizeof(state->error_message), "%s", message);
}

static void clear_error(player_state_t *state)
{
    state->error = PLAYER_OK;
    state->error_message[0] = '\0';
}

static void clear_file(player_state_t *state)
{
    state->file[0] = '\0';
    state->position_ms = 0;
    state->duration_ms = 0;
}

player_err_t player_state_apply(player_state_t *state, const player_event_t *event,
                                player_action_t *action)
{
    if (state == NULL || event == NULL) {
        return PLAYER_ERR_INTERNAL;
    }
    if (action != NULL) {
        memset(action, 0, sizeof(*action));
    }

    if (event->type == PLAYER_EVENT_SELFTEST_START) {
        state->selftest = true;
        state->state = PLAYER_STATE_STOPPED;
        clear_file(state);
        clear_error(state);
        if (action != NULL) {
            action->flags =
                PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_PA_OFF | PLAYER_ACTION_CODEC_CLOSE;
        }
        return PLAYER_OK;
    }
    if (event->type == PLAYER_EVENT_SELFTEST_END) {
        state->selftest = false;
        return PLAYER_OK;
    }

    if (state->selftest && event->type != PLAYER_EVENT_SET_VOLUME) {
        return PLAYER_ERR_SELFTEST_RUNNING;
    }

    switch (event->type) {
    case PLAYER_EVENT_PLAY: {
        if (!player_path_valid(event->path)) {
            return PLAYER_ERR_BAD_PATH;
        }
        if (event->error != PLAYER_OK) {
            state->state = PLAYER_STATE_ERROR;
            snprintf(state->file, sizeof(state->file), "%s", event->path);
            state->position_ms = 0;
            state->duration_ms = 0;
            set_error(state, event->error, event->error_message);
            if (action != NULL) {
                action->flags =
                    PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_PA_OFF | PLAYER_ACTION_CODEC_CLOSE;
            }
            return event->error;
        }
        bool resume_same =
            state->state == PLAYER_STATE_PAUSED && strcmp(state->file, event->path) == 0;
        if (resume_same) {
            state->state = PLAYER_STATE_PLAYING;
            clear_error(state);
            if (action != NULL) {
                action->flags = PLAYER_ACTION_PA_ON;
            }
            return PLAYER_OK;
        }
        state->state = PLAYER_STATE_PLAYING;
        snprintf(state->file, sizeof(state->file), "%s", event->path);
        state->position_ms = 0;
        state->duration_ms = event->duration_ms;
        clear_error(state);
        if (action != NULL) {
            action->flags =
                PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_OPEN_FILE | PLAYER_ACTION_PA_ON;
            action->open_path = state->file;
        }
        return PLAYER_OK;
    }
    case PLAYER_EVENT_PAUSE:
        if (state->state != PLAYER_STATE_PLAYING) {
            return PLAYER_ERR_INVALID_STATE;
        }
        state->state = PLAYER_STATE_PAUSED;
        if (action != NULL) {
            action->flags = PLAYER_ACTION_PA_OFF;
        }
        return PLAYER_OK;
    case PLAYER_EVENT_RESUME:
        if (state->state != PLAYER_STATE_PAUSED) {
            return PLAYER_ERR_INVALID_STATE;
        }
        state->state = PLAYER_STATE_PLAYING;
        if (action != NULL) {
            action->flags = PLAYER_ACTION_PA_ON;
        }
        return PLAYER_OK;
    case PLAYER_EVENT_STOP:
        if (state->state == PLAYER_STATE_STOPPED) {
            return PLAYER_OK;
        }
        state->state = PLAYER_STATE_STOPPED;
        clear_file(state);
        clear_error(state);
        if (action != NULL) {
            action->flags =
                PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_PA_OFF | PLAYER_ACTION_CODEC_CLOSE;
        }
        return PLAYER_OK;
    case PLAYER_EVENT_END:
        if (state->state != PLAYER_STATE_PLAYING) {
            return PLAYER_ERR_INVALID_STATE;
        }
        state->state = PLAYER_STATE_STOPPED;
        clear_file(state);
        clear_error(state);
        if (action != NULL) {
            action->flags =
                PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_PA_OFF | PLAYER_ACTION_CODEC_CLOSE;
        }
        return PLAYER_OK;
    case PLAYER_EVENT_FAIL:
        if (state->state != PLAYER_STATE_PLAYING && state->state != PLAYER_STATE_PAUSED) {
            return PLAYER_ERR_INVALID_STATE;
        }
        state->state = PLAYER_STATE_ERROR;
        set_error(state, event->error != PLAYER_OK ? event->error : PLAYER_ERR_INTERNAL,
                  event->error_message);
        if (action != NULL) {
            action->flags =
                PLAYER_ACTION_CLOSE_FILE | PLAYER_ACTION_PA_OFF | PLAYER_ACTION_CODEC_CLOSE;
        }
        return PLAYER_OK;
    case PLAYER_EVENT_SET_VOLUME:
        if (event->volume > 100) {
            return PLAYER_ERR_BAD_REQUEST;
        }
        state->volume = event->volume;
        return PLAYER_OK;
    case PLAYER_EVENT_SELFTEST_START:
    case PLAYER_EVENT_SELFTEST_END:
        return PLAYER_OK;
    default:
        return PLAYER_ERR_INTERNAL;
    }
}
