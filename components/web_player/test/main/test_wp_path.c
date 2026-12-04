/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <string.h>

#include "unity.h"
#include "wp_path.h"

TEST_CASE("percent decoding accepts UTF-8 and encoded slashes", "[web][path]")
{
    char out[WP_PATH_MAX];
    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_decode("/music/a.wav", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/music/a.wav", out);

    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_decode("/a%20b.wav", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/a b.wav", out);

    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_decode("/a%2Fb.wav", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/a/b.wav", out);

    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_decode("/%E2%82%AC.wav", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/\xE2\x82\xAC.wav", out);
}

TEST_CASE("percent decoding rejects malformed input", "[web][path]")
{
    char out[WP_PATH_MAX];
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, wp_path_decode("/a%zz", out, sizeof(out)));
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, wp_path_decode("/a%", out, sizeof(out)));
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, wp_path_decode("/a%0", out, sizeof(out)));
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, wp_path_decode("/a%00b", out, sizeof(out)));
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_SIZE, wp_path_decode("/abcdef", out, 5));
}

TEST_CASE("path rules accept card paths", "[web][path]")
{
    TEST_ASSERT_TRUE(wp_path_valid("/"));
    TEST_ASSERT_TRUE(wp_path_valid("/music/a.wav"));
    TEST_ASSERT_TRUE(wp_path_valid("/music with spaces/\xE2\x82\xAC.wav"));
    TEST_ASSERT_TRUE(wp_path_valid("/a/b/c/d"));
}

TEST_CASE("path rules reject traversal and forbidden characters", "[web][path]")
{
    TEST_ASSERT_FALSE(wp_path_valid(NULL));
    TEST_ASSERT_FALSE(wp_path_valid(""));
    TEST_ASSERT_FALSE(wp_path_valid("music/a.wav"));
    TEST_ASSERT_FALSE(wp_path_valid("/."));
    TEST_ASSERT_FALSE(wp_path_valid("/.."));
    TEST_ASSERT_FALSE(wp_path_valid("/a/../b"));
    TEST_ASSERT_FALSE(wp_path_valid("/a//b"));
    TEST_ASSERT_FALSE(wp_path_valid("/a/"));
    TEST_ASSERT_FALSE(wp_path_valid("/a\\b"));
    TEST_ASSERT_FALSE(wp_path_valid("/a:b"));
    TEST_ASSERT_FALSE(wp_path_valid("/a\x01"
                                    "b"));
    TEST_ASSERT_FALSE(wp_path_valid("/a\x7f"
                                    "b"));

    char long_path[WP_PATH_MAX + 1];
    memset(long_path, 'a', sizeof(long_path));
    long_path[0] = '/';
    long_path[WP_PATH_MAX] = '\0';
    TEST_ASSERT_FALSE(wp_path_valid(long_path));
}

TEST_CASE("paths join with the mount point", "[web][path]")
{
    char out[WP_PATH_MAX + 16];
    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_to_fs("/", "/sdcard", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/sdcard/", out);
    TEST_ASSERT_EQUAL_INT(ESP_OK, wp_path_to_fs("/music/a.wav", "/sdcard", out, sizeof(out)));
    TEST_ASSERT_EQUAL_STRING("/sdcard/music/a.wav", out);
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, wp_path_to_fs("/../x", "/sdcard", out, sizeof(out)));
    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_SIZE, wp_path_to_fs("/music/a.wav", "/sdcard", out, 8));
}
