/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * SD card check: detect, mount, write -> rename -> read -> verify -> delete,
 * unmount. Never formats unless explicitly configured, never aborts.
 */
#include "check_storage.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "sd_card.h"
#include "sd_protocol_defs.h"
#include "sdmmc_cmd.h"
#include "storage_errmap.h"

static const char *TAG = "check_storage";

#define TEST_FILE "hwc_test.txt"
#define RENAMED_FILE "hwc_test.ren"
#define TEST_SIZE 512
#define DMA_ALIGNMENT 128

static uint32_t s_write_counter;

static hwc_result_t fail(hwc_report_t *report, hwc_reason_t reason, const char *text)
{
    report->result = HWC_FAIL;
    report->reason = reason;
    snprintf(report->detail, sizeof(report->detail), "%s", text);
    return HWC_FAIL;
}

static void fill_pattern(uint8_t *buffer, uint32_t counter)
{
    for (size_t i = 0; i < TEST_SIZE; i++) {
        buffer[i] = (uint8_t)((i * 31u) ^ (counter * 7u) ^ 0xA5u);
    }
}

static void format_card_detail(char *out, size_t out_len, const sdmmc_card_t *card)
{
    uint64_t bytes = (uint64_t)card->csd.capacity * (uint64_t)card->csd.sector_size;
    double gib = (double)bytes / (1024.0 * 1024.0 * 1024.0);
    const char *type;
    if (card->is_mmc) {
        type = "MMC";
    } else if ((card->ocr & SD_OCR_SDHC_CAP) != 0) {
        type = bytes > (64ULL * 1024ULL * 1024ULL * 1024ULL) ? "SDXC" : "SDHC";
    } else {
        type = "SDSC";
    }
    snprintf(out, out_len, "SD %s %s %.1fGB %dMHz %u-bit", type, card->cid.name, gib,
             card->real_freq_khz / 1000, (unsigned)(1U << card->log_bus_width));
}

hwc_result_t storage_check_run(hwc_report_t *report)
{
    uint8_t *dma_buffer = NULL;
    FILE *file = NULL;
    hwc_result_t result = HWC_FAIL;
    hwc_reason_t reason = HWC_REASON_NO_CARD;
    char test_file[32];
    char renamed_file[32];

    esp_err_t err = sd_card_ensure();
    if (err != ESP_OK) {
        reason = storage_map_mount_error(err);
        ESP_LOGE(TAG, "mount failed (%s): %s", esp_err_to_name(err), hwc_reason_token(reason));
        const char *detail = sd_card_last_error();
        fail(report, reason,
             detail[0] != '\0'
                 ? detail
                 : (reason == HWC_REASON_NO_CARD ? "no card detected"
                                                 : "mount failed / unsupported filesystem"));
        goto cleanup;
    }

    sdmmc_card_t *card = sd_card_handle();
    if (card == NULL) {
        fail(report, HWC_REASON_MOUNT_FAILED, "mount failed / unsupported filesystem");
        goto cleanup;
    }

    char card_detail[HWC_DETAIL_MAX];
    format_card_detail(card_detail, sizeof(card_detail), card);

    snprintf(test_file, sizeof(test_file), "%s/%s", sd_card_mount_point(), TEST_FILE);
    snprintf(renamed_file, sizeof(renamed_file), "%s/%s", sd_card_mount_point(), RENAMED_FILE);

    uint8_t expected[TEST_SIZE];
    fill_pattern(expected, s_write_counter++);

    dma_buffer =
        heap_caps_aligned_alloc(DMA_ALIGNMENT, TEST_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (dma_buffer == NULL) {
        fail(report, HWC_REASON_WRITE_FAILED, "DMA buffer allocation failed");
        goto cleanup;
    }
    memcpy(dma_buffer, expected, TEST_SIZE);

    unlink(renamed_file);
    errno = 0;
    file = fopen(test_file, "wb");
    if (file == NULL) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "opening test file for write failed");
        goto cleanup;
    }
    size_t written = fwrite(dma_buffer, 1, TEST_SIZE, file);
    if (written != TEST_SIZE || fflush(file) != 0) {
        int saved_errno = errno;
        reason = storage_map_file_errno(saved_errno, true);
        fclose(file);
        file = NULL;
        fail(report, reason, "writing test file failed");
        goto cleanup;
    }
    fclose(file);
    file = NULL;

    if (rename(test_file, renamed_file) != 0) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "renaming test file failed");
        goto cleanup;
    }

    memset(dma_buffer, 0, TEST_SIZE);
    errno = 0;
    file = fopen(renamed_file, "rb");
    if (file == NULL) {
        reason = storage_map_file_errno(errno, false);
        fail(report, reason, "opening test file for read failed");
        goto cleanup;
    }
    size_t read_back = fread(dma_buffer, 1, TEST_SIZE, file);
    fclose(file);
    file = NULL;
    if (read_back != TEST_SIZE) {
        fail(report, HWC_REASON_READ_FAILED, "short read");
        goto cleanup;
    }
    if (memcmp(expected, dma_buffer, TEST_SIZE) != 0) {
        fail(report, HWC_REASON_DATA_MISMATCH, "read-back data differs");
        goto cleanup;
    }

    if (unlink(renamed_file) != 0) {
        reason = storage_map_file_errno(errno, true);
        fail(report, reason, "deleting test file failed");
        goto cleanup;
    }

    result = HWC_PASS;
    reason = HWC_REASON_NONE;
    snprintf(report->detail, sizeof(report->detail), "%s", card_detail);
    ESP_LOGI(TAG, "storage check passed: %s", card_detail);

cleanup:
    if (file != NULL) {
        fclose(file);
    }
    if (dma_buffer != NULL) {
        heap_caps_free(dma_buffer);
    }
    if (sd_card_is_mounted()) {
        esp_err_t unmount_err = sd_card_unmount();
        if (unmount_err != ESP_OK) {
            ESP_LOGW(TAG, "unmount failed: %s", esp_err_to_name(unmount_err));
        }
    }

    if (result == HWC_PASS) {
        report->result = HWC_PASS;
        report->reason = HWC_REASON_NONE;
    }
    // Failure paths already set result/reason/detail through fail().
    return report->result;
}
