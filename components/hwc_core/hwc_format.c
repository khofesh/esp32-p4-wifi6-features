/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure formatting of the machine-readable result and summary lines. No IDF
 * dependencies, so this file also builds for the Linux host test target.
 */
#include "hwc.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *const s_result_tokens[] = {
    [HWC_PASS] = "PASS",
    [HWC_FAIL] = "FAIL",
    [HWC_PLAYED] = "PLAYED",
    [HWC_SKIPPED] = "SKIPPED",
};

static const char *const s_reason_tokens[] = {
    [HWC_REASON_NONE] = "none",
    [HWC_REASON_NO_CARD] = "no_card",
    [HWC_REASON_MOUNT_FAILED] = "mount_failed",
    [HWC_REASON_WRITE_FAILED] = "write_failed",
    [HWC_REASON_WRITE_PROTECTED] = "write_protected",
    [HWC_REASON_CARD_FULL] = "card_full",
    [HWC_REASON_READ_FAILED] = "read_failed",
    [HWC_REASON_DATA_MISMATCH] = "data_mismatch",
    [HWC_REASON_IO_ERROR] = "io_error",
    [HWC_REASON_NOT_PROVISIONED] = "not_provisioned",
    [HWC_REASON_SECURE_STORAGE_UNAVAILABLE] = "secure_storage_unavailable",
    [HWC_REASON_COPROCESSOR_UNAVAILABLE] = "coprocessor_unavailable",
    [HWC_REASON_AP_NOT_FOUND] = "ap_not_found",
    [HWC_REASON_AUTH_FAILED] = "auth_failed",
    [HWC_REASON_NO_IP] = "no_ip",
    [HWC_REASON_SECURITY_UNSUPPORTED] = "security_unsupported",
    [HWC_REASON_CODEC_NOT_DETECTED] = "codec_not_detected",
    [HWC_REASON_AMP_INIT_FAILED] = "amp_init_failed",
    [HWC_REASON_PLAYBACK_ERROR] = "playback_error",
    [HWC_REASON_TIMEOUT] = "timeout",
};

const char *hwc_result_token(hwc_result_t result)
{
    if (result < HWC_PASS || result > HWC_SKIPPED) {
        return "FAIL";
    }
    return s_result_tokens[result];
}

const char *hwc_reason_token(hwc_reason_t reason)
{
    if (reason < HWC_REASON_NONE || reason > HWC_REASON_TIMEOUT) {
        return "none";
    }
    return s_reason_tokens[reason];
}

static const char *trigger_token(hwc_trigger_t trigger)
{
    return trigger == HWC_TRIGGER_BOOT ? "boot" : "console";
}

size_t hwc_format_result_line(char *out, size_t out_len, uint32_t run_id, const char *check,
                              const hwc_report_t *report)
{
    if (out == NULL || out_len == 0 || check == NULL || report == NULL) {
        return 0;
    }

    int n =
        snprintf(out, out_len,
                 "HWC:RESULT run=%" PRIu32 " check=%s result=%s duration_ms=%" PRIu32 " reason=%s",
                 run_id, check, hwc_result_token(report->result), report->duration_ms,
                 hwc_reason_token(report->reason));
    if (n < 0) {
        out[0] = '\0';
        return 0;
    }
    if ((size_t)n >= out_len) {
        return out_len - 1;
    }

    if (report->detail[0] == '\0') {
        return (size_t)n;
    }

    // Reserve room for the closing quote and NUL. Keep the whole line under
    // HWC_LINE_MAX bytes, including the newline the caller adds.
    size_t pos = (size_t)n;
    size_t limit = out_len - 1; // leave room for NUL
    if (limit > HWC_LINE_MAX - 1) {
        limit = HWC_LINE_MAX - 1;
    }
    if (pos + 10 >= limit) {
        return pos;
    }

    out[pos++] = ' ';
    out[pos++] = 'd';
    out[pos++] = 'e';
    out[pos++] = 't';
    out[pos++] = 'a';
    out[pos++] = 'i';
    out[pos++] = 'l';
    out[pos++] = '=';
    out[pos++] = '"';

    for (const char *p = report->detail; *p != '\0'; p++) {
        char c = *p;
        size_t needed = (c == '"' || c == '\\') ? 2 : 1;
        // Keep room for the closing quote and the NUL terminator.
        if (pos + needed + 2 > limit) {
            break;
        }
        if (needed == 2) {
            out[pos++] = '\\';
        }
        out[pos++] = c;
    }

    out[pos++] = '"';
    out[pos] = '\0';
    return pos;
}

