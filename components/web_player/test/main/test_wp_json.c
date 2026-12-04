/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdio.h>
#include <string.h>

#include "player_state.h"
#include "unity.h"
#include "wp_json.h"

TEST_CASE("JSON strings escape quotes, backslashes and control characters", "[web][json]")
{
    char buffer[128];
    wp_json_t json;
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_str(&json, "a\"b\\c\x01\x1f"));
    TEST_ASSERT_EQUAL_STRING("\"a\\\"b\\\\c\\u0001\\u001f\"", buffer);
    TEST_ASSERT_TRUE(wp_json_ok(&json));
}

TEST_CASE("JSON strings pass UTF-8 through", "[web][json]")
{
    char buffer[64];
    wp_json_t json;
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_str(&json, "h\xC3\xA9llo \xE2\x82\xAC"));
    TEST_ASSERT_EQUAL_STRING("\"h\xC3\xA9llo \xE2\x82\xAC\"", buffer);
}

TEST_CASE("card entries match the contract", "[web][json]")
{
    char buffer[256];
    wp_json_t json;

    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_entry(&json, "music", true, 0, false));
    TEST_ASSERT_EQUAL_STRING("{\"name\":\"music\",\"dir\":true}", buffer);

    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_entry(&json, "a.wav", false, 1048576, true));
    TEST_ASSERT_EQUAL_STRING(
        "{\"name\":\"a.wav\",\"dir\":false,\"size\":1048576,\"playable\":true}", buffer);
}

TEST_CASE("error objects match the contract", "[web][json]")
{
    char buffer[128];
    wp_json_t json;
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_error(&json, "bad_path", "Invalid path"));
    TEST_ASSERT_EQUAL_STRING("{\"error\":{\"code\":\"bad_path\",\"message\":\"Invalid path\"}}",
                             buffer);
}

TEST_CASE("writers report truncation instead of overflowing", "[web][json]")
{
    char buffer[24];
    memset(buffer, 0x7f, sizeof(buffer));
    wp_json_t json;
    wp_json_init(&json, buffer, 16);
    TEST_ASSERT_FALSE(wp_json_entry(&json, "a-very-long-name.wav", false, 1, true));
    TEST_ASSERT_FALSE(wp_json_ok(&json));
    for (size_t i = 16; i < sizeof(buffer); i++) {
        TEST_ASSERT_EQUAL_HEX8(0x7f, (unsigned char)buffer[i]);
    }

    wp_json_init(&json, buffer, 8);
    TEST_ASSERT_FALSE(wp_json_u64(&json, UINT64_MAX));
    TEST_ASSERT_FALSE(wp_json_ok(&json));
}

TEST_CASE("numbers and booleans serialize", "[web][json]")
{
    char buffer[64];
    wp_json_t json;
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_u64(&json, UINT64_MAX));
    TEST_ASSERT_TRUE(wp_json_raw(&json, " "));
    TEST_ASSERT_TRUE(wp_json_bool(&json, true));
    TEST_ASSERT_TRUE(wp_json_raw(&json, " "));
    TEST_ASSERT_TRUE(wp_json_bool(&json, false));
    TEST_ASSERT_EQUAL_STRING("18446744073709551615 true false", buffer);
}

TEST_CASE("state JSON matches stopped, playing and error shapes", "[web][json]")
{
    char buffer[1024];
    wp_json_t json;

    player_state_t state;
    player_state_init(&state, 60);

    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_state(&json, &state, true));
    TEST_ASSERT_EQUAL_STRING(
        "{\"state\":\"stopped\",\"file\":\"\",\"position_ms\":0,\"duration_ms\":0,"
        "\"volume\":60,\"selftest\":false,\"card\":true,\"error\":null}",
        buffer);

    state.state = PLAYER_STATE_PLAYING;
    snprintf(state.file, sizeof(state.file), "/a.wav");
    state.position_ms = 1200;
    state.duration_ms = 60000;
    state.volume = 33;
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_state(&json, &state, true));
    TEST_ASSERT_EQUAL_STRING("{\"state\":\"playing\",\"file\":\"/a.wav\",\"position_ms\":1200,"
                             "\"duration_ms\":60000,\"volume\":33,\"selftest\":false,\"card\":true,"
                             "\"error\":null}",
                             buffer);

    state.state = PLAYER_STATE_ERROR;
    state.error = PLAYER_ERR_NOT_FOUND;
    snprintf(state.error_message, sizeof(state.error_message), "File not found");
    wp_json_init(&json, buffer, sizeof(buffer));
    TEST_ASSERT_TRUE(wp_json_state(&json, &state, false));
    TEST_ASSERT_EQUAL_STRING(
        "{\"state\":\"error\",\"file\":\"/a.wav\",\"position_ms\":1200,"
        "\"duration_ms\":60000,\"volume\":33,\"selftest\":false,\"card\":false,"
        "\"error\":{\"code\":\"not_found\",\"message\":\"File not found\"}}",
        buffer);
}
