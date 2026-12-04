/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * ES8311 + I2S0 output. Every failure path releases whatever was opened.
 */
#include "audio_out.h"

#include <stdio.h>
#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_log.h"

static const char *TAG = "audio_out";

#define I2C_PORT I2C_NUM_0
#define I2S_PORT I2S_NUM_0

typedef struct {
    i2c_master_bus_handle_t i2c_bus;
    i2s_chan_handle_t tx;
    esp_codec_dev_handle_t codec;
    const audio_codec_ctrl_if_t *ctrl_if;
    const audio_codec_data_if_t *data_if;
    const audio_codec_if_t *codec_if;
    bool pa_configured;
    bool i2s_enabled;
    bool codec_opened;
} audio_ctx_t;

static audio_ctx_t s_ctx;
static audio_out_failure_t s_failure;
static char s_error[48];

static esp_err_t fail_open(audio_out_failure_t failure, const char *text)
{
    s_failure = failure;
    snprintf(s_error, sizeof(s_error), "%s", text);
    return ESP_FAIL;
}

audio_out_failure_t audio_out_last_failure(void)
{
    return s_failure;
}

const char *audio_out_last_error(void)
{
    return s_error;
}

void audio_out_close(void)
{
    audio_ctx_t *ctx = &s_ctx;
    if (ctx->pa_configured) {
        gpio_set_level(board_pin_get(BOARD_PIN_PA_ENABLE), 0);
    }
    if (ctx->codec != NULL) {
        esp_codec_dev_close(ctx->codec);
        esp_codec_dev_delete(ctx->codec);
        ctx->codec = NULL;
    }
    if (ctx->codec_if != NULL) {
        audio_codec_delete_codec_if(ctx->codec_if);
        ctx->codec_if = NULL;
    }
    if (ctx->data_if != NULL) {
        audio_codec_delete_data_if(ctx->data_if);
        ctx->data_if = NULL;
    }
    if (ctx->ctrl_if != NULL) {
        audio_codec_delete_ctrl_if(ctx->ctrl_if);
        ctx->ctrl_if = NULL;
    }
    if (ctx->tx != NULL) {
        if (ctx->i2s_enabled && !ctx->codec_opened) {
            i2s_channel_disable(ctx->tx);
        }
        i2s_del_channel(ctx->tx);
        ctx->tx = NULL;
    }
    if (ctx->i2c_bus != NULL) {
        i2c_del_master_bus(ctx->i2c_bus);
        ctx->i2c_bus = NULL;
    }
    ctx->i2s_enabled = false;
    ctx->codec_opened = false;
    ctx->pa_configured = false;
}

bool audio_out_is_open(void)
{
    return s_ctx.codec_opened && s_ctx.codec != NULL;
}

void audio_out_pa(bool on)
{
    if (s_ctx.pa_configured) {
        gpio_set_level(board_pin_get(BOARD_PIN_PA_ENABLE), on ? 1 : 0);
    }
}

