/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Write-only credential store. There is deliberately no function that returns
 * the password: the only path out of the store is
 * cred_store_apply_to_wifi_config(), which copies it into the driver config.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "cred_types.h"
#include "esp_err.h"
#include "esp_wifi.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Open the encrypted wifi_cred NVS partition.
 *
 * Checks that the configured eFuse block has purpose HMAC_UP, registers the
 * HMAC NVS scheme, reads the key configuration and opens the partition. It
 * never calls nvs_flash_init() or any key-generation API, so it can never burn
 * an eFuse. On failure the store is UNAVAILABLE for the rest of the boot and
 * refuses all writes; there is no plain-NVS fallback.
 *
 * @return ESP_OK when the store is usable, otherwise an error. The function is
 * idempotent.
 */
esp_err_t cred_store_open(void);

/**
 * @brief Store or replace both credential fields in one atomic NVS blob.
 *
 * @param[in] ssid SSID bytes (1-32, not NUL terminated).
 * @param[in] ssid_len Number of SSID bytes.
 * @param[in] pass NUL-terminated password (8-63 printable ASCII).
 * @return CRED_OK on success, or a validation/storage error.
 */
cred_error_t cred_store_set(const char *ssid, size_t ssid_len, const char *pass);

/** Erase the credential blob. */
cred_error_t cred_store_erase(void);

/**
 * @brief Copy the current status into @p status.
 *
 * Returns the SSID and whether a password is set. Never returns the password.
 */
cred_error_t cred_store_status(cred_status_t *status);

/**
 * @brief Copy SSID/password into a Wi-Fi driver config.
 *
 * The caller must wipe the password field of the config after
 * esp_wifi_set_config() returns.
 *
 * @return CRED_OK, CRED_E_NOT_PROVISIONED or CRED_E_STORAGE.
 */
cred_error_t cred_store_apply_to_wifi_config(wifi_config_t *config);

#ifdef __cplusplus
}
#endif
