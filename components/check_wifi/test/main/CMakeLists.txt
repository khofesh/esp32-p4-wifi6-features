# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_main.c" "test_wifi_logic.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES check_wifi hwc_core unity)

idf_component_set_property(${COMPONENT_NAME} WHOLE_ARCHIVE TRUE)
