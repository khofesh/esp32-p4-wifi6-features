/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure, deterministic test-sound generator (16 kHz mono int16). Host-tested.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HWC_TONE_SAMPLE_RATE 16000
#define HWC_TONE_FRAME_SAMPLES 320 /* 20 ms */

/** Reset the generator. */
void hwc_tone_init(void);

/**
 * @brief Fill one frame with the next samples, padding with silence after the end.
 *
 * @return true if more frames remain, false when this was the last frame.
 */
bool hwc_tone_next_frame(int16_t *buf, size_t n);

/** Total sequence length in samples (1.0 s tone + 150 ms silence + 8 x 400 ms). */
uint32_t hwc_tone_total_samples(void);

#ifdef __cplusplus
}
#endif
