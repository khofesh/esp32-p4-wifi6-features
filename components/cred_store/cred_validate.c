/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure credential validation (data-model.md validation table). Host-tested.
 */
#include "cred_types.h"

#include <string.h>

const char *cred_strerror(cred_error_t error)
{
    switch (error) {
    case CRED_OK:
        return "ok";
    case CRED_E_SSID_EMPTY:
        return "network name must not be empty";
    case CRED_E_SSID_LONG:
        return "network name longer than 32 bytes";
    case CRED_E_PASS_SHORT:
        return "password shorter than 8 characters";
    case CRED_E_PASS_LONG:
        return "password longer than 63 characters";
    case CRED_E_PASS_CHARSET:
        return "password contains unsupported characters";
    case CRED_E_STORAGE:
        return "secure credential storage unavailable";
    case CRED_E_NOT_PROVISIONED:
        return "credentials not provisioned";
    default:
        return "unknown credential error";
    }
}

cred_error_t cred_validate_ssid(const char *ssid, size_t len)
{
    if (ssid == NULL || len == 0) {
        return CRED_E_SSID_EMPTY;
    }
    if (len > CRED_SSID_MAX) {
        return CRED_E_SSID_LONG;
    }
    return CRED_OK;
}

cred_error_t cred_validate_pass(const char *pass, size_t len)
{
    if (pass == NULL || len < CRED_PASS_MIN) {
        return CRED_E_PASS_SHORT;
    }
    if (len > CRED_PASS_MAX) {
        return CRED_E_PASS_LONG;
    }
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)pass[i];
        if (c < 0x20 || c > 0x7E) {
            return CRED_E_PASS_CHARSET;
        }
    }
    return CRED_OK;
}

const char *cred_state_name(cred_state_t state)
{
    switch (state) {
    case CRED_STATE_UNAVAILABLE:
        return "unavailable";
    case CRED_STATE_NOT_PROVISIONED:
        return "not_provisioned";
    case CRED_STATE_PROVISIONED:
        return "provisioned";
    default:
        return "unavailable";
    }
}

const char *cred_unavailable_cause_text(cred_unavailable_cause_t cause)
{
    switch (cause) {
    case CRED_UNAVAILABLE_ONE_TIME_SETUP:
        return "one-time setup not done";
    case CRED_UNAVAILABLE_STORAGE:
        return "storage error";
    default:
        return "";
    }
}
