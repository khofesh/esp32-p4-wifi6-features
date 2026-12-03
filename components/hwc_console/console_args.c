/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure command-line parsing for the console. Host-tested; no IDF dependency.
 */
#include "hwc_console.h"

#include <stdio.h>
#include <string.h>

const char *hwc_console_selection_name(hwc_check_selection_t selection)
{
    switch (selection) {
    case HWC_SELECTION_STORAGE:
        return "storage";
    case HWC_SELECTION_WIFI:
        return "wifi";
    case HWC_SELECTION_AUDIO:
        return "audio";
    default:
        return NULL;
    }
}

int hwc_console_parse_run(int argc, char **argv, hwc_check_selection_t *selection, char *err,
                          size_t err_len)
{
    if (selection == NULL || err == NULL || err_len == 0) {
        return 1;
    }

    if (argc == 0) {
        *selection = HWC_SELECTION_ALL;
        return 0;
    }

    if (argc > 1) {
        snprintf(err, err_len, "error: run takes at most one check name");
        return 1;
    }

    if (argv == NULL || argv[0] == NULL) {
        snprintf(err, err_len, "error: run takes at most one check name");
        return 1;
    }

    if (strcmp(argv[0], "storage") == 0) {
        *selection = HWC_SELECTION_STORAGE;
        return 0;
    }
    if (strcmp(argv[0], "wifi") == 0) {
        *selection = HWC_SELECTION_WIFI;
        return 0;
    }
    if (strcmp(argv[0], "audio") == 0) {
        *selection = HWC_SELECTION_AUDIO;
        return 0;
    }

    snprintf(err, err_len, "error: unknown check '%s'", argv[0]);
    return 1;
}

int hwc_console_parse_no_args(const char *command, int argc, char **argv, char *err, size_t err_len)
{
    (void)argv;
    if (argc == 0) {
        return 0;
    }
    if (err != NULL && err_len > 0) {
        snprintf(err, err_len, "error: %s takes no arguments", command);
    }
    return 1;
}
