# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS "hwc_tone.c"
        INCLUDE_DIRS "include"
    )
    target_link_libraries(${COMPONENT_LIB} INTERFACE m)
else()
    idf_component_register(
        SRCS "hwc_tone.c" "check_audio.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES hwc_core audio_out esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
