/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Check registry and runner. Pure logic plus a tiny platform lock/clock
 * abstraction so the same code runs on the ESP32-P4 and on the Linux host.
 */
#include "hwc.h"

#include <stdio.h>
#include <string.h>

#include "sdkconfig.h"

#ifdef CONFIG_HWC_CHECK_STORAGE
#define HWC_STORAGE_ENABLED true
#else
#define HWC_STORAGE_ENABLED false
#endif
#ifdef CONFIG_HWC_CHECK_WIFI
#define HWC_WIFI_ENABLED true
#else
#define HWC_WIFI_ENABLED false
#endif
#ifdef CONFIG_HWC_CHECK_AUDIO
#define HWC_AUDIO_ENABLED true
#else
#define HWC_AUDIO_ENABLED false
#endif

#ifdef CONFIG_IDF_TARGET_LINUX
#include <stdbool.h>
static bool s_run_in_progress;
static bool runner_lock(void)
{
    if (s_run_in_progress) {
        return false;
    }
    s_run_in_progress = true;
    return true;
}
static void runner_unlock(void)
{
    s_run_in_progress = false;
}
#else
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
static SemaphoreHandle_t s_run_mutex;
static bool runner_lock(void)
{
    if (s_run_mutex == NULL) {
        s_run_mutex = xSemaphoreCreateMutex();
        if (s_run_mutex == NULL) {
            return false;
        }
    }
    return xSemaphoreTake(s_run_mutex, 0) == pdTRUE;
}
static void runner_unlock(void)
{
    xSemaphoreGive(s_run_mutex);
}
#endif

typedef struct {
    const char *name;
    bool enabled;
    uint32_t timeout_ms;
    hwc_check_run_fn run;
} registry_entry_t;

static registry_entry_t s_registry[HWC_MAX_CHECKS] = {
    {"storage", HWC_STORAGE_ENABLED, 10000, NULL},
    {"wifi", HWC_WIFI_ENABLED, 30000, NULL},
    {"audio", HWC_AUDIO_ENABLED, 15000, NULL},
};

static hwc_run_t s_last_run;
static bool s_have_last_run;
static uint32_t s_run_id;
static hwc_run_hook_fn s_before_hook;
static hwc_run_hook_fn s_after_hook;
static void *s_hook_ctx;

void hwc_set_run_hooks(hwc_run_hook_fn before, hwc_run_hook_fn after, void *ctx)
{
    s_before_hook = before;
    s_after_hook = after;
    s_hook_ctx = ctx;
}

static uint64_t default_clock_us(void)
{
    extern uint64_t hwc_platform_now_us(void);
    return hwc_platform_now_us();
}

static uint64_t (*s_clock_us)(void) = default_clock_us;

void hwc_runner_set_clock(uint64_t (*clock_us)(void))
{
    s_clock_us = clock_us != NULL ? clock_us : default_clock_us;
}

uint64_t hwc_runner_now_us(void)
{
    return s_clock_us();
}

static int registry_index(const char *name)
{
    for (size_t i = 0; i < HWC_MAX_CHECKS; i++) {
        if (strcmp(s_registry[i].name, name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

void hwc_register(const hwc_check_t *check)
{
    if (check == NULL || check->name == NULL || check->run == NULL) {
        return;
    }
    int index = registry_index(check->name);
    if (index < 0) {
        return;
    }
    s_registry[index].enabled = check->enabled;
    s_registry[index].timeout_ms = check->timeout_ms;
    s_registry[index].run = check->run;
}

static void execute_check(const registry_entry_t *entry, hwc_report_t *report)
{
    memset(report, 0, sizeof(*report));
    report->reason = HWC_REASON_NONE;

    if (!entry->enabled) {
        report->result = HWC_SKIPPED;
        report->duration_ms = 0;
        return;
    }
    if (entry->run == NULL) {
        // No component registered this check (e.g. a partially built image).
        report->result = HWC_SKIPPED;
        report->duration_ms = 0;
        return;
    }

    uint64_t start = s_clock_us();
    hwc_result_t result = entry->run(report);
    uint64_t elapsed_us = s_clock_us() - start;
    uint32_t elapsed_ms = (uint32_t)((elapsed_us + 999) / 1000);

    report->result = result;
    report->duration_ms = elapsed_ms;
    if (report->result == HWC_FAIL) {
        if (report->reason == HWC_REASON_NONE) {
            report->reason = HWC_REASON_IO_ERROR;
        }
    } else {
        report->reason = HWC_REASON_NONE;
    }

    if (elapsed_ms > entry->timeout_ms) {
        report->result = HWC_FAIL;
        report->reason = HWC_REASON_TIMEOUT;
    }
}

static void run_selector(const int *indices, size_t count, hwc_trigger_t trigger, hwc_run_t *out)
{
    hwc_run_t run;
    memset(&run, 0, sizeof(run));
    run.run_id = ++s_run_id;
    run.trigger = trigger;

    uint64_t start = s_clock_us();
    if (s_before_hook != NULL) {
        s_before_hook(trigger, s_hook_ctx);
    }
    for (size_t i = 0; i < count; i++) {
        const registry_entry_t *entry = &s_registry[indices[i]];
        run.check_names[i] = entry->name;
        execute_check(entry, &run.reports[i]);
        hwc_print_result_line(run.run_id, entry->name, &run.reports[i]);
    }
    uint64_t total_us = s_clock_us() - start;
    run.report_count = count;
    run.total_ms = (uint32_t)((total_us + 999) / 1000);

    hwc_print_summary(&run);
    if (s_after_hook != NULL) {
        s_after_hook(trigger, s_hook_ctx);
    }

    s_last_run = run;
    s_have_last_run = true;
    if (out != NULL) {
        *out = run;
    }
}

bool hwc_run_all(hwc_trigger_t trigger, hwc_run_t *out)
{
    if (!runner_lock()) {
        return false;
    }
    int indices[HWC_MAX_CHECKS] = {0, 1, 2};
    run_selector(indices, HWC_MAX_CHECKS, trigger, out);
    runner_unlock();
    return true;
}

bool hwc_run_one(const char *name, hwc_run_t *out)
{
    int index = name != NULL ? registry_index(name) : -1;
    if (index < 0) {
        return false;
    }
    if (!runner_lock()) {
        return false;
    }
    int indices[1] = {index};
    run_selector(indices, 1, HWC_TRIGGER_CONSOLE, out);
    runner_unlock();
    return true;
}

const hwc_run_t *hwc_last_run(void)
{
    return s_have_last_run ? &s_last_run : NULL;
}
