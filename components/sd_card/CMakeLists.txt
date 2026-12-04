# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    # Target-only component: nothing to build for the host tests.
    idf_component_register(INCLUDE_DIRS "include")
else()
    idf_component_register(
        SRCS "sd_card.c"
        INCLUDE_DIRS "include"
        REQUIRES sdmmc freertos
        PRIV_REQUIRES board_esp32p4_wifi6 fatfs esp_driver_sdmmc esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
