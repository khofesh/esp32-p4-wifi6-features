# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
idf_component_register(SRCS "test_main.c" "test_console_args.c" "test_masked_input.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES hwc_console hwc_core cred_store unity)

idf_component_set_property(${COMPONENT_NAME} WHOLE_ARCHIVE TRUE)
