# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

set(board_srcs "board_pins.c")
set(board_priv_requires "")

if(NOT "${IDF_TARGET}" STREQUAL "linux")
    list(APPEND board_srcs "board.c")
    list(APPEND board_priv_requires esp_driver_sdmmc sdmmc esp_common)
endif()

idf_component_register(
    SRCS ${board_srcs}
    INCLUDE_DIRS "include"
    PRIV_REQUIRES ${board_priv_requires}
)

if(NOT "${IDF_TARGET}" STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
