/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app for the storage check. Run with a FAT32 card for the PASS
 * case, or enable TEST_EXPECT_NO_CARD with the card removed.
 */
#include <string.h>

#include "check_storage.h"
#include "hwc.h"
#include "unity.h"

TEST_CASE("storage check passes or reports no_card and releases the slot", "[storage]")
{
    hwc_report_t first = {0};
    hwc_result_t result = storage_check_run(&first);

#if CONFIG_TEST_EXPECT_NO_CARD
    TEST_ASSERT_EQUAL_INT(HWC_FAIL, result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NO_CARD, first.reason);
#else
    TEST_ASSERT_EQUAL_INT(HWC_PASS, result);
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NONE, first.reason);
    TEST_ASSERT_TRUE(strlen(first.detail) > 0);
#endif

    // A second run proves the slot and the LDO handle were released.
    hwc_report_t second = {0};
    result = storage_check_run(&second);
    TEST_ASSERT_EQUAL_INT(first.result, second.result);
    TEST_ASSERT_EQUAL_INT(first.reason, second.reason);
}

void app_main(void)
{
    unity_run_all_tests();
}
