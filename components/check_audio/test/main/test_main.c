/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdlib.h>

#include "sdkconfig.h"
#include "unity.h"

void app_main(void)
{
    unity_run_all_tests();
#if CONFIG_IDF_TARGET_LINUX
    // The Linux port restarts app_main otherwise; make CI get a real status.
    exit(Unity.TestFailures == 0 ? 0 : 1);
#endif
}
