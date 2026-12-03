/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <string.h>

#include "hwc_console.h"
#include "unity.h"

TEST_CASE("run argument parsing", "[console][args]")
{
    hwc_check_selection_t selection = HWC_SELECTION_ALL;
    char err[96] = {0};

    TEST_ASSERT_EQUAL_INT(0, hwc_console_parse_run(0, NULL, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_INT(HWC_SELECTION_ALL, selection);

    char *storage[] = {"storage"};
    TEST_ASSERT_EQUAL_INT(0, hwc_console_parse_run(1, storage, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_INT(HWC_SELECTION_STORAGE, selection);

    char *wifi[] = {"wifi"};
    TEST_ASSERT_EQUAL_INT(0, hwc_console_parse_run(1, wifi, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_INT(HWC_SELECTION_WIFI, selection);

    char *audio[] = {"audio"};
    TEST_ASSERT_EQUAL_INT(0, hwc_console_parse_run(1, audio, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_INT(HWC_SELECTION_AUDIO, selection);
}

TEST_CASE("unknown check name is rejected with the contract message", "[console][args]")
{
    hwc_check_selection_t selection = HWC_SELECTION_ALL;
    char err[96] = {0};
    char *foo[] = {"foo"};

    TEST_ASSERT_EQUAL_INT(1, hwc_console_parse_run(1, foo, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_STRING("error: unknown check 'foo'", err);

    char *two[] = {"storage", "wifi"};
    TEST_ASSERT_EQUAL_INT(1, hwc_console_parse_run(2, two, &selection, err, sizeof(err)));
    TEST_ASSERT_EQUAL_STRING("error: run takes at most one check name", err);
}

TEST_CASE("commands that take no arguments reject extras", "[console][args]")
{
    char err[96] = {0};
    char *extra[] = {"x"};

    TEST_ASSERT_EQUAL_INT(0, hwc_console_parse_no_args("wifi_set", 0, NULL, err, sizeof(err)));
    TEST_ASSERT_EQUAL_INT(1, hwc_console_parse_no_args("wifi_set", 1, extra, err, sizeof(err)));
    TEST_ASSERT_EQUAL_STRING("error: wifi_set takes no arguments", err);
}
