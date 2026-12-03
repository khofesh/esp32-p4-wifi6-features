/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <string.h>

#include "cred_types.h"
#include "unity.h"

TEST_CASE("SSID validation table", "[cred][validate]")
{
    TEST_ASSERT_EQUAL_INT(CRED_E_SSID_EMPTY, cred_validate_ssid("", 0));
    TEST_ASSERT_EQUAL_INT(CRED_E_SSID_EMPTY, cred_validate_ssid(NULL, 0));

    const char *ssid32 = "abcdefghijklmnopqrstuvwxyz012345"; // 32 bytes
    TEST_ASSERT_EQUAL_UINT32(32, (uint32_t)strlen(ssid32));
    TEST_ASSERT_EQUAL_INT(CRED_OK, cred_validate_ssid(ssid32, 32));

    const char *ssid33 = "abcdefghijklmnopqrstuvwxyz0123456"; // 33 bytes
    TEST_ASSERT_EQUAL_UINT32(33, (uint32_t)strlen(ssid33));
    TEST_ASSERT_EQUAL_INT(CRED_E_SSID_LONG, cred_validate_ssid(ssid33, 33));

    // UTF-8 bytes are allowed; validation is a byte-length check.
    const char *utf8_ssid = "caf\xc3\xa9-\xe7\xbd\x91\xe7\xbb\x9c";
    TEST_ASSERT_EQUAL_INT(CRED_OK, cred_validate_ssid(utf8_ssid, strlen(utf8_ssid)));
}

TEST_CASE("password validation table", "[cred][validate]")
{
    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_SHORT, cred_validate_pass("1234567", 7));
    TEST_ASSERT_EQUAL_INT(CRED_OK, cred_validate_pass("12345678", 8));

    const char *p63 = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!";
    TEST_ASSERT_EQUAL_UINT32(63, (uint32_t)strlen(p63));
    TEST_ASSERT_EQUAL_INT(CRED_OK, cred_validate_pass(p63, 63));

    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_LONG, cred_validate_pass(p63, 64));

    const char *hex64 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    TEST_ASSERT_EQUAL_UINT32(64, (uint32_t)strlen(hex64));
    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_LONG, cred_validate_pass(hex64, strlen(hex64)));

    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_CHARSET, cred_validate_pass("abcdefg\t", 8));
    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_CHARSET, cred_validate_pass("abcdefg\x7f", 8));
    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_CHARSET, cred_validate_pass("abcdefg\x1b", 8));
}

TEST_CASE("error messages match the table and never contain the password", "[cred][validate]")
{
    const char *password = "sup3r-secret-pw";
    struct {
        cred_error_t code;
        const char *message;
    } rows[] = {
        {CRED_E_SSID_EMPTY, "network name must not be empty"},
        {CRED_E_SSID_LONG, "network name longer than 32 bytes"},
        {CRED_E_PASS_SHORT, "password shorter than 8 characters"},
        {CRED_E_PASS_LONG, "password longer than 63 characters"},
        {CRED_E_PASS_CHARSET, "password contains unsupported characters"},
    };

    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const char *text = cred_strerror(rows[i].code);
        TEST_ASSERT_EQUAL_STRING(rows[i].message, text);
        TEST_ASSERT_NULL(strstr(text, password));
    }

    TEST_ASSERT_EQUAL_STRING("unavailable", cred_state_name(CRED_STATE_UNAVAILABLE));
    TEST_ASSERT_EQUAL_STRING("not_provisioned", cred_state_name(CRED_STATE_NOT_PROVISIONED));
    TEST_ASSERT_EQUAL_STRING("provisioned", cred_state_name(CRED_STATE_PROVISIONED));
    TEST_ASSERT_EQUAL_STRING("one-time setup not done",
                             cred_unavailable_cause_text(CRED_UNAVAILABLE_ONE_TIME_SETUP));
    TEST_ASSERT_EQUAL_STRING("storage error",
                             cred_unavailable_cause_text(CRED_UNAVAILABLE_STORAGE));
}
