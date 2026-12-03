/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#pragma once

#include <stddef.h>

#include "hwc.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HWC_SELECTION_ALL = 0,
    HWC_SELECTION_STORAGE,
    HWC_SELECTION_WIFI,
    HWC_SELECTION_AUDIO,
} hwc_check_selection_t;

/**
 * @brief Parse arguments after the `run` command.
 *
 * @param[in] argc Number of arguments (0 for `run`).
 * @param[in] argv Argument vector; argv[0] is the first check name.
 * @param[out] selection Parsed selection.
 * @param[out] err Receives "error: ..." on failure.
 * @return 0 on success, 1 on error.
 */
int hwc_console_parse_run(int argc, char **argv, hwc_check_selection_t *selection, char *err,
                          size_t err_len);

/**
 * @brief Reject any argument to a command that takes none.
 *
 * @return 0 when argc is 0, otherwise 1 with "error: <command> takes no arguments".
 */
int hwc_console_parse_no_args(const char *command, int argc, char **argv, char *err,
                              size_t err_len);

/** Registry name for a selection, or NULL for HWC_SELECTION_ALL. */
const char *hwc_console_selection_name(hwc_check_selection_t selection);

/** Register the commands and start the esp_console REPL task. */
void hwc_console_start(void);

#ifdef __cplusplus
}
#endif
