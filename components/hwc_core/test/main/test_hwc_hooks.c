/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdio.h>
#include <string.h>

#include "hwc.h"
#include "unity.h"

static char s_order[32];
static hwc_trigger_t s_before_trigger;
static hwc_trigger_t s_after_trigger;
static int s_before_count;
static int s_after_count;
static int s_context;

static void append_order(char c)
{
    size_t len = strlen(s_order);
    if (len + 1 < sizeof(s_order)) {
        s_order[len] = c;
        s_order[len + 1] = '\0';
    }
}

static void before_hook(hwc_trigger_t trigger, void *ctx)
{
    TEST_ASSERT_EQUAL_PTR(&s_context, ctx);
    s_before_trigger = trigger;
    s_before_count++;
    append_order('B');
}

static void after_hook(hwc_trigger_t trigger, void *ctx)
{
    TEST_ASSERT_EQUAL_PTR(&s_context, ctx);
    s_after_trigger = trigger;
    s_after_count++;
    append_order('A');
}

static hwc_result_t check_pass(hwc_report_t *report)
{
    append_order('p');
    report->result = HWC_PASS;
    return HWC_PASS;
}

static hwc_result_t check_fail(hwc_report_t *report)
{
    append_order('f');
    report->result = HWC_FAIL;
    report->reason = HWC_REASON_IO_ERROR;
    return HWC_FAIL;
}

static void register_checks(void)
{
    hwc_check_t storage = {"storage", true, 10000, check_pass};
    hwc_check_t wifi = {"wifi", true, 30000, check_fail};
    hwc_check_t audio = {"audio", true, 15000, check_pass};
    hwc_register(&storage);
    hwc_register(&wifi);
    hwc_register(&audio);
}

static void reset_counts(void)
{
    s_order[0] = '\0';
    s_before_count = 0;
    s_after_count = 0;
    s_before_trigger = (hwc_trigger_t)-1;
    s_after_trigger = (hwc_trigger_t)-1;
}

TEST_CASE("run hooks fire once around all checks", "[hwc][hooks]")
{
    register_checks();
    reset_counts();
    hwc_set_run_hooks(before_hook, after_hook, &s_context);

    hwc_run_t run;
    TEST_ASSERT_TRUE(hwc_run_all(HWC_TRIGGER_BOOT, &run));

    TEST_ASSERT_EQUAL_INT(1, s_before_count);
    TEST_ASSERT_EQUAL_INT(1, s_after_count);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_BOOT, s_before_trigger);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_BOOT, s_after_trigger);
    TEST_ASSERT_EQUAL_STRING("BpfpA", s_order);
}

TEST_CASE("run hooks fire around a single-check run", "[hwc][hooks]")
{
    register_checks();
    reset_counts();
    hwc_set_run_hooks(before_hook, after_hook, &s_context);

    hwc_run_t run;
    TEST_ASSERT_TRUE(hwc_run_one("wifi", &run));

    TEST_ASSERT_EQUAL_INT(1, s_before_count);
    TEST_ASSERT_EQUAL_INT(1, s_after_count);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_CONSOLE, s_before_trigger);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_CONSOLE, s_after_trigger);
    TEST_ASSERT_EQUAL_STRING("BfA", s_order);
    TEST_ASSERT_EQUAL_INT(HWC_FAIL, run.reports[0].result);
}

TEST_CASE("after hook fires even when a check fails", "[hwc][hooks]")
{
    register_checks();
    reset_counts();
    hwc_set_run_hooks(NULL, after_hook, &s_context);

    TEST_ASSERT_TRUE(hwc_run_all(HWC_TRIGGER_CONSOLE, NULL));
    TEST_ASSERT_EQUAL_INT(0, s_before_count);
    TEST_ASSERT_EQUAL_INT(1, s_after_count);
    TEST_ASSERT_EQUAL_INT(HWC_TRIGGER_CONSOLE, s_after_trigger);
}

TEST_CASE("registering NULL clears the hooks", "[hwc][hooks]")
{
    register_checks();
    reset_counts();
    hwc_set_run_hooks(before_hook, after_hook, &s_context);
    hwc_set_run_hooks(NULL, NULL, NULL);

    TEST_ASSERT_TRUE(hwc_run_all(HWC_TRIGGER_BOOT, NULL));
    TEST_ASSERT_EQUAL_INT(0, s_before_count);
    TEST_ASSERT_EQUAL_INT(0, s_after_count);
    TEST_ASSERT_EQUAL_STRING("pfp", s_order);
}
