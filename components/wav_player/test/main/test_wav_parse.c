/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <stdint.h>
#include <string.h>

#include "unity.h"
#include "wav_parse.h"

#define BUFFER_MAX 4096

typedef struct {
    uint8_t data[BUFFER_MAX];
    size_t len;
} wav_buffer_t;

static void put16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value & 0xff);
    p[1] = (uint8_t)(value >> 8);
}

static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value & 0xff);
    p[1] = (uint8_t)((value >> 8) & 0xff);
    p[2] = (uint8_t)((value >> 16) & 0xff);
    p[3] = (uint8_t)((value >> 24) & 0xff);
}

static size_t append_chunk_header(uint8_t *b, size_t pos, const char *id, uint32_t size)
{
    memcpy(b + pos, id, 4);
    put32(b + pos + 4, size);
    return pos + 8;
}

static size_t append_list_chunk(uint8_t *b, size_t pos, uint32_t size)
{
    pos = append_chunk_header(b, pos, "LIST", size);
    memset(b + pos, 0, size + (size & 1u));
    return pos + size + (size & 1u);
}

static size_t build_wav(wav_buffer_t *wav, uint16_t tag, uint16_t channels, uint32_t rate,
                        uint16_t bits, uint32_t data_bytes, uint32_t declared_data, bool extensible,
                        uint32_t list_before_fmt)
{
    uint8_t *b = wav->data;
    uint16_t block_align = (uint16_t)(channels * (bits / 8u));
    size_t pos = 0;
    memcpy(b + pos, "RIFF", 4);
    put32(b + pos + 4, 0);
    memcpy(b + pos + 8, "WAVE", 4);
    pos += 12;

    if (list_before_fmt > 0) {
        pos = append_list_chunk(b, pos, list_before_fmt);
    }

    uint32_t fmt_size = extensible ? 40u : 16u;
    pos = append_chunk_header(b, pos, "fmt ", fmt_size);
    put16(b + pos, tag);
    put16(b + pos + 2, channels);
    put32(b + pos + 4, rate);
    put32(b + pos + 8, rate * block_align);
    put16(b + pos + 12, block_align);
    put16(b + pos + 14, bits);
    if (extensible) {
        put16(b + pos + 16, 22);
        put16(b + pos + 18, bits);
        put32(b + pos + 20, 0);
        put16(b + pos + 24, 1);
        const uint8_t guid_tail[14] = {0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x80,
                                       0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71};
        memcpy(b + pos + 26, guid_tail, sizeof(guid_tail));
    }
    pos += fmt_size;

    pos = append_chunk_header(b, pos, "data", declared_data);
    if (data_bytes > BUFFER_MAX - pos) {
        data_bytes = BUFFER_MAX - (uint32_t)pos;
    }
    memset(b + pos, 0x5a, data_bytes);
    pos += data_bytes;
    put32(b + 4, (uint32_t)(pos - 8));
    wav->len = pos;
    return pos;
}

static wav_info_t parse_ok(const wav_buffer_t *wav, uint64_t *next)
{
    wav_info_t info;
    memset(&info, 0, sizeof(info));
    uint64_t offset = 0;
    wav_result_t result = wav_parse(wav->data, wav->len, 0, wav->len, &info, &offset);
    TEST_ASSERT_EQUAL_INT(WAV_OK, result);
    if (next != NULL) {
        *next = offset;
    }
    return info;
}

TEST_CASE("PCM 16-bit mono and stereo accepted at every supported rate", "[wav]")
{
    const uint32_t rates[] = {8000, 16000, 22050, 32000, 44100, 48000};
    for (size_t r = 0; r < sizeof(rates) / sizeof(rates[0]); r++) {
        for (uint16_t channels = 1; channels <= 2; channels++) {
            wav_buffer_t wav;
            uint16_t block = (uint16_t)(channels * 2);
            uint32_t frames = 1000;
            build_wav(&wav, 1, channels, rates[r], 16, frames * block, frames * block, false, 0);
            wav_info_t info = parse_ok(&wav, NULL);
            TEST_ASSERT_EQUAL_UINT16(1, info.format_tag);
            TEST_ASSERT_EQUAL_UINT16(channels, info.channels);
            TEST_ASSERT_EQUAL_UINT32(rates[r], info.sample_rate);
            TEST_ASSERT_EQUAL_UINT16(16, info.bits_per_sample);
            TEST_ASSERT_EQUAL_UINT64(frames * block, info.data_bytes);
            TEST_ASSERT_EQUAL_UINT64(44, info.data_offset);
            TEST_ASSERT_EQUAL_UINT32((uint32_t)(frames * 1000ull / rates[r]), info.duration_ms);
        }
    }
}

