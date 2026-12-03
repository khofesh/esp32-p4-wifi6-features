/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdio.h>
#include <string.h>

#include "cred_types.h"
#include "hwc_masked_input.h"
#include "unity.h"

typedef struct {
    const char *input;
    size_t pos;
    char output[512];
    size_t output_len;
} fake_terminal_t;

static int fake_read(void *ctx)
{
    fake_terminal_t *term = (fake_terminal_t *)ctx;
    if (term->input[term->pos] == '\0') {
        return -1;
    }
    return (unsigned char)term->input[term->pos++];
}

static void fake_write(void *ctx, const char *text)
{
    fake_terminal_t *term = (fake_terminal_t *)ctx;
    size_t len = strlen(text);
    if (term->output_len + len < sizeof(term->output)) {
        memcpy(term->output + term->output_len, text, len);
        term->output_len += len;
        term->output[term->output_len] = '\0';
    }
}

static size_t count_char(const char *text, char c)
{
    size_t n = 0;
    for (; *text != '\0'; text++) {
        if (*text == c) {
            n++;
        }
    }
    return n;
}

TEST_CASE("masked editor echoes stars for printable characters", "[console][masked]")
{
    fake_terminal_t term = {.input = "secret12\n"};
    char buf[32];
    size_t len = 0;

    hwc_line_status_t status =
        hwc_line_edit(buf, sizeof(buf), &len, true, fake_read, fake_write, &term);
    TEST_ASSERT_EQUAL_INT(HWC_LINE_OK, status);
    TEST_ASSERT_EQUAL_STRING("secret12", buf);
    TEST_ASSERT_EQUAL_UINT32(8, (uint32_t)len);
    TEST_ASSERT_EQUAL_UINT32(8, (uint32_t)count_char(term.output, '*'));
    TEST_ASSERT_NULL(strstr(term.output, "secret"));
}

TEST_CASE("backspace removes one character and echoes a destructive sequence", "[console][masked]")
{
    fake_terminal_t term = {.input = "ab\x08"
                                     "c\n"};
    char buf[32];
    size_t len = 0;

    hwc_line_status_t status =
        hwc_line_edit(buf, sizeof(buf), &len, true, fake_read, fake_write, &term);
    TEST_ASSERT_EQUAL_INT(HWC_LINE_OK, status);
    TEST_ASSERT_EQUAL_STRING("ac", buf);
    TEST_ASSERT_EQUAL_UINT32(2, (uint32_t)len);
    TEST_ASSERT_NOT_NULL(strstr(term.output, "\b \b"));
    TEST_ASSERT_EQUAL_UINT32(3, (uint32_t)count_char(term.output, '*'));
}

TEST_CASE("Ctrl-C aborts and zeroes the buffer", "[console][masked]")
{
    fake_terminal_t term = {.input = "ab\x03"};
    char buf[32];
    memset(buf, 'x', sizeof(buf));

    hwc_line_status_t status =
        hwc_line_edit(buf, sizeof(buf), NULL, true, fake_read, fake_write, &term);
    TEST_ASSERT_EQUAL_INT(HWC_LINE_ABORTED, status);
    for (size_t i = 0; i < sizeof(buf); i++) {
        TEST_ASSERT_EQUAL_INT(0, buf[i]);
    }
}

TEST_CASE("the 64th character is refused and Enter reports PASS_LONG", "[console][masked]")
{
    char input[80];
    memset(input, 'a', 64);
    input[64] = '\n';
    input[65] = '\0';

    fake_terminal_t term = {.input = input};
    char buf[64];
    size_t len = 0;

    hwc_line_status_t status =
        hwc_line_edit(buf, sizeof(buf), &len, true, fake_read, fake_write, &term);
    TEST_ASSERT_EQUAL_INT(CRED_E_PASS_LONG, status);
    TEST_ASSERT_EQUAL_INT(HWC_LINE_TOO_LONG, status);
    TEST_ASSERT_EQUAL_UINT32(63, (uint32_t)count_char(term.output, '*'));
}

TEST_CASE("secure wipe clears memory", "[console][masked]")
{
    char buf[16];
    memset(buf, 'x', sizeof(buf));
    hwc_secure_wipe(buf, sizeof(buf));
    for (size_t i = 0; i < sizeof(buf); i++) {
        TEST_ASSERT_EQUAL_INT(0, buf[i]);
    }
}
