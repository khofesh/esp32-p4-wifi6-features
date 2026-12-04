/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "wav_parse.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define TAG_RIFF 0x46464952u
#define TAG_WAVE 0x45564157u
#define TAG_FMT 0x20746d66u
#define TAG_DATA 0x61746164u

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool rate_supported(uint32_t rate)
{
    return rate == 8000 || rate == 16000 || rate == 22050 || rate == 32000 || rate == 44100 ||
           rate == 48000;
}

static const uint8_t s_pcm_guid_tail[14] = {0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x80,
                                            0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71};

static wav_result_t parse_fmt(const uint8_t *data, uint32_t size, wav_info_t *out)
{
    if (size < 16) {
        return WAV_CORRUPT;
    }

    uint16_t tag = rd16(data);
    uint16_t channels = rd16(data + 2);
    uint32_t rate = rd32(data + 4);
    uint16_t block_align = rd16(data + 12);
    uint16_t bits = rd16(data + 14);
    uint16_t original_tag = tag;

    if (tag == 0xFFFE) {
        if (size < 40) {
            return WAV_CORRUPT;
        }
        uint16_t sub_tag = rd16(data + 24);
        if (sub_tag != 1 || memcmp(data + 26, s_pcm_guid_tail, sizeof(s_pcm_guid_tail)) != 0) {
            out->format_tag = sub_tag;
            out->channels = channels;
            out->sample_rate = rate;
            out->bits_per_sample = bits;
            out->block_align = block_align;
            return WAV_UNSUPPORTED;
        }
        uint16_t valid_bits = rd16(data + 18);
        if (valid_bits != 0 && valid_bits != bits) {
            bits = valid_bits;
        }
        tag = sub_tag;
    }

    out->format_tag = original_tag;
    out->channels = channels;
    out->sample_rate = rate;
    out->bits_per_sample = bits;
    out->block_align = block_align != 0 ? block_align : (uint16_t)(channels * 2);

    if (tag != 1 || (channels != 1 && channels != 2) || bits != 16 || !rate_supported(rate)) {
        return WAV_UNSUPPORTED;
    }
    return WAV_OK;
}

wav_result_t wav_parse(const uint8_t *buf, size_t len, uint64_t buf_offset, uint64_t file_size,
                       wav_info_t *out, uint64_t *next_offset)
{
    if (buf == NULL || out == NULL || next_offset == NULL) {
        return WAV_CORRUPT;
    }
    uint64_t base = buf_offset;
    uint64_t buf_end = buf_offset + len;
    uint64_t pos;

    if (buf_offset == 0) {
        if (len < 12 || rd32(buf) != TAG_RIFF || rd32(buf + 8) != TAG_WAVE) {
            return WAV_CORRUPT;
        }
        if (file_size < 12) {
            return WAV_CORRUPT;
        }
        pos = 12;
    } else {
        pos = buf_offset;
    }

    for (;;) {
        if (pos + 8 > file_size) {
            return WAV_CORRUPT;
        }
        if (pos + 8 > buf_end) {
            *next_offset = pos;
            return WAV_NEED_MORE;
        }

        const uint8_t *hdr = buf + (size_t)(pos - base);
        uint32_t id = rd32(hdr);
        uint32_t size = rd32(hdr + 4);
        uint64_t data_offset = pos + 8;
        uint64_t chunk_end = data_offset + size;
        if (chunk_end < data_offset) {
            return WAV_CORRUPT;
        }
        uint64_t padded_end = chunk_end + (size & 1u);
        if (padded_end < chunk_end) {
            return WAV_CORRUPT;
        }

        if (id == TAG_FMT) {
            if (size < 16 || size > 504) {
                return WAV_CORRUPT;
            }
            if (data_offset + size > file_size || padded_end > file_size) {
                return WAV_CORRUPT;
            }
            if (data_offset + size > buf_end) {
                *next_offset = pos;
                return WAV_NEED_MORE;
            }
            wav_result_t result = parse_fmt(buf + (size_t)(data_offset - base), size, out);
            if (result != WAV_OK) {
                return result;
            }
            pos = padded_end;
            continue;
        }

        if (id == TAG_DATA) {
            if (out->format_tag == 0 || out->sample_rate == 0 || out->channels == 0) {
                return WAV_CORRUPT;
            }
            uint64_t declared = size;
            if (declared > file_size - data_offset) {
                declared = file_size - data_offset;
            }
            uint64_t frame = (uint64_t)out->channels * 2u;
            declared -= declared % frame;
            out->data_offset = data_offset;
            out->data_bytes = declared;
            out->duration_ms =
                (uint32_t)((declared * 1000u) / ((uint64_t)out->sample_rate * frame));
            return WAV_OK;
        }

        if (padded_end > file_size) {
            return WAV_CORRUPT;
        }
        if (padded_end > buf_end) {
            *next_offset = padded_end;
            return WAV_NEED_MORE;
        }
        pos = padded_end;
    }
}

void wav_format_desc(const wav_info_t *info, char *out, size_t len)
{
    if (out == NULL || len == 0) {
        return;
    }
    if (info == NULL) {
        snprintf(out, len, "unknown");
        return;
    }
    uint32_t rate = info->sample_rate;
    if (rate % 1000u == 0) {
        snprintf(out, len, "%u-bit / %u kHz", (unsigned)info->bits_per_sample,
                 (unsigned)(rate / 1000u));
    } else if (rate % 100u == 0) {
        snprintf(out, len, "%u-bit / %.1f kHz", (unsigned)info->bits_per_sample,
                 (double)rate / 1000.0);
    } else {
        snprintf(out, len, "%u-bit / %.2f kHz", (unsigned)info->bits_per_sample,
                 (double)rate / 1000.0);
    }
}