TEST_CASE("WAVE_FORMAT_EXTENSIBLE with PCM subformat is accepted", "[wav]")
{
    wav_buffer_t wav;
    build_wav(&wav, 0xFFFE, 2, 48000, 16, 4000, 4000, true, 0);
    wav_info_t info = parse_ok(&wav, NULL);
    TEST_ASSERT_EQUAL_UINT16(0xFFFE, info.format_tag);
    TEST_ASSERT_EQUAL_UINT16(2, info.channels);
    TEST_ASSERT_EQUAL_UINT32(48000, info.sample_rate);
    TEST_ASSERT_EQUAL_UINT64(68, info.data_offset);
    TEST_ASSERT_EQUAL_UINT64(4000, info.data_bytes);
}

TEST_CASE("unsupported formats are reported with their actual fields", "[wav]")
{
    struct {
        uint16_t tag;
        uint16_t channels;
        uint32_t rate;
        uint16_t bits;
    } cases[] = {
        {1, 1, 48000, 24}, {1, 1, 96000, 16}, {3, 1, 48000, 32},
        {2, 1, 48000, 16}, {1, 3, 48000, 16},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wav_buffer_t wav;
        uint16_t block = (uint16_t)(cases[i].channels * (cases[i].bits / 8u));
        build_wav(&wav, cases[i].tag, cases[i].channels, cases[i].rate, cases[i].bits, 100 * block,
                  100 * block, false, 0);
        wav_info_t info;
        memset(&info, 0, sizeof(info));
        uint64_t next = 0;
        wav_result_t result = wav_parse(wav.data, wav.len, 0, wav.len, &info, &next);
        TEST_ASSERT_EQUAL_INT(WAV_UNSUPPORTED, result);
        TEST_ASSERT_EQUAL_UINT16(cases[i].bits, info.bits_per_sample);
        TEST_ASSERT_EQUAL_UINT32(cases[i].rate, info.sample_rate);
    }
}

TEST_CASE("missing or broken structural chunks are corrupt", "[wav]")
{
    uint8_t buffer[64];
    memset(buffer, 0, sizeof(buffer));
    wav_info_t info;
    memset(&info, 0, sizeof(info));
    uint64_t next = 0;

    memcpy(buffer, "NOPE", 4);
    TEST_ASSERT_EQUAL_INT(WAV_CORRUPT,
                          wav_parse(buffer, sizeof(buffer), 0, sizeof(buffer), &info, &next));

    memcpy(buffer, "RIFF", 4);
    put32(buffer + 4, 56);
    memcpy(buffer + 8, "WAVE", 4);
    TEST_ASSERT_EQUAL_INT(WAV_CORRUPT, wav_parse(buffer, 12, 0, 12, &info, &next));

    wav_buffer_t wav;
    size_t pos = 0;
    memcpy(wav.data, "RIFF", 4);
    put32(wav.data + 4, 0);
    memcpy(wav.data + 8, "WAVE", 4);
    pos = 12;
    pos = append_chunk_header(wav.data, pos, "data", 100);
    memset(wav.data + pos, 0, 100);
    pos += 100;
    put32(wav.data + 4, (uint32_t)(pos - 8));
    wav.len = pos;
    memset(&info, 0, sizeof(info));
    TEST_ASSERT_EQUAL_INT(WAV_CORRUPT, wav_parse(wav.data, wav.len, 0, wav.len, &info, &next));

    pos = 0;
    memcpy(wav.data, "RIFF", 4);
    put32(wav.data + 4, 0);
    memcpy(wav.data + 8, "WAVE", 4);
    pos = 12;
    pos = append_chunk_header(wav.data, pos, "fmt ", 16);
    put16(wav.data + pos, 1);
    put16(wav.data + pos + 2, 1);
    put32(wav.data + pos + 4, 48000);
    put32(wav.data + pos + 8, 96000);
    put16(wav.data + pos + 12, 2);
    put16(wav.data + pos + 14, 16);
    pos += 16;
    put32(wav.data + 4, (uint32_t)(pos - 8));
    wav.len = pos;
    memset(&info, 0, sizeof(info));
    TEST_ASSERT_EQUAL_INT(WAV_CORRUPT, wav_parse(wav.data, wav.len, 0, wav.len, &info, &next));
}

