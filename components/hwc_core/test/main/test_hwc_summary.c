/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdio.h>
#include <string.h>

#include "hwc.h"
#include "unity.h"

TEST_CASE("summary block follows the contract grammar", "[hwc][summary]")
{
    hwc_run_t run = {
        .run_id = 5,
        .trigger = HWC_TRIGGER_CONSOLE,
        .report_count = 3,
        .total_ms = 1234,
        .check_names = {"storage", "wifi", "audio"},
        .reports =
            {
                {.result = HWC_PASS, .reason = HWC_REASON_NONE, .duration_ms = 812},
                {.result = HWC_FAIL, .reason = HWC_REASON_NOT_PROVISIONED, .duration_ms = 2},
                {.result = HWC_SKIPPED, .reason = HWC_REASON_NONE, .duration_ms = 0},
            },
    };

    char block[1024];
    size_t len = hwc_format_summary(block, sizeof(block), &run);
    TEST_ASSERT_EQUAL_size_t(strlen(block), len);
    TEST_ASSERT_NOT_NULL(strstr(block, "HWC:SUMMARY:BEGIN run=5 trigger=console checks=3\n"));
    TEST_ASSERT_NOT_NULL(strstr(block, "HWC:SUMMARY check=storage result=PASS duration_ms=812 "
                                       "reason=none\n"));
    TEST_ASSERT_NOT_NULL(strstr(block, "HWC:SUMMARY check=wifi result=FAIL duration_ms=2 "
                                       "reason=not_provisioned\n"));
    TEST_ASSERT_NOT_NULL(strstr(block, "HWC:SUMMARY check=audio result=SKIPPED duration_ms=0 "
                                       "reason=none\n"));
    TEST_ASSERT_NOT_NULL(strstr(block, "HWC:SUMMARY:END run=5 total_ms=1234 pass=1 fail=1 played=0 "
                                       "skipped=1\n"));
    TEST_ASSERT_NULL(strstr(block, "HWC:SUMMARY:END run=5 total_ms=1234 pass=2"));
}

TEST_CASE("summary counts PLAYED separately", "[hwc][summary]")
{
    hwc_run_t run = {
        .run_id = 1,
        .trigger = HWC_TRIGGER_BOOT,
        .report_count = 1,
        .total_ms = 4400,
        .check_names = {"audio"},
        .reports = {{.result = HWC_PLAYED, .reason = HWC_REASON_NONE, .duration_ms = 4350}},
    };
    char block[1024];
    hwc_format_summary(block, sizeof(block), &run);
    TEST_ASSERT_NOT_NULL(strstr(block, "checks=1\n"));
    TEST_ASSERT_NOT_NULL(strstr(block, "pass=0 fail=0 played=1 skipped=0\n"));
}
