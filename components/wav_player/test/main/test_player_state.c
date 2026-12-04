/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <string.h>

#include "player_state.h"
#include "unity.h"

static player_state_t s_state;
static player_action_t s_action;

static void setup(void)
{
    player_state_init(&s_state, 60);
    memset(&s_action, 0, sizeof(s_action));
}

static player_err_t play_ok(const char *path, uint32_t duration_ms)
{
    player_event_t event = {
        .type = PLAYER_EVENT_PLAY,
        .path = path,
        .duration_ms = duration_ms,
        .error = PLAYER_OK,
    };
    return player_state_apply(&s_state, &event, &s_action);
}

static player_err_t play_fail(const char *path, player_err_t error)
{
    player_event_t event = {
        .type = PLAYER_EVENT_PLAY,
        .path = path,
        .error = error,
        .error_message = "boom",
    };
    return player_state_apply(&s_state, &event, &s_action);
}

static player_err_t simple(player_event_type_t type)
{
    player_event_t event = {.type = type};
    return player_state_apply(&s_state, &event, &s_action);
}

static player_err_t set_volume(uint8_t volume)
{
    player_event_t event = {.type = PLAYER_EVENT_SET_VOLUME, .volume = volume};
    return player_state_apply(&s_state, &event, &s_action);
}

TEST_CASE("play succeeds from every state", "[player][state]")
{
    setup();
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/a.wav", 1000));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_EQUAL_STRING("/a.wav", s_state.file);
    TEST_ASSERT_EQUAL_UINT32(1000, s_state.duration_ms);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_OPEN_FILE) != 0);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_ON) != 0);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/b.wav", 2000));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_EQUAL_STRING("/b.wav", s_state.file);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CLOSE_FILE) != 0);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_OPEN_FILE) != 0);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_PAUSE));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PAUSED, s_state.state);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/b.wav", 2000));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_ON) != 0);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_OPEN_FILE) == 0);

    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_NOT_FOUND, play_fail("/missing.wav", PLAYER_ERR_NOT_FOUND));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/c.wav", 3000));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_EQUAL_STRING("/c.wav", s_state.file);
}

TEST_CASE("rejected play enters error and releases the output", "[player][state]")
{
    setup();
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/a.wav", 1000));
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_UNSUPPORTED_FORMAT,
                          play_fail("/a.wav", PLAYER_ERR_UNSUPPORTED_FORMAT));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_UNSUPPORTED_FORMAT, s_state.error);
    TEST_ASSERT_EQUAL_STRING("boom", s_state.error_message);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_OFF) != 0);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CODEC_CLOSE) != 0);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CLOSE_FILE) != 0);

    player_state_init(&s_state, 60);
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_CORRUPT_FILE, play_fail("/x.wav", PLAYER_ERR_CORRUPT_FILE));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
}

TEST_CASE("invalid paths leave the state unchanged", "[player][state]")
{
    setup();
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/a.wav", 1000));
    const char *bad[] = {NULL, "", "a.wav", "/../x", "/a/../b", "/a\\b", "/a:b", "/a/", "/a//b"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        memset(&s_action, 0xff, sizeof(s_action));
        TEST_ASSERT_EQUAL_INT(PLAYER_ERR_BAD_PATH, play_ok(bad[i], 1000));
        TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
        TEST_ASSERT_EQUAL_STRING("/a.wav", s_state.file);
        TEST_ASSERT_EQUAL_UINT32(0, s_action.flags);
    }

    char long_path[PLAYER_PATH_MAX + 2];
    memset(long_path, 'a', sizeof(long_path));
    long_path[0] = '/';
    long_path[sizeof(long_path) - 1] = '\0';
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_BAD_PATH, play_ok(long_path, 1000));

    char control[] = {'/', 'a', 0x01, '\0'};
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_BAD_PATH, play_ok(control, 1000));
}

TEST_CASE("stop works from playing, paused and error", "[player][state]")
{
    setup();
    play_ok("/a.wav", 1000);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_STOP));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CODEC_CLOSE) != 0);

    play_ok("/a.wav", 1000);
    simple(PLAYER_EVENT_PAUSE);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_STOP));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);

    play_fail("/a.wav", PLAYER_ERR_AUDIO_FAILED);
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_STOP));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);
}

