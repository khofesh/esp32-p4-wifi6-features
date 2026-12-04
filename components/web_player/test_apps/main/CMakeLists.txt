# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_web_player.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES web_player sd_card unity esp_http_client freertos)
