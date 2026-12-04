# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_wav_player.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES wav_player sd_card unity freertos esp_timer)