esp_err_t audio_out_open(uint32_t rate_hz, uint8_t channels)
{
    s_failure = AUDIO_OUT_FAILURE_NONE;
    s_error[0] = '\0';
    if (rate_hz == 0 || channels == 0) {
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "invalid format");
    }
    audio_out_close();
    audio_ctx_t *ctx = &s_ctx;

    i2c_master_bus_config_t i2c_config = {
        .i2c_port = I2C_PORT,
        .sda_io_num = board_pin_get(BOARD_PIN_I2C_SDA),
        .scl_io_num = board_pin_get(BOARD_PIN_I2C_SCL),
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .intr_priority = 0,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t err = i2c_new_master_bus(&i2c_config, &ctx->i2c_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed: %s", esp_err_to_name(err));
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_CODEC, "I2C bus init failed");
    }

    err = i2c_master_probe(ctx->i2c_bus, board_es8311_i2c_addr(), 50);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ES8311 not found at 0x%02x: %s", board_es8311_i2c_addr(),
                 esp_err_to_name(err));
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_CODEC, "ES8311 not detected");
    }

    int pa_pin = board_pin_get(BOARD_PIN_PA_ENABLE);
    gpio_config_t pa_config = {
        .pin_bit_mask = 1ULL << pa_pin,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    err = gpio_config(&pa_config);
    if (err != ESP_OK) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_AMP, "PA GPIO configuration failed");
    }
    ctx->pa_configured = true;
    gpio_set_level(pa_pin, 0);

    i2s_chan_config_t chan_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
    chan_config.auto_clear = true;
    err = i2s_new_channel(&chan_config, &ctx->tx, NULL);
    if (err != ESP_OK) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "I2S channel allocation failed");
    }

    i2s_std_config_t std_config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate_hz),
        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .mclk = board_pin_get(BOARD_PIN_I2S_MCLK),
                .bclk = board_pin_get(BOARD_PIN_I2S_BCLK),
                .ws = board_pin_get(BOARD_PIN_I2S_WS),
                .dout = board_pin_get(BOARD_PIN_I2S_DOUT),
                .din = board_pin_get(BOARD_PIN_I2S_DIN),
                .invert_flags =
                    {
                        .mclk_inv = false,
                        .bclk_inv = false,
                        .ws_inv = false,
                    },
            },
    };
    std_config.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    err = i2s_channel_init_std_mode(ctx->tx, &std_config);
    if (err != ESP_OK) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "I2S init failed");
    }
    err = i2s_channel_enable(ctx->tx);
    if (err != ESP_OK) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "I2S enable failed");
    }
    ctx->i2s_enabled = true;

    audio_codec_i2c_cfg_t codec_i2c = {
        .port = I2C_PORT,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = ctx->i2c_bus,
        .clock_speed_hz = 100000,
    };
    ctx->ctrl_if = audio_codec_new_i2c_ctrl(&codec_i2c);
    if (ctx->ctrl_if == NULL) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_CODEC, "codec control interface failed");
    }

    audio_codec_i2s_cfg_t codec_i2s = {
        .port = I2S_PORT,
        .rx_handle = NULL,
        .tx_handle = ctx->tx,
        .clk_src = 0,
    };
    ctx->data_if = audio_codec_new_i2s_data(&codec_i2s);
    if (ctx->data_if == NULL) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "codec data interface failed");
    }

    es8311_codec_cfg_t es8311 = {
        .ctrl_if = ctx->ctrl_if,
        .gpio_if = NULL,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = -1, /* the PA is controlled directly by audio_out_pa() */
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .digital_mic = false,
        .invert_mclk = false,
        .invert_sclk = false,
        .hw_gain = {0},
        .mclk_div = 256,
    };
    ctx->codec_if = es8311_codec_new(&es8311);
    if (ctx->codec_if == NULL) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_CODEC, "ES8311 init failed");
    }

    esp_codec_dev_cfg_t dev_config = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = ctx->codec_if,
        .data_if = ctx->data_if,
    };
    ctx->codec = esp_codec_dev_new(&dev_config);
    if (ctx->codec == NULL) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_CODEC, "codec device creation failed");
    }

    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16,
        .channel = channels,
        .sample_rate = rate_hz,
        .mclk_multiple = 256,
    };
    if (esp_codec_dev_open(ctx->codec, &fs) != ESP_CODEC_DEV_OK) {
        audio_out_close();
        return fail_open(AUDIO_OUT_FAILURE_PLAYBACK, "codec open failed");
    }
    ctx->codec_opened = true;
    ESP_LOGI(TAG, "codec open: %u Hz, %u ch", (unsigned)rate_hz, (unsigned)channels);
    return ESP_OK;
}

esp_err_t audio_out_write(const void *pcm, size_t bytes)
{
    if (!audio_out_is_open()) {
        return ESP_ERR_INVALID_STATE;
    }
    if (pcm == NULL || bytes == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    int ret = esp_codec_dev_write(s_ctx.codec, (void *)pcm, (int)bytes);
    return ret == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}

esp_err_t audio_out_set_volume(uint8_t pct)
{
    if (!audio_out_is_open()) {
        return ESP_ERR_INVALID_STATE;
    }
    if (pct > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    int ret = esp_codec_dev_set_out_vol(s_ctx.codec, pct);
    return ret == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}
