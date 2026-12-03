# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_main.c" "test_board_pins.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES board_esp32p4_wifi6 unity)

idf_component_set_property(${COMPONENT_NAME} WHOLE_ARCHIVE TRUE)