TEST_CASE("unknown chunks are skipped including odd-size padding", "[wav]")
{
    wav_buffer_t wav;
    uint8_t *b = wav.data;
    size_t pos = 0;
    memcpy(b, "RIFF", 4);
    put32(b + 4, 0);
    memcpy(b + 8, "WAVE", 4);
    pos = 12;
    pos = append_list_chunk(b, pos, 3);
    pos = append_chunk_header(b, pos, "JUNK", 5);
    memset(b + pos, 0, 5 + 1);
    pos += 6;
    pos = append_chunk_header(b, pos, "fmt ", 16);
    put16(b + pos, 1);
    put16(b + pos + 2, 1);
    put32(b + pos + 4, 44100);
    put32(b + pos + 8, 88200);
    put16(b + pos + 12, 2);
    put16(b + pos + 14, 16);
    pos += 16;
    pos = append_chunk_header(b, pos, "data", 400);
    memset(b + pos, 0x7f, 400);
    pos += 400;
    put32(b + 4, (uint32_t)(pos - 8));
    wav.len = pos;

    wav_info_t info = parse_ok(&wav, NULL);
    TEST_ASSERT_EQUAL_UINT64(400, info.data_bytes);
    TEST_ASSERT_EQUAL_UINT32(44100, info.sample_rate);
}

TEST_CASE("data length is clamped to the file and rounded to whole frames", "[wav]")
{
    wav_buffer_t wav;
    build_wav(&wav, 1, 2, 48000, 16, 101, 1000, false, 0);
    wav_info_t info = parse_ok(&wav, NULL);
    TEST_ASSERT_EQUAL_UINT64(100, info.data_bytes);
    TEST_ASSERT_EQUAL_UINT32(100 / 4 * 1000 / 48000, info.duration_ms);

    build_wav(&wav, 1, 1, 8000, 16, 101, 1000, false, 0);
    info = parse_ok(&wav, NULL);
    TEST_ASSERT_EQUAL_UINT64(100, info.data_bytes);
}

TEST_CASE("a large LIST before fmt asks for the next chunk offset", "[wav]")
{
    uint8_t header[512];
    memset(header, 0, sizeof(header));
    memcpy(header, "RIFF", 4);
    put32(header + 4, 0);
    memcpy(header + 8, "WAVE", 4);
    uint32_t list_size = 65536;
    append_chunk_header(header, 12, "LIST", list_size);
    uint64_t file_size = 12 + 8 + list_size + 8 + 16 + 8 + 1000;
    wav_info_t info;
    memset(&info, 0, sizeof(info));
    uint64_t next = 0;
    wav_result_t result = wav_parse(header, sizeof(header), 0, file_size, &info, &next);
    TEST_ASSERT_EQUAL_INT(WAV_NEED_MORE, result);
    TEST_ASSERT_EQUAL_UINT64(12 + 8 + list_size, next);
}

TEST_CASE("format description uses the actual bit depth and rate", "[wav]")
{
    wav_info_t info = {.bits_per_sample = 24, .sample_rate = 96000};
    char text[48];
    wav_format_desc(&info, text, sizeof(text));
    TEST_ASSERT_EQUAL_STRING("24-bit / 96 kHz", text);

    info.bits_per_sample = 16;
    info.sample_rate = 22050;
    wav_format_desc(&info, text, sizeof(text));
    TEST_ASSERT_EQUAL_STRING("16-bit / 22.05 kHz", text);
}
