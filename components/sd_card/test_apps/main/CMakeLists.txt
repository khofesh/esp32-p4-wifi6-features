# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_sd_card.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES sd_card unity freertos)
