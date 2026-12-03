/*
 * Host-side test for the board pin table (Constitution V/VII).
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "sdkconfig.h"
#include "unity.h"

TEST_CASE("board pin getters return the Kconfig defaults", "[board]")
{
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_CLK_GPIO, board_pin_get(BOARD_PIN_SD_CLK));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_CMD_GPIO, board_pin_get(BOARD_PIN_SD_CMD));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_D0_GPIO, board_pin_get(BOARD_PIN_SD_D0));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_D1_GPIO, board_pin_get(BOARD_PIN_SD_D1));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_D2_GPIO, board_pin_get(BOARD_PIN_SD_D2));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_D3_GPIO, board_pin_get(BOARD_PIN_SD_D3));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2C_SCL_GPIO, board_pin_get(BOARD_PIN_I2C_SCL));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2C_SDA_GPIO, board_pin_get(BOARD_PIN_I2C_SDA));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2S_MCLK_GPIO, board_pin_get(BOARD_PIN_I2S_MCLK));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2S_BCLK_GPIO, board_pin_get(BOARD_PIN_I2S_BCLK));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2S_WS_GPIO, board_pin_get(BOARD_PIN_I2S_WS));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2S_DOUT_GPIO, board_pin_get(BOARD_PIN_I2S_DOUT));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_I2S_DIN_GPIO, board_pin_get(BOARD_PIN_I2S_DIN));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_PA_GPIO, board_pin_get(BOARD_PIN_PA_ENABLE));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_CLK_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_CLK));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_CMD_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_CMD));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_D0_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_D0));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_D1_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_D1));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_D2_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_D2));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_HOSTED_SDIO_D3_GPIO,
                          board_pin_get(BOARD_PIN_HOSTED_SDIO_D3));
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_C6_RESET_GPIO, board_pin_get(BOARD_PIN_C6_RESET));

    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_SD_LDO_CHANNEL, board_sd_ldo_channel());
    TEST_ASSERT_EQUAL_INT(CONFIG_BOARD_ES8311_I2C_ADDR, board_es8311_i2c_addr());
    TEST_ASSERT_EQUAL_INT(-1, board_pin_get(BOARD_PIN_COUNT));
}

TEST_CASE("board pin table is complete, unique and documented", "[board]")
{
    size_t count = 0;
    const board_pin_t *pins = board_pin_table(&count);

    TEST_ASSERT_NOT_NULL(pins);
    TEST_ASSERT_EQUAL_UINT32(BOARD_PIN_COUNT, (uint32_t)count);

    for (size_t i = 0; i < count; i++) {
        TEST_ASSERT_NOT_NULL(pins[i].function);
        TEST_ASSERT_NOT_NULL(pins[i].owner);
        TEST_ASSERT_TRUE(strlen(pins[i].function) > 0);
        TEST_ASSERT_TRUE(strlen(pins[i].owner) > 0);
        TEST_ASSERT_TRUE(pins[i].gpio >= 0);
        TEST_ASSERT_TRUE(pins[i].gpio <= 54);
    }

    for (size_t i = 0; i < count; i++) {
        for (size_t j = i + 1; j < count; j++) {
            if (pins[i].gpio == pins[j].gpio) {
                TEST_FAIL_MESSAGE("the same GPIO appears twice in board_pin_table()");
            }
        }
    }

    printf("board pin table: %u unique pins\n", (unsigned)count);
}
