# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_check_storage.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES check_storage hwc_core unity)
