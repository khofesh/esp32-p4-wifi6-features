# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

if("${IDF_TARGET}" STREQUAL "linux")
    idf_component_register(
        SRCS "cred_validate.c"
        INCLUDE_DIRS "include"
    )
else()
    idf_component_register(
        SRCS "cred_validate.c" "cred_store.c"
        INCLUDE_DIRS "include"
        REQUIRES esp_wifi
        PRIV_REQUIRES nvs_flash nvs_sec_provider efuse esp_security
                       espressif__esp_wifi_remote board_esp32p4_wifi6 esp_common
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
