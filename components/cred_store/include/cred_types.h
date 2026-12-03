/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure credential types: validation result codes and the public status shape.
 * No Wi-Fi or NVS headers, so this file builds on the Linux host as well.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRED_SSID_MAX 32
#define CRED_PASS_MIN 8
#define CRED_PASS_MAX 63

typedef enum {
    CRED_OK = 0,
    CRED_E_SSID_EMPTY,
    CRED_E_SSID_LONG,
    CRED_E_PASS_SHORT,
    CRED_E_PASS_LONG,
    CRED_E_PASS_CHARSET,
    CRED_E_STORAGE,
    CRED_E_NOT_PROVISIONED,
} cred_error_t;

typedef enum {
    CRED_STATE_UNAVAILABLE = 0,
    CRED_STATE_NOT_PROVISIONED,
    CRED_STATE_PROVISIONED,
} cred_state_t;

typedef enum {
    CRED_UNAVAILABLE_NONE = 0,
    CRED_UNAVAILABLE_ONE_TIME_SETUP,
    CRED_UNAVAILABLE_STORAGE,
} cred_unavailable_cause_t;

typedef struct {
    cred_state_t state;
    cred_unavailable_cause_t cause;
    char ssid[CRED_SSID_MAX + 1];
    bool password_set;
} cred_status_t;

/** Human-readable error text. Never includes credential content. */
const char *cred_strerror(cred_error_t error);

/** Validation table from data-model.md. Pure; host-tested. */
cred_error_t cred_validate_ssid(const char *ssid, size_t len);
cred_error_t cred_validate_pass(const char *pass, size_t len);

/** Stable state name for the HWC:INFO line: unavailable/not_provisioned/provisioned. */
const char *cred_state_name(cred_state_t state);

/** Text for the unavailable cause. */
const char *cred_unavailable_cause_text(cred_unavailable_cause_t cause);

#ifdef __cplusplus
}
#endif
