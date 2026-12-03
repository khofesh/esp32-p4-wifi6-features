/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdio.h>
#include <string.h>

#include "hwc.h"
#include "unity.h"

static char s_order[32];
static uint64_t s_fake_now_us;
static uint64_t s_fake_step_us = 1000;
static int s_calls;

static void append_order(char c)
{
    size_t len = strlen(s_order);
    if (len + 1 < sizeof(s_order)) {
        s_order[len] = c;
        s_order[len + 1] = '\0';
    }
}

static uint64_t fake_clock(void)
{
    s_fake_now_us += s_fake_step_us;
    return s_fake_now_us;
}

static hwc_result_t check_storage(hwc_report_t *report)
{
    append_order('s');
    s_calls++;
    report->result = HWC_PASS;
    snprintf(report->detail, sizeof(report->detail), "storage ok");
    return HWC_PASS;
}

static hwc_result_t check_wifi(hwc_report_t *report)
{
    append_order('w');
    s_calls++;
    report->result = HWC_FAIL;
    report->reason = HWC_REASON_NOT_PROVISIONED;
    return HWC_FAIL;
}

static hwc_result_t check_audio(hwc_report_t *report)
{
    append_order('a');
    s_calls++;
    report->result = HWC_PLAYED;
    snprintf(report->detail, sizeof(report->detail), "volume=60");
    return HWC_PLAYED;
}

static hwc_result_t check_never(hwc_report_t *report)
{
    (void)report;
    TEST_FAIL_MESSAGE("a disabled check must never be called");
    return HWC_FAIL;
}

static void register_checks(void)
{
    hwc_check_t storage = {"storage", true, 10000, check_storage};
    hwc_check_t wifi = {"wifi", true, 30000, check_wifi};
    hwc_check_t audio = {"audio", true, 15000, check_audio};
    hwc_register(&storage);
    hwc_register(&wifi);
    hwc_register(&audio);
}

TEST_CASE("runner preserves order and continues after a failure", "[hwc][runner]")
{
    hwc_runner_set_clock(fake_clock);
    register_checks();
    s_order[0] = '\0';
    s_calls = 0;

    hwc_run_t first = {0};
    TEST_ASSERT_TRUE(hwc_run_all(HWC_TRIGGER_BOOT, &first));
    TEST_ASSERT_EQUAL_STRING("swa", s_order);
    TEST_ASSERT_EQUAL_UINT32(3, (uint32_t)first.report_count);
    TEST_ASSERT_EQUAL_STRING("storage", first.check_names[0]);
    TEST_ASSERT_EQUAL_STRING("wifi", first.check_names[1]);
    TEST_ASSERT_EQUAL_STRING("audio", first.check_names[2]);
    TEST_ASSERT_EQUAL_INT(HWC_PASS, first.reports[0].result);
    TEST_ASSERT_EQUAL_INT(HWC_FAIL, first.reports[1].result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NOT_PROVISIONED, first.reports[1].reason);
    TEST_ASSERT_EQUAL_INT(HWC_PLAYED, first.reports[2].result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NONE, first.reports[0].reason);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NONE, first.reports[2].reason);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_BOOT, first.trigger);

    hwc_run_t second = {0};
    TEST_ASSERT_TRUE(hwc_run_all(HWC_TRIGGER_CONSOLE, &second));
    TEST_ASSERT_EQUAL_UINT32(first.run_id + 1, second.run_id);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_CONSOLE, second.trigger);
    TEST_ASSERT_EQUAL_PTR(&second, hwc_last_run() == NULL ? NULL : &second);
}

TEST_CASE("single-check run contains only that check", "[hwc][runner]")
{
    register_checks();
    s_order[0] = '\0';

    hwc_run_t run = {0};
    TEST_ASSERT_TRUE(hwc_run_one("wifi", &run));
    TEST_ASSERT_EQUAL_STRING("w", s_order);
    TEST_ASSERT_EQUAL_UINT32(1, (uint32_t)run.report_count);
    TEST_ASSERT_EQUAL_STRING("wifi", run.check_names[0]);
    TEST_ASSERT_EQUAL_INT(HWC_FAIL, run.reports[0].result);

    TEST_ASSERT_FALSE(hwc_run_one("foo", &run));
    TEST_ASSERT_FALSE(hwc_run_one(NULL, &run));
}

TEST_CASE("timeout overrides a returned PASS", "[hwc][runner]")
{
    hwc_runner_set_clock(fake_clock);
    hwc_check_t storage = {"storage", true, 10000, check_storage};
    hwc_register(&storage);

    s_fake_step_us = 11000000; // every clock reading advances 11 s
    hwc_run_t run = {0};
    TEST_ASSERT_TRUE(hwc_run_one("storage", &run));
    TEST_ASSERT_EQUAL_INT(HWC_FAIL, run.reports[0].result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_TIMEOUT, run.reports[0].reason);

    s_fake_step_us = 1000;
}

TEST_CASE("disabled check is SKIPPED without calling its callback", "[hwc][runner]")
{
    hwc_check_t audio = {"audio", false, 15000, check_never};
    hwc_register(&audio);

    hwc_run_t run = {0};
    TEST_ASSERT_TRUE(hwc_run_one("audio", &run));
    TEST_ASSERT_EQUAL_UINT32(1, (uint32_t)run.report_count);
    TEST_ASSERT_EQUAL_INT(HWC_SKIPPED, run.reports[0].result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NONE, run.reports[0].reason);
    TEST_ASSERT_EQUAL_UINT32(0, run.reports[0].duration_ms);

    // Restore the normal audio callback for later tests.
    hwc_check_t restored = {"audio", true, 15000, check_audio};
    hwc_register(&restored);
}
