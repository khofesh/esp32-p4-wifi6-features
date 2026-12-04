# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    # Target-only component: nothing to build for the host tests.
    idf_component_register(INCLUDE_DIRS "include")
else()
    idf_component_register(
        SRCS "audio_out.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES board_esp32p4_wifi6 esp_driver_i2c esp_driver_i2s
                       esp_driver_gpio espressif__esp_codec_dev esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
