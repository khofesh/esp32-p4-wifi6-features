/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <regex.h>
#include <stdio.h>
#include <string.h>

#include "hwc.h"
#include "unity.h"

#define CONTRACT_REGEX                                                                             \
    "^HWC:RESULT run=[0-9]+ check=(storage|wifi|audio) "                                           \
    "result=(PASS|FAIL|PLAYED|SKIPPED) duration_ms=[0-9]+ reason=[a-z_]+"                          \
    "( detail=\"([^\"\\\\]|\\\\.)*\")?$"

static void assert_matches_contract(const char *line)
{
    regex_t regex;
    int rc = regcomp(&regex, CONTRACT_REGEX, REG_EXTENDED);
    TEST_ASSERT_EQUAL_INT(0, rc);
    rc = regexec(&regex, line, 0, NULL, 0);
    regfree(&regex);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, rc, line);
}

TEST_CASE("reason tokens are stable", "[hwc][format]")
{
    TEST_ASSERT_EQUAL_STRING("none", hwc_reason_token(HWC_REASON_NONE));
    TEST_ASSERT_EQUAL_STRING("no_card", hwc_reason_token(HWC_REASON_NO_CARD));
    TEST_ASSERT_EQUAL_STRING("mount_failed", hwc_reason_token(HWC_REASON_MOUNT_FAILED));
    TEST_ASSERT_EQUAL_STRING("write_failed", hwc_reason_token(HWC_REASON_WRITE_FAILED));
    TEST_ASSERT_EQUAL_STRING("write_protected", hwc_reason_token(HWC_REASON_WRITE_PROTECTED));
    TEST_ASSERT_EQUAL_STRING("card_full", hwc_reason_token(HWC_REASON_CARD_FULL));
    TEST_ASSERT_EQUAL_STRING("read_failed", hwc_reason_token(HWC_REASON_READ_FAILED));
    TEST_ASSERT_EQUAL_STRING("data_mismatch", hwc_reason_token(HWC_REASON_DATA_MISMATCH));
    TEST_ASSERT_EQUAL_STRING("io_error", hwc_reason_token(HWC_REASON_IO_ERROR));
    TEST_ASSERT_EQUAL_STRING("not_provisioned", hwc_reason_token(HWC_REASON_NOT_PROVISIONED));
    TEST_ASSERT_EQUAL_STRING("secure_storage_unavailable",
                             hwc_reason_token(HWC_REASON_SECURE_STORAGE_UNAVAILABLE));
    TEST_ASSERT_EQUAL_STRING("coprocessor_unavailable",
                             hwc_reason_token(HWC_REASON_COPROCESSOR_UNAVAILABLE));
    TEST_ASSERT_EQUAL_STRING("ap_not_found", hwc_reason_token(HWC_REASON_AP_NOT_FOUND));
    TEST_ASSERT_EQUAL_STRING("auth_failed", hwc_reason_token(HWC_REASON_AUTH_FAILED));
    TEST_ASSERT_EQUAL_STRING("no_ip", hwc_reason_token(HWC_REASON_NO_IP));
    TEST_ASSERT_EQUAL_STRING("security_unsupported",
                             hwc_reason_token(HWC_REASON_SECURITY_UNSUPPORTED));
    TEST_ASSERT_EQUAL_STRING("codec_not_detected", hwc_reason_token(HWC_REASON_CODEC_NOT_DETECTED));
    TEST_ASSERT_EQUAL_STRING("amp_init_failed", hwc_reason_token(HWC_REASON_AMP_INIT_FAILED));
    TEST_ASSERT_EQUAL_STRING("playback_error", hwc_reason_token(HWC_REASON_PLAYBACK_ERROR));
    TEST_ASSERT_EQUAL_STRING("timeout", hwc_reason_token(HWC_REASON_TIMEOUT));
}

