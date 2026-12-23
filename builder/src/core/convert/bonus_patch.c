/* bonus_patch.c: the US cartridge with the bonus content in it, from the patch that brings it there: a BPS patch, on
 * its own or in a zip. */
#include "convert.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define PATCHED_CRC 0x5F2A451Du         /* FFVI SNES Advance 1.8.2, its Regular edition */
#define CHECKS 12                       /* bytes of the three checks that a patch ends with */
#define MOST_UNPACKED (16u << 20)       /* no patch for a cartridge is larger */

static uint32_t number_at(const uint8_t *data, int bytes)
{
    uint32_t value = 0;
    for (int i = 0; i < bytes; i++) {
        value |= (uint32_t)data[i] << 8 * i;
    }
    return value;
}

static uint32_t crc_of(const uint8_t *data, size_t size)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
        }
    }
    return ~crc;
}

/* ---- the patch ---- */

typedef struct Patch {
    const uint8_t *data;
    size_t at, end;                     /* where the checks begin */
    bool broken;
} Patch;

static uint64_t patch_number(Patch *patch)
{
    uint64_t value = 0, shift = 1;
    for (int i = 0; i < 8 && patch->at < patch->end; i++) {
        uint8_t byte = patch->data[patch->at++];
        value += (byte & 0x7F) * shift;
        if (byte & 0x80) {
            return value;
        }
        shift <<= 7;
        value += shift;
    }
    patch->broken = true;
    return 0;
}

static int64_t patch_step(Patch *patch)
{
    uint64_t value = patch_number(patch);
    return value & 1 ? -(int64_t)(value >> 1) : (int64_t)(value >> 1);
}

/* The patch's result: commands with a length each, for bytes that stay, new ones, or copies of either file. */
static uint8_t *patched(const uint8_t *source, const uint8_t *data, size_t size)
{
    enum { SOURCE_READ, TARGET_READ, SOURCE_COPY, TARGET_COPY };
    Patch patch = { .data = data, .at = 4, .end = size - CHECKS };
    if (patch_number(&patch) != CARTRIDGE_BYTES || patch_number(&patch) != PATCHED_BYTES) {
        return NULL;
    }
    uint64_t words = patch_number(&patch);      /* about the patch */
    uint8_t *out = malloc(PATCHED_BYTES);
    size_t done = 0;
    int64_t from_source = 0, from_target = 0;
    patch.broken |= !out || words > patch.end - patch.at;
    patch.at += patch.broken ? 0 : (size_t)words;
    while (!patch.broken && patch.at < patch.end) {
        uint64_t command = patch_number(&patch), length = (command >> 2) + 1;
        int64_t step = (command & 3) >= SOURCE_COPY ? patch_step(&patch) : 0;
        if (patch.broken || length > PATCHED_BYTES - done) {
            patch.broken = true;
            break;
        }
        switch (command & 3) {
        case SOURCE_READ:
            patch.broken = done + length > CARTRIDGE_BYTES;
            if (!patch.broken) {
                memcpy(out + done, source + done, (size_t)length);
            }
            break;
        case TARGET_READ:
            patch.broken = length > patch.end - patch.at;
            if (!patch.broken) {
                memcpy(out + done, data + patch.at, (size_t)length);
                patch.at += (size_t)length;
            }
            break;
        case SOURCE_COPY:
            from_source += step;
            patch.broken = from_source < 0 || from_source + (int64_t)length > CARTRIDGE_BYTES;
            if (!patch.broken) {
                memcpy(out + done, source + from_source, (size_t)length);
                from_source += (int64_t)length;
            }
            break;
        case TARGET_COPY:                       /* what is copied can be what was just written */
            from_target += step;
            patch.broken = from_target < 0 || from_target >= (int64_t)done;
            for (uint64_t i = 0; !patch.broken && i < length; i++) {
                out[done + i] = out[from_target++];
            }
            break;
        }
        done += (size_t)length;
    }
    if (patch.broken || done != PATCHED_BYTES || crc_of(out, PATCHED_BYTES) != PATCHED_CRC) {
        free(out);
        return NULL;
    }
    return out;
}

/* Whether it is the patch: it ends with checks of the source, of the result and of itself. */
static bool is_the_patch(const uint8_t *data, size_t size, uint32_t source_crc)
{
    return size > 4 + CHECKS && memcmp(data, "BPS1", 4) == 0 && number_at(data + size - 12, 4) == source_crc
        && number_at(data + size - 8, 4) == PATCHED_CRC;
}

