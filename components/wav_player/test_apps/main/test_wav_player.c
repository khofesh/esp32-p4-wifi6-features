/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app: generate a WAV on the card, play it to the end, then play
 * again and stop within one second.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "player_state.h"
#include "sd_card.h"
#include "unity.h"
#include "wav_player.h"

#define TEST_PATH "/player_test.wav"
#define TEST_RATE 48000
#define TEST_SECONDS 2

static void put16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static void write_test_wav(void)
{
    char path[64];
    snprintf(path, sizeof(path), "%s%s", sd_card_mount_point(), TEST_PATH);
    FILE *file = fopen(path, "wb");
    TEST_ASSERT_NOT_NULL(file);

    uint8_t header[44];
    uint32_t data_bytes = TEST_RATE * TEST_SECONDS * 4;
    memcpy(header, "RIFF", 4);
    put32(header + 4, 36 + data_bytes);
    memcpy(header + 8, "WAVEfmt ", 8);
    put32(header + 16, 16);
    put16(header + 20, 1);
    put16(header + 22, 2);
    put32(header + 24, TEST_RATE);
    put32(header + 28, TEST_RATE * 4);
    put16(header + 32, 4);
    put16(header + 34, 16);
    memcpy(header + 36, "data", 4);
    put32(header + 40, data_bytes);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)sizeof(header), fwrite(header, 1, sizeof(header), file));

    int16_t block[1024];
    uint32_t phase = 0;
    uint32_t phase_step = (1000u * 65536u) / TEST_RATE;
    uint32_t frames = TEST_RATE * TEST_SECONDS;
    while (frames > 0) {
        uint32_t count = frames > 1024 ? 1024 : frames;
        for (uint32_t i = 0; i < count; i++) {
            phase = (phase + phase_step) & 0xffffu;
            int16_t sample = phase < 0x8000u ? 3000 : -3000;
            block[i * 2] = sample;
            block[i * 2 + 1] = sample;
        }
        TEST_ASSERT_EQUAL_UINT32(count * 4, fwrite(block, 1, count * 4, file));
        frames -= count;
    }
    fclose(file);
}

static void wait_for_state(player_state_code_t wanted, uint32_t timeout_ms)
{
    int64_t deadline = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
    player_state_t state;
    for (;;) {
        wav_player_get_state(&state);
        if (state.state == wanted) {
            return;
        }
        if (esp_timer_get_time() > deadline) {
            TEST_ASSERT_EQUAL_INT(wanted, state.state);
            return;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void send_play(void)
{
    wav_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type = WAV_CMD_PLAY;
    snprintf(cmd.path, sizeof(cmd.path), "%s", TEST_PATH);
    player_state_t state;
    wav_player_get_state(&state);
    cmd.volume = state.volume;
    wav_cmd_result_t result;
    TEST_ASSERT_EQUAL_INT(ESP_OK, wav_player_cmd(&cmd, &result, pdMS_TO_TICKS(3000)));
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, result.error);
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, result.state.state);
}

TEST_CASE("wav player plays a file to the end and stops quickly", "[wav_player]")
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_mount());
    TEST_ASSERT_EQUAL_INT(ESP_OK, wav_player_start());
    write_test_wav();

    printf("play to end\n");
    send_play();
    wait_for_state(PLAYER_STATE_STOPPED, 6000);

    printf("play and stop\n");
    send_play();
    vTaskDelay(pdMS_TO_TICKS(500));
    int64_t start = esp_timer_get_time();
    wav_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.type = WAV_CMD_STOP;
    wav_cmd_result_t result;
    TEST_ASSERT_EQUAL_INT(ESP_OK, wav_player_cmd(&cmd, &result, pdMS_TO_TICKS(2000)));
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, result.error);
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, result.state.state);
    int64_t elapsed_ms = (esp_timer_get_time() - start) / 1000;
    printf("stop took %lld ms\n", (long long)elapsed_ms);
    TEST_ASSERT_TRUE(elapsed_ms <= 1000);

    char path[64];
    snprintf(path, sizeof(path), "%s%s", sd_card_mount_point(), TEST_PATH);
    unlink(path);
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_unmount());
    printf("wav_player test app: done\n");
}

void app_main(void)
{
    unity_run_all_tests();
}
