# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS "storage_errmap.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES hwc_core esp_common
    )
else()
    idf_component_register(
        SRCS "storage_errmap.c" "check_storage.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES board_esp32p4_wifi6 hwc_core sd_card esp_driver_sdmmc sdmmc fatfs
                       esp_timer esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
