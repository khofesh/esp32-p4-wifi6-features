/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * ES8311 + I2S0 playback check built on the shared audio_out component.
 * Every path releases the PA and the codec before returning (FR-030, FR-033).
 */
#include "check_audio.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio_out.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "hwc_tone.h"
#include "sdkconfig.h"

static const char *TAG = "check_audio";

#define AUDIO_FRAME_SAMPLES HWC_TONE_FRAME_SAMPLES

static hwc_result_t fail(hwc_report_t *report, hwc_reason_t reason, const char *text)
{
    report->result = HWC_FAIL;
    report->reason = reason;
    snprintf(report->detail, sizeof(report->detail), "%s", text);
    return HWC_FAIL;
}

hwc_result_t audio_check_run(hwc_report_t *report)
{
    esp_err_t err = audio_out_open(HWC_TONE_SAMPLE_RATE, 2);
    if (err != ESP_OK) {
        hwc_reason_t reason = HWC_REASON_PLAYBACK_ERROR;
        switch (audio_out_last_failure()) {
        case AUDIO_OUT_FAILURE_CODEC:
            reason = HWC_REASON_CODEC_NOT_DETECTED;
            break;
        case AUDIO_OUT_FAILURE_AMP:
            reason = HWC_REASON_AMP_INIT_FAILED;
            break;
        case AUDIO_OUT_FAILURE_PLAYBACK:
        case AUDIO_OUT_FAILURE_NONE:
        default:
            reason = HWC_REASON_PLAYBACK_ERROR;
            break;
        }
        const char *detail = audio_out_last_error();
        return fail(report, reason, detail[0] != '\0' ? detail : "ES8311 not detected");
    }
    if (audio_out_set_volume(CONFIG_HWC_AUDIO_VOLUME) != ESP_OK) {
        audio_out_close();
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "volume configuration failed");
    }

    int16_t *dma_buf = heap_caps_aligned_alloc(128, AUDIO_FRAME_SAMPLES * 2 * sizeof(int16_t),
                                               MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (dma_buf == NULL) {
        audio_out_close();
        return fail(report, HWC_REASON_PLAYBACK_ERROR, "DMA buffer allocation failed");
    }

    ESP_LOGI(TAG, "playing test sound at volume %d", CONFIG_HWC_AUDIO_VOLUME);
    audio_out_pa(true);

    hwc_tone_init();
    for (;;) {
        int16_t mono[AUDIO_FRAME_SAMPLES];
        bool more = hwc_tone_next_frame(mono, AUDIO_FRAME_SAMPLES);
        for (size_t i = 0; i < AUDIO_FRAME_SAMPLES; i++) {
            dma_buf[i * 2] = mono[i];
            dma_buf[i * 2 + 1] = mono[i];
        }
        err = audio_out_write(dma_buf, AUDIO_FRAME_SAMPLES * 2 * sizeof(int16_t));
        if (err != ESP_OK) {
            heap_caps_free(dma_buf);
            audio_out_close();
            return fail(report, HWC_REASON_PLAYBACK_ERROR, "codec write failed");
        }
        if (!more) {
            break;
        }
    }

    heap_caps_free(dma_buf);
    audio_out_close();
    report->result = HWC_PLAYED;
    report->reason = HWC_REASON_NONE;
    snprintf(report->detail, sizeof(report->detail), "volume=%d confirm sound was heard",
             CONFIG_HWC_AUDIO_VOLUME);
    ESP_LOGI(TAG, "test sound finished; PA off");
    return HWC_PLAYED;
}