/* ---- a file in a zip, unpacked (RFC 1951) ---- */

typedef struct Stream {
    const uint8_t *data;
    size_t size, at;
    uint32_t bits;
    int count;
    bool broken;
} Stream;

/* How many codes there are of each length, and what they stand for in their order. */
typedef struct Codes {
    uint16_t counts[16], symbols[288];
} Codes;

static int stream_bits(Stream *stream, int count)
{
    while (stream->count < count) {
        if (stream->at == stream->size) {
            stream->broken = true;
            return 0;
        }
        stream->bits |= (uint32_t)stream->data[stream->at++] << stream->count;
        stream->count += 8;
    }
    int value = (int)(stream->bits & ((1u << count) - 1));
    stream->bits >>= count;
    stream->count -= count;
    return value;
}

static void make_codes(Codes *codes, const uint8_t *lengths, int count)
{
    uint16_t places[16] = { 0 };
    memset(codes, 0, sizeof *codes);
    for (int n = 0; n < count; n++) {
        codes->counts[lengths[n]]++;
    }
    codes->counts[0] = 0;
    for (int length = 1; length < 16; length++) {
        places[length] = (uint16_t)(places[length - 1] + codes->counts[length - 1]);
    }
    for (int n = 0; n < count; n++) {
        if (lengths[n]) {
            codes->symbols[places[lengths[n]]++] = (uint16_t)n;
        }
    }
}

