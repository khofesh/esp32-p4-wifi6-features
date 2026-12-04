# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_main.c" "test_wp_path.c" "test_wp_json.c" "test_wp_filter.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES web_player wav_player unity)

idf_component_set_property(${COMPONENT_NAME} WHOLE_ARCHIVE TRUE)
