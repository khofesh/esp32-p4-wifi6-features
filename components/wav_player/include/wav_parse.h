/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Pure RIFF/WAVE header parser. Accepts 16-bit PCM and WAVE_FORMAT_EXTENSIBLE
 * with a PCM subformat, at 8/16/22.05/32/44.1/48 kHz.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WAV_OK = 0,
    WAV_UNSUPPORTED,
    WAV_CORRUPT,
    WAV_NEED_MORE,
} wav_result_t;

typedef struct {
    uint16_t format_tag;
    uint16_t channels;
    uint32_t sample_rate;
    uint16_t bits_per_sample;
    uint16_t block_align;
    uint64_t data_offset;
    uint64_t data_bytes;
    uint32_t duration_ms;
} wav_info_t;

/**
 * @brief Walk RIFF chunks in a buffer that starts at `buf_offset` in the file.
 *
 * On WAV_NEED_MORE, `*next_offset` is the file offset of the next chunk header
 * to read, so the caller can seek past large chunks it does not need.
 *
 * @param[in] buf Buffer contents (may start mid-file).
 * @param[in] len Valid bytes in `buf`.
 * @param[in] buf_offset File offset of `buf[0]`.
 * @param[in] file_size Total file size.
 * @param[out] out Last parsed header fields.
 * @param[out] next_offset Next file offset to read (WAV_NEED_MORE only).
 */
wav_result_t wav_parse(const uint8_t *buf, size_t len, uint64_t buf_offset, uint64_t file_size,
                       wav_info_t *out, uint64_t *next_offset);

/** Human-readable description, e.g. "24-bit / 96 kHz". */
void wav_format_desc(const wav_info_t *info, char *out, size_t len);

#ifdef __cplusplus
}
#endif
