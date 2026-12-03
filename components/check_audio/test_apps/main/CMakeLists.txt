# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_check_audio.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES check_audio board_esp32p4_wifi6 hwc_core
                                      esp_driver_gpio unity)
