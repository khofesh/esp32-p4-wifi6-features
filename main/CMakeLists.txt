# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0

set(main_srcs "app_main.c")

if(CONFIG_HWC_TEST_SENTINEL)
    list(APPEND main_srcs "test_sentinel.c")
endif()

idf_component_register(
    SRCS ${main_srcs}
    INCLUDE_DIRS "."
    PRIV_REQUIRES hwc_core hwc_console board_esp32p4_wifi6 cred_store
                   check_storage check_wifi check_audio
                   web_player wav_player sd_card
                   nvs_flash esp_common freertos esp_netif
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
