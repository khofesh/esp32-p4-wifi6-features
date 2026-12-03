/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Single-source board abstraction (Constitution VII). Feature components take
 * every board GPIO from this API, never from a literal.
 */
#pragma once

#include <stddef.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Stable identifier for every board pin in board_pin_table(). */
typedef enum {
    BOARD_PIN_SD_CLK = 0,
    BOARD_PIN_SD_CMD,
    BOARD_PIN_SD_D0,
    BOARD_PIN_SD_D1,
    BOARD_PIN_SD_D2,
    BOARD_PIN_SD_D3,
    BOARD_PIN_I2C_SCL,
    BOARD_PIN_I2C_SDA,
    BOARD_PIN_I2S_MCLK,
    BOARD_PIN_I2S_BCLK,
    BOARD_PIN_I2S_WS,
    BOARD_PIN_I2S_DOUT,
    BOARD_PIN_I2S_DIN,
    BOARD_PIN_PA_ENABLE,
    BOARD_PIN_HOSTED_SDIO_CLK,
    BOARD_PIN_HOSTED_SDIO_CMD,
    BOARD_PIN_HOSTED_SDIO_D0,
    BOARD_PIN_HOSTED_SDIO_D1,
    BOARD_PIN_HOSTED_SDIO_D2,
    BOARD_PIN_HOSTED_SDIO_D3,
    BOARD_PIN_C6_RESET,
    BOARD_PIN_COUNT,
} board_pin_id_t;

/** One row of the committed pin map. Strings are static and never NULL. */
typedef struct {
    int gpio;
    const char *function;
    const char *owner;
} board_pin_t;

/**
 * @brief Return the immutable pin table.
 *
 * @param[out] count Receives the number of entries. May be NULL.
 * @return Pointer to BOARD_PIN_COUNT static entries.
 */
const board_pin_t *board_pin_table(size_t *count);

/**
 * @brief Return one GPIO number.
 *
 * @param[in] id Valid board pin identifier.
 * @return GPIO number, or -1 for an invalid identifier.
 */
int board_pin_get(board_pin_id_t id);

/** On-chip LDO channel that powers the SD card slot (0-7). */
int board_sd_ldo_channel(void);

/** 7-bit I2C address of the ES8311 codec. */
int board_es8311_i2c_addr(void);

/**
 * @brief Acquire the one and only SDMMC host controller.
 *
 * The ESP32-P4 has one controller with two slots: slot 0 is the SD card and
 * slot 1 is the ESP32-C6 SDIO link. The controller is initialised once per
 * boot and never de-initialised; only individual slots are released
 * (research R12). Calling this after esp_hosted already initialised the host
 * is a success.
 *
 * @return ESP_OK when the host is usable, otherwise the sdmmc_host_init error.
 */
esp_err_t board_sdmmc_host_acquire(void);

#ifdef __cplusplus
}
#endif
