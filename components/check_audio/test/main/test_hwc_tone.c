/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "hwc_tone.h"
#include "unity.h"

#define MAX_SAMPLES 72000

static int16_t *generate(size_t *out_count)
{
    int16_t *samples = calloc(MAX_SAMPLES, sizeof(int16_t));
    TEST_ASSERT_NOT_NULL(samples);

    hwc_tone_init();
    size_t count = 0;
    for (;;) {
        int16_t frame[HWC_TONE_FRAME_SAMPLES];
        bool more = hwc_tone_next_frame(frame, HWC_TONE_FRAME_SAMPLES);
        TEST_ASSERT_TRUE(count + HWC_TONE_FRAME_SAMPLES <= MAX_SAMPLES);
        memcpy(samples + count, frame, sizeof(frame));
        count += HWC_TONE_FRAME_SAMPLES;
        if (!more) {
            break;
        }
    }
    *out_count = count;
    return samples;
}

static size_t zero_crossings(const int16_t *samples, size_t count)
{
    size_t crossings = 0;
    for (size_t i = 1; i < count; i++) {
        bool prev_negative = samples[i - 1] < 0;
        bool now_negative = samples[i] < 0;
        if (prev_negative != now_negative) {
            crossings++;
        }
    }
    return crossings;
}

static int16_t peak(const int16_t *samples, size_t count)
{
    int16_t max_value = 0;
    for (size_t i = 0; i < count; i++) {
        int16_t value = samples[i] < 0 ? (int16_t)-samples[i] : samples[i];
        if (value > max_value) {
            max_value = value;
        }
    }
    return max_value;
}

TEST_CASE("test sound has the documented shape and timing", "[audio][tone]")
{
    size_t count = 0;
    int16_t *samples = generate(&count);

    TEST_ASSERT_TRUE(count >= 69600);
    TEST_ASSERT_TRUE(count <= 70000);
    double seconds = (double)count / HWC_TONE_SAMPLE_RATE;
    TEST_ASSERT_TRUE(seconds > 4.3 && seconds < 4.5);

    // 1.0 s of 1 kHz reference tone.
    size_t tone_count = 16000;
    size_t crossings = zero_crossings(samples, tone_count);
    TEST_ASSERT_TRUE(crossings > 1900 && crossings < 2100);

    int16_t tone_peak = peak(samples, tone_count);
    TEST_ASSERT_TRUE(tone_peak > 15000 && tone_peak < 17500);
    double dbfs = 20.0 * log10((double)tone_peak / 32767.0);
    TEST_ASSERT_TRUE(dbfs > -6.5 && dbfs < -5.5);

    // 150 ms of silence.
    for (size_t i = tone_count; i < tone_count + 2400; i++) {
        TEST_ASSERT_EQUAL_INT(0, samples[i]);
    }

    // 8 notes, C5..C6, 400 ms each, within 1% by zero-crossing count.
    static const double expected[] = {523.2511, 587.3295, 659.2551, 698.4565,
                                      783.9909, 880.0000, 987.7666, 1046.5023};
    size_t offset = tone_count + 2400;
    for (size_t note = 0; note < 8; note++) {
        // Skip the ramps when measuring the frequency.
        const size_t skip = 200;
        const size_t window = 6400 - 2 * skip;
        size_t note_crossings = zero_crossings(samples + offset + skip, window);
        double measured = (double)note_crossings / (2.0 * (double)window / HWC_TONE_SAMPLE_RATE);
        double error = fabs(measured - expected[note]) / expected[note];
        TEST_ASSERT_TRUE(error < 0.01);

        // Release ends at zero and the next note attacks from zero.
        TEST_ASSERT_TRUE(abs(samples[offset + 6400 - 1]) < 100);
        TEST_ASSERT_TRUE(abs(samples[offset + 6400]) < 100);
        offset += 6400;
    }
}

TEST_CASE("generator is deterministic", "[audio][tone]")
{
    size_t first_count = 0;
    size_t second_count = 0;
    int16_t *first = generate(&first_count);
    int16_t *second = generate(&second_count);

    TEST_ASSERT_EQUAL_UINT32((uint32_t)first_count, (uint32_t)second_count);
    TEST_ASSERT_EQUAL_INT(0, memcmp(first, second, first_count * sizeof(int16_t)));

    free(first);
    free(second);
}