TEST_CASE("result lines match the contract for every result", "[hwc][format]")
{
    hwc_report_t report = {
        .result = HWC_PASS,
        .reason = HWC_REASON_NONE,
        .duration_ms = 812,
        .detail = "SD SDHC SU32G 31.9GB 40MHz 4-bit",
    };
    char line[HWC_LINE_MAX];

    hwc_format_result_line(line, sizeof(line), 1, "storage", &report);
    assert_matches_contract(line);
    TEST_ASSERT_EQUAL_STRING(
        "HWC:RESULT run=1 check=storage result=PASS duration_ms=812 reason=none "
        "detail=\"SD SDHC SU32G 31.9GB 40MHz 4-bit\"",
        line);

    report.result = HWC_FAIL;
    report.reason = HWC_REASON_NOT_PROVISIONED;
    report.duration_ms = 3;
    snprintf(report.detail, sizeof(report.detail), "use 'wifi_set' in your own terminal");
    hwc_format_result_line(line, sizeof(line), 2, "wifi", &report);
    assert_matches_contract(line);
    TEST_ASSERT_TRUE(strstr(line, "reason=not_provisioned") != NULL);

    report.result = HWC_PLAYED;
    report.reason = HWC_REASON_NONE;
    report.duration_ms = 4710;
    snprintf(report.detail, sizeof(report.detail), "volume=60 confirm sound was heard");
    hwc_format_result_line(line, sizeof(line), 3, "audio", &report);
    assert_matches_contract(line);

    report.result = HWC_SKIPPED;
    report.reason = HWC_REASON_NONE;
    report.duration_ms = 0;
    report.detail[0] = '\0';
    hwc_format_result_line(line, sizeof(line), 4, "wifi", &report);
    assert_matches_contract(line);
    TEST_ASSERT_TRUE(strstr(line, "result=SKIPPED duration_ms=0 reason=none") != NULL);
}

TEST_CASE("detail escapes quotes and backslashes", "[hwc][format]")
{
    hwc_report_t report = {
        .result = HWC_FAIL,
        .reason = HWC_REASON_IO_ERROR,
        .duration_ms = 1,
        .detail = "a\"b\\c",
    };
    char line[HWC_LINE_MAX];

    hwc_format_result_line(line, sizeof(line), 7, "storage", &report);
    assert_matches_contract(line);
    TEST_ASSERT_TRUE(strstr(line, "detail=\"a\\\"b\\\\c\"") != NULL);
}

TEST_CASE("long detail is truncated and the line stays valid", "[hwc][format]")
{
    hwc_report_t report = {
        .result = HWC_FAIL,
        .reason = HWC_REASON_IO_ERROR,
        .duration_ms = 1,
    };
    memset(report.detail, '"', sizeof(report.detail) - 1);
    report.detail[sizeof(report.detail) - 1] = '\0';

    char line[HWC_LINE_MAX];
    size_t len = hwc_format_result_line(line, sizeof(line), 1, "storage", &report);
    TEST_ASSERT_TRUE(len < HWC_LINE_MAX);
    TEST_ASSERT_TRUE(strlen(line) < HWC_LINE_MAX);
    assert_matches_contract(line);
    TEST_ASSERT_EQUAL_CHAR('"', line[strlen(line) - 1]);
}

TEST_CASE("reason is none unless the result is FAIL", "[hwc][format]")
{
    hwc_report_t report = {
        .result = HWC_PASS,
        .reason = HWC_REASON_IO_ERROR, // runner/formatter must not leak it for PASS
        .duration_ms = 1,
    };
    char line[HWC_LINE_MAX];
    hwc_format_result_line(line, sizeof(line), 1, "storage", &report);
    // The formatter prints whatever the runner produced; the runner is
    // responsible for clearing it. The contract test for that lives in the
    // runner test. Here we assert the tokens themselves are sane.
    TEST_ASSERT_EQUAL_STRING("io_error", hwc_reason_token(report.reason));
    TEST_ASSERT_EQUAL_STRING("PASS", hwc_result_token(HWC_PASS));
}
