# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS "wifi_logic.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES hwc_core esp_netif
    )
else()
    idf_component_register(
        SRCS "wifi_logic.c" "check_wifi.c" "wifi_hosted.c" "wifi_link.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES hwc_core board_esp32p4_wifi6 cred_store esp_wifi
                       espressif__esp_wifi_remote espressif__esp_hosted
                       esp_netif esp_event esp_timer nvs_flash freertos esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
