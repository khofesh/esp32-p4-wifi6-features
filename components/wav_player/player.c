/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Single-owner player task and a lower-priority file reader. The reader fills
 * a 256 KiB PSRAM stream buffer; the player copies 4 KiB blocks into an
 * internal DMA buffer and writes them to the codec.
 */
#include "wav_player.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "audio_out.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "sd_card.h"
#include "sdkconfig.h"
#include "wav_parse.h"

static const char *TAG = "wav_player";

#define PLAYER_STREAM_BYTES (256 * 1024)
#define PLAYER_DMA_BYTES 4096
#define PLAYER_READ_BYTES 4096
#define PLAYER_CMD_QUEUE_LEN 8
#define PLAYER_TASK_STACK 6144
#define PLAYER_TASK_PRIO 5
#define PLAYER_TASK_CORE 1
#define READER_TASK_STACK 6144
#define READER_TASK_PRIO 4
#define READER_TASK_CORE 1

typedef struct {
    wav_cmd_t cmd;
    TaskHandle_t caller;
    wav_cmd_result_t *result;
} player_msg_t;

typedef struct {
    player_state_t state;
    SemaphoreHandle_t state_mutex;
    QueueHandle_t cmd_queue;
    StreamBufferHandle_t stream;
    StaticStreamBuffer_t stream_struct;
    uint8_t *stream_storage;
    uint8_t *dma;
    uint8_t *read_buf;
    uint8_t *convert_buf;
    FILE *file;
    TaskHandle_t reader_task;
    SemaphoreHandle_t reader_exited;
    uint32_t reader_hwm;
    volatile bool reader_stop;
    volatile bool eof;
    volatile bool read_error;
    bool paused;
    bool codec_open;
    uint32_t rate;
    uint16_t file_channels;
    uint64_t bytes_written;
} player_ctx_t;

static player_ctx_t *s_player;

static const char *cmd_name(wav_cmd_type_t type)
{
    switch (type) {
    case WAV_CMD_PLAY:
        return "play";
    case WAV_CMD_PAUSE:
        return "pause";
    case WAV_CMD_RESUME:
        return "resume";
    case WAV_CMD_STOP:
        return "stop";
    case WAV_CMD_SET_VOLUME:
        return "volume";
    case WAV_CMD_SUSPEND:
        return "suspend";
    case WAV_CMD_RELEASE:
        return "release";
    default:
        return "unknown";
    }
}

static uint8_t clamp_volume(uint8_t volume)
{
    return volume > 100 ? 100 : volume;
}

uint8_t wav_player_default_volume(void)
{
    return clamp_volume((uint8_t)CONFIG_HWC_AUDIO_VOLUME);
}

static player_err_t apply_event(player_ctx_t *p, const player_event_t *event,
                                player_action_t *action)
{
    player_action_t local = {0};
    player_action_t *out = action != NULL ? action : &local;
    xSemaphoreTake(p->state_mutex, portMAX_DELAY);
    player_err_t err = player_state_apply(&p->state, event, out);
    xSemaphoreGive(p->state_mutex);
    return err;
}

static void set_position(player_ctx_t *p)
{
    if (p->rate == 0) {
        return;
    }
    uint32_t ms = (uint32_t)((p->bytes_written * 1000u) / (4ull * p->rate));
    xSemaphoreTake(p->state_mutex, portMAX_DELAY);
    p->state.position_ms = ms;
    xSemaphoreGive(p->state_mutex);
}

static void reader_task(void *arg)
{
    player_ctx_t *p = (player_ctx_t *)arg;
    size_t frame = (size_t)p->file_channels * 2u;
    size_t chunk = PLAYER_READ_BYTES - (PLAYER_READ_BYTES % frame);

    while (!p->reader_stop) {
        if (sd_card_lock(pdMS_TO_TICKS(500)) != ESP_OK) {
            p->read_error = true;
            break;
        }
        size_t n = fread(p->read_buf, 1, chunk, p->file);
        bool read_failed = ferror(p->file) != 0;
        sd_card_unlock();

        if (n == 0) {
            if (read_failed) {
                p->read_error = true;
            } else {
                p->eof = true;
            }
            break;
        }
        n -= n % frame;
        if (n == 0) {
            continue;
        }

        const uint8_t *src = p->read_buf;
        size_t out_len = n;
        if (p->file_channels == 1) {
            const int16_t *mono = (const int16_t *)p->read_buf;
            int16_t *stereo = (int16_t *)p->convert_buf;
            for (size_t i = 0; i < n / 2u; i++) {
                stereo[i * 2u] = mono[i];
                stereo[i * 2u + 1u] = mono[i];
            }
            src = p->convert_buf;
            out_len = n * 2u;
        }

        size_t sent_total = 0;
        while (sent_total < out_len && !p->reader_stop) {
            size_t sent = xStreamBufferSend(p->stream, src + sent_total, out_len - sent_total,
                                            pdMS_TO_TICKS(100));
            if (sent == 0 && p->reader_stop) {
                break;
            }
            sent_total += sent;
        }
    }

    p->reader_hwm = uxTaskGetStackHighWaterMark(NULL);
    xSemaphoreGive(p->reader_exited);
    vTaskDelete(NULL);
}

