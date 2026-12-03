/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * ES8311 + I2S0 playback check. Every path releases the PA, codec, I2S
 * channel and I2C bus before returning (FR-030, FR-033).
 */
#include "check_audio.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "hwc_tone.h"
#include "sdkconfig.h"

static const char *TAG = "check_audio";

#define I2C_PORT I2C_NUM_0
#define I2S_PORT I2S_NUM_0
#define AUDIO_FRAME_SAMPLES HWC_TONE_FRAME_SAMPLES

typedef struct {
    i2c_master_bus_handle_t i2c_bus;
    i2s_chan_handle_t tx;
    esp_codec_dev_handle_t codec;
    const audio_codec_ctrl_if_t *ctrl_if;
    const audio_codec_data_if_t *data_if;
    const audio_codec_if_t *codec_if;
    int16_t *dma_buf;
    bool pa_configured;
    bool i2s_enabled;
    bool codec_opened;
} audio_ctx_t;

static void release(audio_ctx_t *ctx)
{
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
    if (ctx->dma_buf != NULL) {
        heap_caps_free(ctx->dma_buf);
        ctx->dma_buf = NULL;
    }
    ctx->ctrl_if = NULL;
    ctx->data_if = NULL;
    ctx->codec_if = NULL;
}

static hwc_result_t fail(hwc_report_t *report, hwc_reason_t reason, const char *text)
{
    report->result = HWC_FAIL;
    report->reason = reason;
    snprintf(report->detail, sizeof(report->detail), "%s", text);
    return HWC_FAIL;
}

hwc_result_t audio_check_run(hwc_report_t *report)
{
    audio_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));

    i2c_master_bus_config_t i2c_config = {
        .i2c_port = I2C_PORT,
        .sda_io_num = board_pin_get(BOARD_PIN_I2C_SDA),
        .scl_io_num = board_pin_get(BOARD_PIN_I2C_SCL),
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .intr_priority = 0,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t err = i2c_new_master_bus(&i2c_config, &ctx.i2c_bus);
    if (err != ESP_OK) {
        return fail(report, HWC_REASON_CODEC_NOT_DETECTED, "I2C bus init failed");
    }

    err = i2c_master_probe(ctx.i2c_bus, board_es8311_i2c_addr(), 50);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ES8311 not found at 0x%02x: %s", board_es8311_i2c_addr(),
                 esp_err_to_name(err));
        release(&ctx);
        return fail(report, HWC_REASON_CODEC_NOT_DETECTED, "ES8311 not detected");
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
        release(&ctx);
        return fail(report, HWC_REASON_AMP_INIT_FAILED, "PA GPIO configuration failed");
    }
    ctx.pa_configured = true;
    gpio_set_level(pa_pin, 0);

    i2s_chan_config_t chan_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_PORT, I2S_ROLE_MASTER);
    chan_config.auto_clear = true;
    err = i2s_new_channel(&chan_config, &ctx.tx, NULL);
    if (err != ESP_OK) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "I2S channel allocation failed");
    }

    i2s_std_config_t std_config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(HWC_TONE_SAMPLE_RATE),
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
    err = i2s_channel_init_std_mode(ctx.tx, &std_config);
    if (err != ESP_OK) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "I2S init failed");
    }
    err = i2s_channel_enable(ctx.tx);
    if (err != ESP_OK) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "I2S enable failed");
    }
    ctx.i2s_enabled = true;

    audio_codec_i2c_cfg_t codec_i2c = {
        .port = I2C_PORT,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = ctx.i2c_bus,
        .clock_speed_hz = 100000,
    };
    ctx.ctrl_if = audio_codec_new_i2c_ctrl(&codec_i2c);
    if (ctx.ctrl_if == NULL) {
        release(&ctx);
        return fail(report, HWC_REASON_CODEC_NOT_DETECTED, "codec control interface failed");
    }

    audio_codec_i2s_cfg_t codec_i2s = {
        .port = I2S_PORT,
        .rx_handle = NULL,
        .tx_handle = ctx.tx,
        .clk_src = 0,
    };
    ctx.data_if = audio_codec_new_i2s_data(&codec_i2s);
    if (ctx.data_if == NULL) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "codec data interface failed");
    }

    es8311_codec_cfg_t es8311 = {
        .ctrl_if = ctx.ctrl_if,
        .gpio_if = NULL,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = -1, /* the PA is controlled directly by this check */
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .digital_mic = false,
        .invert_mclk = false,
        .invert_sclk = false,
        .hw_gain = {0},
        .mclk_div = 256,
    };
    ctx.codec_if = es8311_codec_new(&es8311);
    if (ctx.codec_if == NULL) {
        release(&ctx);
        return fail(report, HWC_REASON_CODEC_NOT_DETECTED, "ES8311 init failed");
    }

    esp_codec_dev_cfg_t dev_config = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = ctx.codec_if,
        .data_if = ctx.data_if,
    };
    ctx.codec = esp_codec_dev_new(&dev_config);
    if (ctx.codec == NULL) {
        release(&ctx);
        return fail(report, HWC_REASON_CODEC_NOT_DETECTED, "codec device creation failed");
    }

    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16,
        .channel = 2,
        .sample_rate = HWC_TONE_SAMPLE_RATE,
        .mclk_multiple = 256,
    };
    if (esp_codec_dev_open(ctx.codec, &fs) != ESP_CODEC_DEV_OK) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "codec open failed");
    }
    ctx.codec_opened = true;
    if (esp_codec_dev_set_out_vol(ctx.codec, CONFIG_HWC_AUDIO_VOLUME) != ESP_CODEC_DEV_OK) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "volume configuration failed");
    }
    ESP_LOGI(TAG, "playing test sound at volume %d", CONFIG_HWC_AUDIO_VOLUME);
    gpio_set_level(pa_pin, 1);

    ctx.dma_buf = heap_caps_aligned_alloc(128, AUDIO_FRAME_SAMPLES * 2 * sizeof(int16_t),
                                          MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (ctx.dma_buf == NULL) {
        release(&ctx);
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "DMA buffer allocation failed");
    }

    hwc_tone_init();
    for (;;) {
        int16_t mono[AUDIO_FRAME_SAMPLES];
        bool more = hwc_tone_next_frame(mono, AUDIO_FRAME_SAMPLES);
        for (size_t i = 0; i < AUDIO_FRAME_SAMPLES; i++) {
            ctx.dma_buf[i * 2] = mono[i];
            ctx.dma_buf[i * 2 + 1] = mono[i];
        }
        int written = esp_codec_dev_write(ctx.codec, ctx.dma_buf,
                                          (int)(AUDIO_FRAME_SAMPLES * 2 * sizeof(int16_t)));
        if (written != ESP_CODEC_DEV_OK) {
            release(&ctx);
            return fail(report, HWC_REASON_PLAYBACK_ERROR, "codec write failed");
        }
        if (!more) {
            break;
        }
    }

    release(&ctx);
    report->result = HWC_PLAYED;
    report->reason = HWC_REASON_NONE;
    snprintf(report->detail, sizeof(report->detail), "volume=%d confirm sound was heard",
             CONFIG_HWC_AUDIO_VOLUME);
    ESP_LOGI(TAG, "test sound finished; PA off");
    return HWC_PLAYED;
}
