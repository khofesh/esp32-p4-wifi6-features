/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Public contract of the hardware-check framework: result/reason enums, the
 * report and run structures, result-line formatting, the runner and the
 * registry. See specs/001-sd-audio-wifi-test/contracts/result-lines.md.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HWC_DETAIL_MAX 160
#define HWC_MAX_CHECKS 3
#define HWC_LINE_MAX 256

/** Outcome of one check (data-model.md Check Result). */
typedef enum {
    HWC_PASS = 0,
    HWC_FAIL,
    HWC_PLAYED,  /* audio only */
    HWC_SKIPPED, /* produced only by the runner for a disabled check */
} hwc_result_t;

/** Stable reason tokens printed in result lines (data-model.md Reason codes). */
typedef enum {
    HWC_REASON_NONE = 0,
    /* storage */
    HWC_REASON_NO_CARD,
    HWC_REASON_MOUNT_FAILED,
    HWC_REASON_WRITE_FAILED,
    HWC_REASON_WRITE_PROTECTED,
    HWC_REASON_CARD_FULL,
    HWC_REASON_READ_FAILED,
    HWC_REASON_DATA_MISMATCH,
    HWC_REASON_IO_ERROR,
    /* wifi */
    HWC_REASON_NOT_PROVISIONED,
    HWC_REASON_SECURE_STORAGE_UNAVAILABLE,
    HWC_REASON_COPROCESSOR_UNAVAILABLE,
    HWC_REASON_AP_NOT_FOUND,
    HWC_REASON_AUTH_FAILED,
    HWC_REASON_NO_IP,
    HWC_REASON_SECURITY_UNSUPPORTED,
    /* audio */
    HWC_REASON_CODEC_NOT_DETECTED,
    HWC_REASON_AMP_INIT_FAILED,
    HWC_REASON_PLAYBACK_ERROR,
    /* any */
    HWC_REASON_TIMEOUT,
} hwc_reason_t;

/** What started a run. */
typedef enum {
    HWC_TRIGGER_BOOT = 0,
    HWC_TRIGGER_CONSOLE,
} hwc_trigger_t;

/** Result plus the metadata the runner and formatter need. */
typedef struct {
    hwc_result_t result;
    hwc_reason_t reason;
    uint32_t duration_ms;
    char detail[HWC_DETAIL_MAX];
} hwc_report_t;

/** A check implementation. `report` is owned by the caller. */
typedef hwc_result_t (*hwc_check_run_fn)(hwc_report_t *report);

/** A registered check. Strings must stay valid for the program lifetime. */
typedef struct {
    const char *name;
    bool enabled;
    uint32_t timeout_ms;
    hwc_check_run_fn run;
} hwc_check_t;

/** One run: boot or console, all checks or a single check. */
typedef struct {
    uint32_t run_id;
    hwc_trigger_t trigger;
    hwc_report_t reports[HWC_MAX_CHECKS];
    const char *check_names[HWC_MAX_CHECKS]; /* static strings owned by the registry */
    size_t report_count;
    uint32_t total_ms;
} hwc_run_t;

/** Token printed for a result, e.g. "PASS". */
const char *hwc_result_token(hwc_result_t result);

/** Token printed for a reason, e.g. "no_card". */
const char *hwc_reason_token(hwc_reason_t reason);

/**
 * @brief Format one result line (without the trailing newline).
 *
 * Escapes `"` and `\` in `detail`, truncates it so the whole line stays within
 * HWC_LINE_MAX - 1 bytes.
 *
 * @return Number of characters written (excluding the NUL terminator).
 */
size_t hwc_format_result_line(char *out, size_t out_len, uint32_t run_id, const char *check,
                              const hwc_report_t *report);

/** Print one result line with printf + fflush(stdout). */
void hwc_print_result_line(uint32_t run_id, const char *check, const hwc_report_t *report);

/**
 * @brief Format the summary block (BEGIN, one check line each, END).
 *
 * The human-readable table is not included; hwc_print_summary() adds it.
 * @return Number of characters written (excluding the NUL terminator).
 */
size_t hwc_format_summary(char *out, size_t out_len, const hwc_run_t *run);

/** Print the summary block followed by a human-readable table. */
void hwc_print_summary(const hwc_run_t *run);

/** Print one "HWC:INFO <formatted>" line with printf + fflush(stdout). */
void hwc_print_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/** Print the "HWC:READY" readiness marker. */
void hwc_print_ready(void);

/**
 * @brief Register (or replace) a check.
 *
 * Slots are fixed in registry order storage -> wifi -> audio; registration
 * order does not matter. A NULL check or an unknown name is ignored.
 */
void hwc_register(const hwc_check_t *check);

/**
 * @brief Run all registered checks in registry order.
 *
 * Disabled checks are reported SKIPPED without calling their run callback. A
 * failing check never stops the following checks. If another run is in
 * progress the function returns false and writes nothing.
 *
 * @param[in] trigger Boot or console.
 * @param[out] out Receives the run. May be NULL.
 * @return true when the run happened.
 */
bool hwc_run_all(hwc_trigger_t trigger, hwc_run_t *out);

/**
 * @brief Run one check by name.
 *
 * @param[in] name "storage", "wifi" or "audio".
 * @param[out] out Receives the single-check run. May be NULL.
 * @return false for an unknown name or when a run is already in progress.
 */
bool hwc_run_one(const char *name, hwc_run_t *out);

/** Last completed run, or NULL before the first run. */
const hwc_run_t *hwc_last_run(void);

/**
 * @brief Run hooks around the first check and the summary.
 *
 * `before` runs synchronously before the first check, `after` after the
 * summary; both fire for every run including a single-check run. Passing NULL
 * clears a hook.
 */
typedef void (*hwc_run_hook_fn)(hwc_trigger_t trigger, void *ctx);
void hwc_set_run_hooks(hwc_run_hook_fn before, hwc_run_hook_fn after, void *ctx);

/** Override the microsecond clock (host tests). Passing NULL restores default. */
void hwc_runner_set_clock(uint64_t (*clock_us)(void));

/** Default/injected monotonic clock in microseconds. */
uint64_t hwc_runner_now_us(void);

#ifdef __cplusplus
}
#endif
