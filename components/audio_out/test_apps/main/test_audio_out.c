/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app: open the codec at every supported rate and play 500 ms of
 * a 1 kHz square wave. Listen for a clean tone at each step.
 */
#include <stdint.h>
#include <stdio.h>

#include "audio_out.h"
#include "esp_heap_caps.h"
#include "unity.h"

#define BLOCK_FRAMES 1024

static void play_rate(uint32_t rate)
{
    printf("rate %u Hz: open\n", (unsigned)rate);
    TEST_ASSERT_EQUAL_INT(ESP_OK, audio_out_open(rate, 2));
    TEST_ASSERT_TRUE(audio_out_is_open());
    TEST_ASSERT_EQUAL_INT(ESP_OK, audio_out_set_volume(40));

    int16_t *block = heap_caps_aligned_alloc(64, BLOCK_FRAMES * 2 * sizeof(int16_t),
                                             MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    TEST_ASSERT_NOT_NULL(block);

    uint32_t total_frames = rate / 2;
    uint32_t phase = 0;
    uint32_t phase_step = (1000u * 65536u) / rate;
    audio_out_pa(true);
    for (uint32_t done = 0; done < total_frames; done += BLOCK_FRAMES) {
        uint32_t frames = total_frames - done;
        if (frames > BLOCK_FRAMES) {
            frames = BLOCK_FRAMES;
        }
        for (uint32_t i = 0; i < frames; i++) {
            phase = (phase + phase_step) & 0xffffu;
            int16_t sample = phase < 0x8000u ? 4000 : -4000;
            block[i * 2] = sample;
            block[i * 2 + 1] = sample;
        }
        TEST_ASSERT_EQUAL_INT(ESP_OK, audio_out_write(block, frames * 2 * sizeof(int16_t)));
    }
    audio_out_pa(false);
    audio_out_close();
    TEST_ASSERT_FALSE(audio_out_is_open());
    heap_caps_free(block);
    printf("rate %u Hz: done\n", (unsigned)rate);
}

TEST_CASE("audio_out plays at all six supported rates", "[audio_out]")
{
    const uint32_t rates[] = {8000, 16000, 22050, 32000, 44100, 48000};
    for (size_t i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) {
        play_rate(rates[i]);
    }
    printf("audio_out test app: done\n");
}

void app_main(void)
{
    unity_run_all_tests();
}
