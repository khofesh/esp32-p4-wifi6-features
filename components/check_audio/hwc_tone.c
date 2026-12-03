/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * A 1 kHz reference tone followed by a C-major scale (C5..C6). Everything is
 * generated at runtime; no PCM file is stored or read (FR-031).
 */
#include "hwc_tone.h"

#include <math.h>
#include <string.h>

#define PI_F 3.14159265358979323846f
#define RAMP_SAMPLES 160 /* 10 ms at 16 kHz */
#define AMPLITUDE 16400.0f

typedef enum {
    SEGMENT_SINE,
    SEGMENT_SILENCE,
} segment_kind_t;

typedef struct {
    segment_kind_t kind;
    float frequency;
    uint32_t samples;
    bool ramp;
} segment_t;

static const segment_t s_sequence[] = {
    {SEGMENT_SINE, 1000.0f, 16000, true},   /* 1.0 s reference tone */
    {SEGMENT_SILENCE, 0.0f, 2400, false},   /* 150 ms silence */
    {SEGMENT_SINE, 523.2511f, 6400, true},  /* C5 */
    {SEGMENT_SINE, 587.3295f, 6400, true},  /* D5 */
    {SEGMENT_SINE, 659.2551f, 6400, true},  /* E5 */
    {SEGMENT_SINE, 698.4565f, 6400, true},  /* F5 */
    {SEGMENT_SINE, 783.9909f, 6400, true},  /* G5 */
    {SEGMENT_SINE, 880.0000f, 6400, true},  /* A5 */
    {SEGMENT_SINE, 987.7666f, 6400, true},  /* B5 */
    {SEGMENT_SINE, 1046.5023f, 6400, true}, /* C6 */
};

#define SEGMENT_COUNT (sizeof(s_sequence) / sizeof(s_sequence[0]))

static size_t s_segment;
static uint32_t s_position;
static float s_phase;

static float envelope(const segment_t *segment, uint32_t position)
{
    if (!segment->ramp) {
        return 1.0f;
    }
    float attack = (float)position / (float)RAMP_SAMPLES;
    uint32_t remaining = segment->samples - 1 - position;
    float release = (float)remaining / (float)RAMP_SAMPLES;
    float env = attack < release ? attack : release;
    if (env > 1.0f) {
        env = 1.0f;
    }
    if (env < 0.0f) {
        env = 0.0f;
    }
    return env;
}

static int16_t next_sample(void)
{
    if (s_segment >= SEGMENT_COUNT) {
        return 0;
    }

    const segment_t *segment = &s_sequence[s_segment];
    int16_t value = 0;
    if (segment->kind == SEGMENT_SINE) {
        float env = envelope(segment, s_position);
        value = (int16_t)lrintf(sinf(s_phase) * AMPLITUDE * env);
        s_phase += 2.0f * PI_F * segment->frequency / (float)HWC_TONE_SAMPLE_RATE;
        while (s_phase >= 2.0f * PI_F) {
            s_phase -= 2.0f * PI_F;
        }
    }

    s_position++;
    if (s_position >= segment->samples) {
        s_segment++;
        s_position = 0;
        s_phase = 0.0f;
    }
    return value;
}

void hwc_tone_init(void)
{
    s_segment = 0;
    s_position = 0;
    s_phase = 0.0f;
}

bool hwc_tone_next_frame(int16_t *buf, size_t n)
{
    if (buf == NULL) {
        return false;
    }
    if (s_segment >= SEGMENT_COUNT && s_position == 0) {
        // A fresh call after the sequence ended still returns silence; callers
        // stop after the false return, so this is only a safety net.
        memset(buf, 0, n * sizeof(buf[0]));
        return false;
    }

    for (size_t i = 0; i < n; i++) {
        buf[i] = next_sample();
    }
    return s_segment < SEGMENT_COUNT;
}

uint32_t hwc_tone_total_samples(void)
{
    uint32_t total = 0;
    for (size_t i = 0; i < SEGMENT_COUNT; i++) {
        total += s_sequence[i].samples;
    }
    return total;
}
