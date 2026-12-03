/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure pin table. This file is the only place where the GPIO numbers enter the
 * firmware; the getters and the host test both read this table. It builds on
 * the Linux host target as well as on the ESP32-P4.
 */
#include "board.h"

#include "sdkconfig.h"

static const board_pin_t s_pins[BOARD_PIN_COUNT] = {
    [BOARD_PIN_SD_CLK] = {CONFIG_BOARD_SD_CLK_GPIO, "SDMMC slot 0 CLK", "check_storage"},
    [BOARD_PIN_SD_CMD] = {CONFIG_BOARD_SD_CMD_GPIO, "SDMMC slot 0 CMD", "check_storage"},
    [BOARD_PIN_SD_D0] = {CONFIG_BOARD_SD_D0_GPIO, "SDMMC slot 0 D0", "check_storage"},
    [BOARD_PIN_SD_D1] = {CONFIG_BOARD_SD_D1_GPIO, "SDMMC slot 0 D1", "check_storage"},
    [BOARD_PIN_SD_D2] = {CONFIG_BOARD_SD_D2_GPIO, "SDMMC slot 0 D2", "check_storage"},
    [BOARD_PIN_SD_D3] = {CONFIG_BOARD_SD_D3_GPIO, "SDMMC slot 0 D3", "check_storage"},
    [BOARD_PIN_I2C_SCL] = {CONFIG_BOARD_I2C_SCL_GPIO, "I2C SCL", "check_audio"},
    [BOARD_PIN_I2C_SDA] = {CONFIG_BOARD_I2C_SDA_GPIO, "I2C SDA", "check_audio"},
    [BOARD_PIN_I2S_MCLK] = {CONFIG_BOARD_I2S_MCLK_GPIO, "I2S0 MCLK", "check_audio"},
    [BOARD_PIN_I2S_BCLK] = {CONFIG_BOARD_I2S_BCLK_GPIO, "I2S0 BCLK", "check_audio"},
    [BOARD_PIN_I2S_WS] = {CONFIG_BOARD_I2S_WS_GPIO, "I2S0 WS", "check_audio"},
    [BOARD_PIN_I2S_DOUT] = {CONFIG_BOARD_I2S_DOUT_GPIO, "I2S0 DOUT", "check_audio"},
    [BOARD_PIN_I2S_DIN] = {CONFIG_BOARD_I2S_DIN_GPIO, "I2S0 DIN", "check_audio"},
    [BOARD_PIN_PA_ENABLE] = {CONFIG_BOARD_PA_GPIO, "Power amplifier enable", "check_audio"},
    [BOARD_PIN_HOSTED_SDIO_CLK] = {CONFIG_BOARD_HOSTED_SDIO_CLK_GPIO, "ESP32-C6 SDIO CLK",
                                   "esp_hosted (slot 1)"},
    [BOARD_PIN_HOSTED_SDIO_CMD] = {CONFIG_BOARD_HOSTED_SDIO_CMD_GPIO, "ESP32-C6 SDIO CMD",
                                   "esp_hosted (slot 1)"},
    [BOARD_PIN_HOSTED_SDIO_D0] = {CONFIG_BOARD_HOSTED_SDIO_D0_GPIO, "ESP32-C6 SDIO D0",
                                  "esp_hosted (slot 1)"},
    [BOARD_PIN_HOSTED_SDIO_D1] = {CONFIG_BOARD_HOSTED_SDIO_D1_GPIO, "ESP32-C6 SDIO D1",
                                  "esp_hosted (slot 1)"},
    [BOARD_PIN_HOSTED_SDIO_D2] = {CONFIG_BOARD_HOSTED_SDIO_D2_GPIO, "ESP32-C6 SDIO D2",
                                  "esp_hosted (slot 1)"},
    [BOARD_PIN_HOSTED_SDIO_D3] = {CONFIG_BOARD_HOSTED_SDIO_D3_GPIO, "ESP32-C6 SDIO D3",
                                  "esp_hosted (slot 1)"},
    [BOARD_PIN_C6_RESET] = {CONFIG_BOARD_C6_RESET_GPIO, "ESP32-C6 reset", "esp_hosted"},
};

const board_pin_t *board_pin_table(size_t *count)
{
    if (count != NULL) {
        *count = BOARD_PIN_COUNT;
    }
    return s_pins;
}

int board_pin_get(board_pin_id_t id)
{
    if (id < 0 || id >= BOARD_PIN_COUNT) {
        return -1;
    }
    return s_pins[id].gpio;
}

int board_sd_ldo_channel(void)
{
    return CONFIG_BOARD_SD_LDO_CHANNEL;
}

int board_es8311_i2c_addr(void)
{
    return CONFIG_BOARD_ES8311_I2C_ADDR;
}
