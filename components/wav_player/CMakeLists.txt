# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

set(wav_srcs "wav_parse.c" "player_state.c")

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS ${wav_srcs}
        INCLUDE_DIRS "include"
        PRIV_REQUIRES esp_common
    )
else()
    list(APPEND wav_srcs "player.c")
    idf_component_register(
        SRCS ${wav_srcs}
        INCLUDE_DIRS "include"
        PRIV_REQUIRES audio_out sd_card freertos esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
