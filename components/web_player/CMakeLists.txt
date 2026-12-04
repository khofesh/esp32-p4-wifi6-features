# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

set(wp_srcs "path.c" "json.c")

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS ${wp_srcs}
        INCLUDE_DIRS "include"
        REQUIRES wav_player
        PRIV_REQUIRES esp_common
    )
else()
    list(APPEND wp_srcs "http.c" "listing.c")
    idf_component_register(
        SRCS ${wp_srcs}
        INCLUDE_DIRS "include"
        REQUIRES wav_player
        PRIV_REQUIRES esp_http_server sd_card fatfs esp_common freertos
        EMBED_TXTFILES "www/index.html" "www/app.js" "www/style.css"
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
