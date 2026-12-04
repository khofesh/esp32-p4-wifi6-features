/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "unity.h"
#include "wp_path.h"

TEST_CASE("card entry filters match the data model", "[web][filter]")
{
    TEST_ASSERT_TRUE(wp_is_hidden(".hidden.wav", 0));
    TEST_ASSERT_TRUE(wp_is_hidden("secret.wav", WP_FAT_ATTRIB_HIDDEN));
    TEST_ASSERT_TRUE(wp_is_hidden("system.wav", WP_FAT_ATTRIB_SYSTEM));
    TEST_ASSERT_FALSE(wp_is_hidden("music", 0));
    TEST_ASSERT_TRUE(wp_is_hidden("", 0));
}

TEST_CASE("only .wav files are playable", "[web][filter]")
{
    TEST_ASSERT_TRUE(wp_is_playable("a.wav", false));
    TEST_ASSERT_TRUE(wp_is_playable("A.WAV", false));
    TEST_ASSERT_TRUE(wp_is_playable("Mix.WaV", false));
    TEST_ASSERT_FALSE(wp_is_playable("a.mp3", false));
    TEST_ASSERT_FALSE(wp_is_playable("a.wav.txt", false));
    TEST_ASSERT_FALSE(wp_is_playable("wav", false));
    TEST_ASSERT_FALSE(wp_is_playable("folder.wav", true));
    TEST_ASSERT_FALSE(wp_is_playable("a.b/song", false));
    TEST_ASSERT_FALSE(wp_is_playable(NULL, false));
}
