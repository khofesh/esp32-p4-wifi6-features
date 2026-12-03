# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

set(hwc_srcs "hwc_format.c" "hwc_runner.c")

if("${IDF_TARGET}" STREQUAL "linux")
    list(APPEND hwc_srcs "hwc_platform_host.c")
    idf_component_register(
        SRCS ${hwc_srcs}
        INCLUDE_DIRS "include"
    )
else()
    list(APPEND hwc_srcs "hwc_platform_target.c")
    idf_component_register(
        SRCS ${hwc_srcs}
        INCLUDE_DIRS "include"
        PRIV_REQUIRES esp_timer freertos esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
