/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app for the audio check: PLAYED, then the PA GPIO reads low.
 */
#include <string.h>

#include "board.h"
#include "check_audio.h"
#include "driver/gpio.h"
#include "hwc.h"
#include "unity.h"

TEST_CASE("audio check plays and leaves the amplifier off", "[audio]")
{
    hwc_report_t report = {0};
    hwc_result_t result = audio_check_run(&report);
    TEST_ASSERT_EQUAL_INT(HWC_PLAYED, result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NONE, report.reason);
    TEST_ASSERT_NOT_NULL(strstr(report.detail, "volume="));

    int pa_level = gpio_get_level(board_pin_get(BOARD_PIN_PA_ENABLE));
    TEST_ASSERT_EQUAL_INT(0, pa_level);
}

void app_main(void)
{
    unity_run_all_tests();
}