static void stop_playback(player_ctx_t *p, bool close_codec)
{
    p->reader_stop = true;
    if (p->reader_task != NULL) {
        if (xSemaphoreTake(p->reader_exited, pdMS_TO_TICKS(1500)) != pdTRUE) {
            ESP_LOGW(TAG, "reader did not stop in time");
        }
        ESP_LOGI(TAG, "stack_hwm task=reader bytes=%u", (unsigned)p->reader_hwm);
        p->reader_task = NULL;
    }
    ESP_LOGI(TAG, "stack_hwm task=player bytes=%u", (unsigned)uxTaskGetStackHighWaterMark(NULL));
    if (p->file != NULL) {
        fclose(p->file);
        p->file = NULL;
    }
    audio_out_pa(false);
    if (close_codec) {
        audio_out_close();
        p->codec_open = false;
    }
    xStreamBufferReset(p->stream);
    p->eof = false;
    p->read_error = false;
    p->paused = false;
    p->bytes_written = 0;
}

static esp_err_t start_reader(player_ctx_t *p)
{
    while (xSemaphoreTake(p->reader_exited, 0) == pdTRUE) {
    }
    p->reader_stop = false;
    p->eof = false;
    p->read_error = false;
    p->bytes_written = 0;
    BaseType_t created =
        xTaskCreatePinnedToCore(reader_task, "wav_reader", READER_TASK_STACK, p, READER_TASK_PRIO,
                                &p->reader_task, READER_TASK_CORE);
    if (created != pdPASS) {
        p->reader_task = NULL;
        ESP_LOGE(TAG, "reader task creation failed");
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

static player_err_t start_play(player_ctx_t *p, const char *path, uint8_t volume,
                               uint32_t *duration_ms, char *message, size_t message_len)
{
    message[0] = '\0';
    if (sd_card_ensure() != ESP_OK) {
        snprintf(message, message_len, "SD card not available");
        return PLAYER_ERR_SD_UNAVAILABLE;
    }

    char fs_path[PLAYER_PATH_MAX + 16];
    snprintf(fs_path, sizeof(fs_path), "%s%s", sd_card_mount_point(), path);
    struct stat st;
    if (stat(fs_path, &st) != 0) {
        snprintf(message, message_len, "File not found");
        return errno == ENOENT ? PLAYER_ERR_NOT_FOUND : PLAYER_ERR_SD_UNAVAILABLE;
    }
    if (S_ISDIR(st.st_mode)) {
        snprintf(message, message_len, "File not found");
        return PLAYER_ERR_NOT_FOUND;
    }
    uint64_t file_size = (uint64_t)st.st_size;

    FILE *file = fopen(fs_path, "rb");
    if (file == NULL) {
        snprintf(message, message_len, "File not found");
        return errno == ENOENT ? PLAYER_ERR_NOT_FOUND : PLAYER_ERR_SD_UNAVAILABLE;
    }

    uint8_t header[512];
    uint64_t offset = 0;
    wav_info_t info;
    memset(&info, 0, sizeof(info));
    wav_result_t wav = WAV_CORRUPT;
    for (int attempt = 0; attempt < 16; attempt++) {
        size_t n = fread(header, 1, sizeof(header), file);
        if (n == 0) {
            wav = WAV_CORRUPT;
            break;
        }
        uint64_t next = 0;
        wav = wav_parse(header, n, offset, file_size, &info, &next);
        if (wav != WAV_NEED_MORE) {
            break;
        }
        if (next <= offset || next >= file_size || fseek(file, (long)next, SEEK_SET) != 0) {
            wav = WAV_CORRUPT;
            break;
        }
        offset = next;
    }

    if (wav == WAV_UNSUPPORTED) {
        char desc[48];
        wav_format_desc(&info, desc, sizeof(desc));
        snprintf(message, message_len, "Unsupported format: %s", desc);
        fclose(file);
        return PLAYER_ERR_UNSUPPORTED_FORMAT;
    }
    if (wav != WAV_OK) {
        snprintf(message, message_len, "Not a valid WAV file");
        fclose(file);
        return PLAYER_ERR_CORRUPT_FILE;
    }
    if (fseek(file, (long)info.data_offset, SEEK_SET) != 0) {
        snprintf(message, message_len, "Not a valid WAV file");
        fclose(file);
        return PLAYER_ERR_CORRUPT_FILE;
    }

    if (audio_out_open(info.sample_rate, 2) != ESP_OK) {
        snprintf(message, message_len, "Speaker could not be started");
        fclose(file);
        return PLAYER_ERR_AUDIO_FAILED;
    }
    p->codec_open = true;
    if (audio_out_set_volume(volume) != ESP_OK) {
        snprintf(message, message_len, "Speaker could not be started");
        audio_out_close();
        p->codec_open = false;
        fclose(file);
        return PLAYER_ERR_AUDIO_FAILED;
    }

    p->file = file;
    p->rate = info.sample_rate;
    p->file_channels = info.channels;
    *duration_ms = info.duration_ms;
    audio_out_pa(true);
    return PLAYER_OK;
}

static void apply_and_log(player_ctx_t *p, wav_cmd_type_t type, const char *path, player_err_t err)
{
    ESP_LOGI(TAG, "cmd=%s file=\"%s\" result=%s", cmd_name(type), path != NULL ? path : "",
             player_err_token(err));
}

static void handle_command(player_ctx_t *p, const player_msg_t *msg)
{
    const wav_cmd_t *cmd = &msg->cmd;
    wav_cmd_result_t *res = msg->result;
    player_event_t event;
    memset(&event, 0, sizeof(event));
    player_err_t err = PLAYER_OK;
    char detail[PLAYER_MESSAGE_MAX] = "";
    const char *path = cmd->type == WAV_CMD_PLAY ? cmd->path : "";

    switch (cmd->type) {
    case WAV_CMD_PLAY: {
        if (p->state.selftest) {
            err = PLAYER_ERR_SELFTEST_RUNNING;
            break;
        }
        if (!player_path_valid(cmd->path)) {
            err = PLAYER_ERR_BAD_PATH;
            break;
        }
        if (p->state.state == PLAYER_STATE_PAUSED && strcmp(p->state.file, cmd->path) == 0) {
            event.type = PLAYER_EVENT_RESUME;
            err = apply_event(p, &event, NULL);
            if (err == PLAYER_OK) {
                p->paused = false;
                audio_out_pa(true);
            }
            break;
        }

        stop_playback(p, true);
        uint32_t duration_ms = 0;
        char message[PLAYER_MESSAGE_MAX];
        player_err_t played =
            start_play(p, cmd->path, cmd->volume != 0 ? cmd->volume : p->state.volume, &duration_ms,
                       message, sizeof(message));
        if (played != PLAYER_OK) {
            snprintf(detail, sizeof(detail), "%s", message);
        }
        event.type = PLAYER_EVENT_PLAY;
        event.path = cmd->path;
        event.duration_ms = duration_ms;
        event.error = played;
        event.error_message = message;
        err = apply_event(p, &event, NULL);
        if (played == PLAYER_OK && err == PLAYER_OK) {
            p->paused = false;
            if (start_reader(p) != ESP_OK) {
                player_event_t failed = {.type = PLAYER_EVENT_FAIL,
                                         .error = PLAYER_ERR_AUDIO_FAILED,
                                         .error_message = "Player task could not start"};
                apply_event(p, &failed, NULL);
                stop_playback(p, true);
                err = PLAYER_ERR_INTERNAL;
            }
        } else {
            if (played == PLAYER_OK) {
                err = played;
            }
            stop_playback(p, true);
        }
        break;
    }
    case WAV_CMD_PAUSE:
        event.type = PLAYER_EVENT_PAUSE;
        err = apply_event(p, &event, NULL);
        if (err == PLAYER_OK) {
            p->paused = true;
            audio_out_pa(false);
        }
        break;
    case WAV_CMD_RESUME:
        event.type = PLAYER_EVENT_RESUME;
        err = apply_event(p, &event, NULL);
        if (err == PLAYER_OK) {
            p->paused = false;
            audio_out_pa(true);
        }
        break;
    case WAV_CMD_STOP:
        event.type = PLAYER_EVENT_STOP;
        err = apply_event(p, &event, NULL);
        if (err == PLAYER_OK) {
            stop_playback(p, true);
        }
        break;
    case WAV_CMD_SET_VOLUME:
        if (cmd->volume > 100) {
            err = PLAYER_ERR_BAD_REQUEST;
            break;
        }
        event.type = PLAYER_EVENT_SET_VOLUME;
        event.volume = cmd->volume;
        err = apply_event(p, &event, NULL);
        if (err == PLAYER_OK && p->codec_open) {
            if (audio_out_set_volume(cmd->volume) != ESP_OK) {
                err = PLAYER_ERR_AUDIO_FAILED;
            }
        }
        break;
    case WAV_CMD_SUSPEND:
        stop_playback(p, true);
        event.type = PLAYER_EVENT_SELFTEST_START;
        err = apply_event(p, &event, NULL);
        break;
    case WAV_CMD_RELEASE:
        event.type = PLAYER_EVENT_SELFTEST_END;
        err = apply_event(p, &event, NULL);
        break;
    default:
        err = PLAYER_ERR_INTERNAL;
        break;
    }

    apply_and_log(p, cmd->type, path, err);
    res->error = err;
    if (err != PLAYER_OK) {
        snprintf(res->message, sizeof(res->message), "%s",
                 detail[0] != '\0' ? detail : player_err_token(err));
    } else {
        res->message[0] = '\0';
    }
    xSemaphoreTake(p->state_mutex, portMAX_DELAY);
    res->state = p->state;
    if (err != PLAYER_OK && res->state.error != err) {
        snprintf(res->message, sizeof(res->message), "%s", player_err_token(err));
    }
    xSemaphoreGive(p->state_mutex);
}

static void handle_read_failure(player_ctx_t *p)
{
    player_event_t event = {
        .type = PLAYER_EVENT_FAIL,
        .error = PLAYER_ERR_SD_UNAVAILABLE,
        .error_message = "SD card not available",
    };
    player_err_t err = apply_event(p, &event, NULL);
    if (err == PLAYER_OK) {
        ESP_LOGW(TAG, "playback stopped: %s", event.error_message);
        stop_playback(p, true);
    }
}

static void handle_end(player_ctx_t *p)
{
    player_event_t event = {.type = PLAYER_EVENT_END};
    if (apply_event(p, &event, NULL) == PLAYER_OK) {
        stop_playback(p, true);
    }
}

static void player_task(void *arg)
{
    player_ctx_t *p = (player_ctx_t *)arg;

    for (;;) {
        player_msg_t msg;
        if (xQueueReceive(p->cmd_queue, &msg, 0) == pdTRUE) {
            handle_command(p, &msg);
            if (msg.caller != NULL) {
                xTaskNotifyGive(msg.caller);
            }
        }

        if (p->state.state == PLAYER_STATE_PLAYING) {
            size_t got =
                xStreamBufferReceive(p->stream, p->dma, PLAYER_DMA_BYTES, pdMS_TO_TICKS(5));
            if (got >= 4) {
                got -= got % 4u;
                if (audio_out_write(p->dma, got) != ESP_OK) {
                    player_event_t event = {
                        .type = PLAYER_EVENT_FAIL,
                        .error = PLAYER_ERR_AUDIO_FAILED,
                        .error_message = "Speaker write failed",
                    };
                    if (apply_event(p, &event, NULL) == PLAYER_OK) {
                        stop_playback(p, true);
                    }
                } else {
                    p->bytes_written += got;
                    set_position(p);
                }
            }
            if (p->state.state == PLAYER_STATE_PLAYING && p->read_error) {
                handle_read_failure(p);
            } else if (p->state.state == PLAYER_STATE_PLAYING && p->eof &&
                       xStreamBufferBytesAvailable(p->stream) == 0) {
                handle_end(p);
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
}

esp_err_t wav_player_start(void)
{
    if (s_player != NULL) {
        return ESP_OK;
    }

    player_ctx_t *p = calloc(1, sizeof(*p));
    if (p == NULL) {
        return ESP_ERR_NO_MEM;
    }
    player_state_init(&p->state, wav_player_default_volume());

    p->state_mutex = xSemaphoreCreateMutex();
    p->reader_exited = xSemaphoreCreateBinary();
    p->cmd_queue = xQueueCreate(PLAYER_CMD_QUEUE_LEN, sizeof(player_msg_t));
    p->stream_storage = heap_caps_malloc(PLAYER_STREAM_BYTES, MALLOC_CAP_SPIRAM);
    p->dma = heap_caps_aligned_alloc(CONFIG_CACHE_L1_CACHE_LINE_SIZE, PLAYER_DMA_BYTES,
                                     MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    p->read_buf = heap_caps_malloc(PLAYER_READ_BYTES, MALLOC_CAP_SPIRAM);
    p->convert_buf = heap_caps_malloc(PLAYER_READ_BYTES * 2, MALLOC_CAP_SPIRAM);
    if (p->state_mutex == NULL || p->reader_exited == NULL || p->cmd_queue == NULL ||
        p->stream_storage == NULL || p->dma == NULL || p->read_buf == NULL ||
        p->convert_buf == NULL) {
        ESP_LOGE(TAG, "allocation failed");
        if (p->state_mutex != NULL) {
            vSemaphoreDelete(p->state_mutex);
        }
        if (p->reader_exited != NULL) {
            vSemaphoreDelete(p->reader_exited);
        }
        if (p->cmd_queue != NULL) {
            vQueueDelete(p->cmd_queue);
        }
        heap_caps_free(p->stream_storage);
        heap_caps_free(p->dma);
        heap_caps_free(p->read_buf);
        heap_caps_free(p->convert_buf);
        free(p);
        return ESP_ERR_NO_MEM;
    }
    p->stream = xStreamBufferCreateStatic(PLAYER_STREAM_BYTES, PLAYER_DMA_BYTES, p->stream_storage,
                                          &p->stream_struct);
    if (p->stream == NULL) {
        ESP_LOGE(TAG, "stream buffer creation failed");
        vSemaphoreDelete(p->state_mutex);
        vSemaphoreDelete(p->reader_exited);
        vQueueDelete(p->cmd_queue);
        heap_caps_free(p->stream_storage);
        heap_caps_free(p->dma);
        heap_caps_free(p->read_buf);
        heap_caps_free(p->convert_buf);
        free(p);
        return ESP_ERR_NO_MEM;
    }

    BaseType_t created = xTaskCreatePinnedToCore(player_task, "wav_player", PLAYER_TASK_STACK, p,
                                                 PLAYER_TASK_PRIO, NULL, PLAYER_TASK_CORE);
    if (created != pdPASS) {
        ESP_LOGE(TAG, "player task creation failed");
        vStreamBufferDelete(p->stream);
        vSemaphoreDelete(p->state_mutex);
        vSemaphoreDelete(p->reader_exited);
        vQueueDelete(p->cmd_queue);
        heap_caps_free(p->stream_storage);
        heap_caps_free(p->dma);
        heap_caps_free(p->read_buf);
        heap_caps_free(p->convert_buf);
        free(p);
        return ESP_ERR_NO_MEM;
    }

    s_player = p;
    ESP_LOGI(TAG, "player started: stream=%u B, stack=%u/%u prio=%u/%u core=%u",
             (unsigned)PLAYER_STREAM_BYTES, (unsigned)PLAYER_TASK_STACK,
             (unsigned)READER_TASK_STACK, (unsigned)PLAYER_TASK_PRIO, (unsigned)READER_TASK_PRIO,
             (unsigned)PLAYER_TASK_CORE);
    return ESP_OK;
}

esp_err_t wav_player_cmd(const wav_cmd_t *cmd, wav_cmd_result_t *res, TickType_t wait)
{
    if (s_player == NULL || cmd == NULL || res == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    memset(res, 0, sizeof(*res));
    player_msg_t msg = {
        .cmd = *cmd,
        .caller = xTaskGetCurrentTaskHandle(),
        .result = res,
    };
    ulTaskNotifyTake(pdTRUE, 0);
    if (xQueueSend(s_player->cmd_queue, &msg, wait) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    if (ulTaskNotifyTake(pdTRUE, wait) == 0) {
        res->error = PLAYER_ERR_INTERNAL;
        snprintf(res->message, sizeof(res->message), "Player did not answer");
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}

void wav_player_get_state(player_state_t *out)
{
    if (out == NULL) {
        return;
    }
    if (s_player == NULL) {
        player_state_init(out, wav_player_default_volume());
        return;
    }
    xSemaphoreTake(s_player->state_mutex, portMAX_DELAY);
    *out = s_player->state;
    xSemaphoreGive(s_player->state_mutex);
}

void wav_player_suspend(void)
{
    if (s_player == NULL) {
        return;
    }
    wav_cmd_t cmd = {.type = WAV_CMD_SUSPEND};
    wav_cmd_result_t res;
    wav_player_cmd(&cmd, &res, pdMS_TO_TICKS(2000));
}

void wav_player_release(void)
{
    if (s_player == NULL) {
        return;
    }
    wav_cmd_t cmd = {.type = WAV_CMD_RELEASE};
    wav_cmd_result_t res;
    wav_player_cmd(&cmd, &res, pdMS_TO_TICKS(2000));
}
