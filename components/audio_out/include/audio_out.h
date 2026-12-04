/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * ES8311 + I2S0 output shared by the audio check and the WAV player.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Open the codec and I2S0 for 16-bit PCM at a given rate.
 *
 * MCLK is 256 x fs. Opening while already open closes the previous session.
 */
esp_err_t audio_out_open(uint32_t rate_hz, uint8_t channels);

/** Write interleaved 16-bit PCM. The buffer must be internal/DMA capable. */
esp_err_t audio_out_write(const void *pcm, size_t bytes);

/** Set the output volume (0-100). */
esp_err_t audio_out_set_volume(uint8_t pct);

/** Enable or disable the power amplifier. */
void audio_out_pa(bool on);

/** Close the codec, I2S channel, I2C bus and the PA. Idempotent. */
void audio_out_close(void);

/** True while the codec is open and writable. */
bool audio_out_is_open(void);

/** Stage that failed during the last audio_out_open(). */
typedef enum {
    AUDIO_OUT_FAILURE_NONE = 0,
    AUDIO_OUT_FAILURE_CODEC,
    AUDIO_OUT_FAILURE_AMP,
    AUDIO_OUT_FAILURE_PLAYBACK,
} audio_out_failure_t;

audio_out_failure_t audio_out_last_failure(void);

/** Detail text for the last audio_out_open() failure ("" on success). */
const char *audio_out_last_error(void);

#ifdef __cplusplus
}
#endif