TEST_CASE("end of data and failures change state as specified", "[player][state]")
{
    setup();
    play_ok("/a.wav", 1000);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_END));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_OFF) != 0);

    play_ok("/a.wav", 1000);
    player_event_t fail = {
        .type = PLAYER_EVENT_FAIL,
        .error = PLAYER_ERR_SD_UNAVAILABLE,
        .error_message = "SD card not available",
    };
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, player_state_apply(&s_state, &fail, &s_action));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_SD_UNAVAILABLE, s_state.error);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CODEC_CLOSE) != 0);

    play_ok("/a.wav", 1000);
    simple(PLAYER_EVENT_PAUSE);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, player_state_apply(&s_state, &fail, &s_action));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_ERROR, s_state.state);
}

TEST_CASE("pause and resume follow the transition table", "[player][state]")
{
    setup();
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_INVALID_STATE, simple(PLAYER_EVENT_PAUSE));
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_INVALID_STATE, simple(PLAYER_EVENT_RESUME));

    play_ok("/a.wav", 1000);
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_INVALID_STATE, simple(PLAYER_EVENT_RESUME));
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_PAUSE));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PAUSED, s_state.state);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_OFF) != 0);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/b.wav", 2000));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_EQUAL_STRING("/b.wav", s_state.file);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_OPEN_FILE) != 0);

    simple(PLAYER_EVENT_PAUSE);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_RESUME));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_PLAYING, s_state.state);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_PA_ON) != 0);
}

TEST_CASE("self-test stops playback and rejects commands except volume", "[player][state]")
{
    setup();
    play_ok("/a.wav", 1000);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_SELFTEST_START));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);
    TEST_ASSERT_TRUE(s_state.selftest);
    TEST_ASSERT_EQUAL_STRING("", s_state.file);
    TEST_ASSERT_TRUE((s_action.flags & PLAYER_ACTION_CODEC_CLOSE) != 0);

    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_SELFTEST_RUNNING, play_ok("/b.wav", 1000));
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_SELFTEST_RUNNING, simple(PLAYER_EVENT_PAUSE));
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_SELFTEST_RUNNING, simple(PLAYER_EVENT_RESUME));
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_SELFTEST_RUNNING, simple(PLAYER_EVENT_STOP));
    TEST_ASSERT_EQUAL_INT(PLAYER_STATE_STOPPED, s_state.state);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, set_volume(33));
    TEST_ASSERT_EQUAL_UINT8(33, s_state.volume);
    TEST_ASSERT_TRUE(s_state.selftest);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, simple(PLAYER_EVENT_SELFTEST_END));
    TEST_ASSERT_FALSE(s_state.selftest);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, play_ok("/b.wav", 1000));
}

TEST_CASE("volume defaults, range and lifetime follow the data model", "[player][state]")
{
    player_state_init(&s_state, 42);
    TEST_ASSERT_EQUAL_UINT8(42, s_state.volume);
    player_state_init(&s_state, 60);
    TEST_ASSERT_EQUAL_UINT8(60, s_state.volume);

    TEST_ASSERT_EQUAL_INT(PLAYER_OK, set_volume(0));
    TEST_ASSERT_EQUAL_UINT8(0, s_state.volume);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, set_volume(100));
    TEST_ASSERT_EQUAL_UINT8(100, s_state.volume);
    TEST_ASSERT_EQUAL_INT(PLAYER_ERR_BAD_REQUEST, set_volume(101));
    TEST_ASSERT_EQUAL_UINT8(100, s_state.volume);

    play_ok("/a.wav", 1000);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, set_volume(20));
    TEST_ASSERT_EQUAL_UINT8(20, s_state.volume);

    play_fail("/a.wav", PLAYER_ERR_NOT_FOUND);
    TEST_ASSERT_EQUAL_INT(PLAYER_OK, set_volume(21));
    TEST_ASSERT_EQUAL_UINT8(21, s_state.volume);
}