void hwc_print_result_line(uint32_t run_id, const char *check, const hwc_report_t *report)
{
    char line[HWC_LINE_MAX];
    hwc_format_result_line(line, sizeof(line), run_id, check, report);
    printf("%s\n", line);
    fflush(stdout);
}

size_t hwc_format_summary(char *out, size_t out_len, const hwc_run_t *run)
{
    if (out == NULL || out_len == 0 || run == NULL) {
        return 0;
    }

    uint32_t pass = 0;
    uint32_t fail = 0;
    uint32_t played = 0;
    uint32_t skipped = 0;

    for (size_t i = 0; i < run->report_count; i++) {
        switch (run->reports[i].result) {
        case HWC_PASS:
            pass++;
            break;
        case HWC_FAIL:
            fail++;
            break;
        case HWC_PLAYED:
            played++;
            break;
        case HWC_SKIPPED:
            skipped++;
            break;
        default:
            fail++;
            break;
        }
    }

    int n = snprintf(out, out_len, "HWC:SUMMARY:BEGIN run=%" PRIu32 " trigger=%s checks=%u\n",
                     run->run_id, trigger_token(run->trigger), (unsigned)run->report_count);
    if (n < 0 || (size_t)n >= out_len) {
        out[0] = '\0';
        return 0;
    }
    size_t pos = (size_t)n;

    for (size_t i = 0; i < run->report_count; i++) {
        const char *name = run->check_names[i] != NULL ? run->check_names[i] : "unknown";
        n = snprintf(out + pos, out_len - pos,
                     "HWC:SUMMARY check=%s result=%s duration_ms=%" PRIu32 " reason=%s\n", name,
                     hwc_result_token(run->reports[i].result), run->reports[i].duration_ms,
                     hwc_reason_token(run->reports[i].reason));
        if (n < 0 || (size_t)n >= out_len - pos) {
            out[out_len - 1] = '\0';
            return out_len - 1;
        }
        pos += (size_t)n;
    }

    n = snprintf(out + pos, out_len - pos,
                 "HWC:SUMMARY:END run=%" PRIu32 " total_ms=%" PRIu32 " pass=%" PRIu32
                 " fail=%" PRIu32 " played=%" PRIu32 " skipped=%" PRIu32 "\n",
                 run->run_id, run->total_ms, pass, fail, played, skipped);
    if (n < 0 || (size_t)n >= out_len - pos) {
        out[out_len - 1] = '\0';
        return out_len - 1;
    }
    return pos + (size_t)n;
}

void hwc_print_summary(const hwc_run_t *run)
{
    if (run == NULL) {
        return;
    }

    char block[1024];
    hwc_format_summary(block, sizeof(block), run);
    printf("%s", block);

    printf("check    result   duration_ms reason\n");
    for (size_t i = 0; i < run->report_count; i++) {
        const char *name = run->check_names[i] != NULL ? run->check_names[i] : "unknown";
        printf("%-8s %-8s %-11" PRIu32 " %s\n", name, hwc_result_token(run->reports[i].result),
               run->reports[i].duration_ms, hwc_reason_token(run->reports[i].reason));
    }
    fflush(stdout);
}

void hwc_print_info(const char *fmt, ...)
{
    va_list args;
    char line[HWC_LINE_MAX];

    int n = snprintf(line, sizeof(line), "HWC:INFO ");
    if (n < 0 || (size_t)n >= sizeof(line)) {
        return;
    }
    va_start(args, fmt);
    vsnprintf(line + n, sizeof(line) - (size_t)n, fmt, args);
    va_end(args);
    printf("%s\n", line);
    fflush(stdout);
}

void hwc_print_ready(void)
{
    printf("HWC:READY\n");
    fflush(stdout);
}
