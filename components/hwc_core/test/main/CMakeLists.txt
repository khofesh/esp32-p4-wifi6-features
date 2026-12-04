# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_main.c" "test_hwc_format.c" "test_hwc_runner.c" "test_hwc_summary.c"
                       "test_hwc_hooks.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES hwc_core unity)

idf_component_set_property(${COMPONENT_NAME} WHOLE_ARCHIVE TRUE)