static int symbol(Stream *stream, const Codes *codes)
{
    int code = 0, first = 0, index = 0;
    for (int length = 1; length < 16 && !stream->broken; length++) {
        code |= stream_bits(stream, 1);
        int count = codes->counts[length];
        if (code - count < first) {
            return codes->symbols[index + code - first];
        }
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    stream->broken = true;
    return 0;
}

/* The codes that a block brings along, themselves written in codes. */
static void read_codes(Stream *stream, Codes *letters, Codes *distances)
{
    static const uint8_t ORDER[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    uint8_t lengths[286 + 32] = { 0 }, own[19] = { 0 };
    int letter_count = stream_bits(stream, 5) + 257, distance_count = stream_bits(stream, 5) + 1;
    int own_count = stream_bits(stream, 4) + 4, n = 0;
    Codes codes;
    for (int i = 0; i < own_count; i++) {
        own[ORDER[i]] = (uint8_t)stream_bits(stream, 3);
    }
    make_codes(&codes, own, 19);
    if (letter_count > 286) {
        stream->broken = true;
    }
    while (!stream->broken && n < letter_count + distance_count) {
        int what = symbol(stream, &codes), again = 1;
        uint8_t length = (uint8_t)what;
        if (what >= 16) {
            length = what == 16 && n > 0 ? lengths[n - 1] : 0;
            again = what == 16 ? 3 + stream_bits(stream, 2) : what == 17 ? 3 + stream_bits(stream, 3)
                                                                       : 11 + stream_bits(stream, 7);
        }
        for (; again > 0 && n < letter_count + distance_count; again--) {
            lengths[n++] = length;
        }
        stream->broken |= again > 0;
    }
    make_codes(letters, lengths, letter_count);
    make_codes(distances, lengths + letter_count, distance_count);
}

static void plain_codes(Codes *letters, Codes *distances)
{
    uint8_t lengths[288];
    for (int n = 0; n < 288; n++) {
        lengths[n] = n < 144 ? 8 : n < 256 ? 9 : n < 280 ? 7 : 8;
    }
    make_codes(letters, lengths, 288);
    memset(lengths, 5, 30);
    make_codes(distances, lengths, 30);
}

static bool inflate(const uint8_t *data, size_t size, uint8_t *out, size_t out_size)
{
    static const uint16_t LENGTHS[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67,
                                          83, 99, 115, 131, 163, 195, 227, 258 };
    static const uint8_t LENGTH_BITS[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5,
                                             5, 5, 5, 0 };
    static const uint16_t DISTANCES[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513,
                                            769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    Stream stream = { .data = data, .size = size };
    size_t done = 0;
    bool last = false;
    while (!last && !stream.broken) {
        last = stream_bits(&stream, 1);
        int kind = stream_bits(&stream, 2);
        if (kind == 0) {                        /* as it is */
            stream.bits = 0;
            stream.count = 0;
            size_t length = stream.at + 4 <= size ? number_at(data + stream.at, 2) : size;
            if (stream.at + 4 + length > size || length > out_size - done) {
                return false;
            }
            memcpy(out + done, data + stream.at + 4, length);
            stream.at += 4 + length;
            done += length;
            continue;
        }
        Codes letters, distances;
        if (kind == 1) {
            plain_codes(&letters, &distances);
        } else if (kind == 2) {
            read_codes(&stream, &letters, &distances);
        } else {
            return false;
        }
        while (!stream.broken) {
            int what = symbol(&stream, &letters);
            if (stream.broken || what == 256) {
                break;
            }
            if (what < 256) {
                if (done == out_size) {
                    return false;
                }
                out[done++] = (uint8_t)what;
                continue;
            }
            if (what - 257 >= 29) {
                return false;
            }
            size_t length = LENGTHS[what - 257] + (size_t)stream_bits(&stream, LENGTH_BITS[what - 257]);
            int far = symbol(&stream, &distances);
            if (stream.broken || far >= 30) {
                return false;
            }
            size_t distance = DISTANCES[far] + (size_t)stream_bits(&stream, far < 4 ? 0 : far / 2 - 1);
            if (distance > done || length > out_size - done) {
                return false;
            }
            for (; length > 0; length--, done++) {
                out[done] = out[done - distance];
            }
        }
    }
    return !stream.broken && done == out_size;
}

static bool is_named_bps(const uint8_t *name, size_t length)
{
    return length > 4 && (memcmp(name + length - 4, ".bps", 4) == 0 || memcmp(name + length - 4, ".BPS", 4) == 0);
}

/* The patch among a zip's files, by the list at its end. */
static uint8_t *patched_from_zip(const uint8_t *source, const uint8_t *zip, size_t size, uint32_t source_crc)
{
    enum { END_BYTES = 22, ENTRY_BYTES = 46, HEAD_BYTES = 30, STORED = 0, DEFLATED = 8 };
    size_t end = size - END_BYTES;
    while (memcmp(zip + end, "PK\5\6", 4) != 0) {
        if (end-- == 0 || size - end > END_BYTES + 0xFFFF) {
            return NULL;
        }
    }
    size_t at = number_at(zip + end + 16, 4);
    uint8_t *found = NULL;
    for (uint32_t left = number_at(zip + end + 10, 2); left > 0 && !found; left--) {
        if (at + ENTRY_BYTES > size || memcmp(zip + at, "PK\1\2", 4) != 0) {
            return NULL;
        }
        const uint8_t *entry = zip + at;
        size_t packed = number_at(entry + 20, 4), whole = number_at(entry + 24, 4), name = number_at(entry + 28, 2);
        size_t head = number_at(entry + 42, 4);
        uint32_t way = number_at(entry + 10, 2);
        at += ENTRY_BYTES + name + number_at(entry + 30, 2) + number_at(entry + 32, 2);
        if (at > size || !is_named_bps(entry + ENTRY_BYTES, name)) {
            continue;
        }
        if (whole <= 4 + CHECKS || whole > MOST_UNPACKED || (way != STORED && way != DEFLATED)
            || head + HEAD_BYTES > size) {
            continue;
        }
        size_t data = head + HEAD_BYTES + number_at(zip + head + 26, 2) + number_at(zip + head + 28, 2);
        if (data + packed > size || (way == STORED && packed != whole)) {
            continue;
        }
        uint8_t *file = malloc(whole);
        if (file && way == STORED) {
            memcpy(file, zip + data, whole);
        }
        if (file && (way == STORED || inflate(zip + data, packed, file, whole))
            && is_the_patch(file, whole, source_crc)) {
            found = patched(source, file, whole);
        }
        free(file);
    }
    return found;
}

uint8_t *bonus_cartridge(const uint8_t *english, const uint8_t *file, size_t size)
{
    uint32_t source_crc = crc_of(english, CARTRIDGE_BYTES);
    if (is_the_patch(file, size, source_crc)) {
        return patched(english, file, size);
    }
    if (size > 22 && memcmp(file, "PK\3\4", 4) == 0) {
        return patched_from_zip(english, file, size, source_crc);
    }
    return NULL;
}
