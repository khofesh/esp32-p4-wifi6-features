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
        PRIV_REQUIRES hwc_core board_esp32p4_wifi6 esp_driver_i2c esp_driver_i2s
                       esp_driver_gpio espressif__esp_codec_dev esp_timer
                       esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
