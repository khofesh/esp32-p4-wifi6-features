# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS "console_args.c" "masked_input.c"
        INCLUDE_DIRS "include"
        REQUIRES hwc_core
        PRIV_REQUIRES cred_store esp_common
    )
else()
    idf_component_register(
        SRCS "console_args.c" "masked_input.c" "hwc_console.c"
        INCLUDE_DIRS "include"
        REQUIRES hwc_core
        PRIV_REQUIRES cred_store check_wifi console freertos esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
