/* convert_sound.c: songs, effects and small sounds as events, and the instruments as 16-bit sound (the game's
 * src/data/sound_tables.h). */
#include "bonus_parts.h"

/* The kinds of an event, in the order of the game's SoundEventKind. */
typedef enum Kind {
    NOTE, TIE, REST, END, VOLUME, VOLUME_FADE, PAN, PAN_FADE, SLIDE, VIBRATO, VIBRATO_OFF, TREMOLO, TREMOLO_OFF,
    PAN_LOOP, PAN_LOOP_OFF, NOISE_RATE, NOISE, PITCH_MOD, ECHO, OCTAVE, OCTAVE_STEP, TRANSPOSE, TRANSPOSE_STEP, DETUNE,
    INSTRUMENT, ATTACK, DECAY, SUSTAIN_LEVEL, SUSTAIN_RATE, ENVELOPE_RESET, LOOP_START, LOOP_END, SLUR_ON, SLUR_OFF,
    ROLL_ON, ROLL_OFF, LENGTH, EFFECT_TRACK, TEMPO, TEMPO_FADE, ECHO_VOLUME, ECHO_VOLUME_FADE, SONG_VOLUME,
    JUMP_ON_PASS, JUMP, ECHO_FEEDBACK, ECHO_FILTER, MARK_RAISE, MARK_CLEAR, OWN_VOLUME, JUMP_IF_ARMED
} Kind;

#define EVENT_BYTES 12          /* SoundEvent */
#define SONG_BYTES 68           /* SoundSong */
#define INSTRUMENT_BYTES 20     /* SoundInstrument */
#define NO_TRACK 0xFFFFFFFFu

#define LENGTHS 14              /* a note's byte is its semitone times this and its length */
#define FIRST_TIE 0xA8
#define FIRST_REST 0xB6
#define FIRST_COMMAND 0xC4

/* A command's kind and what its bytes are: t ticks, v value, r rate, L the depth and shape of a vibrato or tremolo, a
 * a place in the song (two bytes), e an effect whose first or second track goes on. A digit is the value itself, - the
 * value 0xFF. */
typedef struct Command {
    Kind kind;
    const char *layout;         /* NULL: there is no such command */
} Command;

static const Command COMMANDS[0x100] = {
    [0xC4] = { VOLUME, "v" },          [0xC5] = { VOLUME_FADE, "tv" },    [0xC6] = { PAN, "v" },
    [0xC7] = { PAN_FADE, "tv" },       [0xC8] = { SLIDE, "tv" },          [0xC9] = { VIBRATO, "trL" },
    [0xCA] = { VIBRATO_OFF, "" },      [0xCB] = { TREMOLO, "trL" },       [0xCC] = { TREMOLO_OFF, "" },
    [0xCD] = { PAN_LOOP, "tv" },       [0xCE] = { PAN_LOOP_OFF, "" },     [0xCF] = { NOISE_RATE, "v" },
    [0xD0] = { NOISE, "1" },           [0xD1] = { NOISE, "0" },           [0xD2] = { PITCH_MOD, "1" },
    [0xD3] = { PITCH_MOD, "0" },       [0xD4] = { ECHO, "1" },            [0xD5] = { ECHO, "0" },
    [0xD6] = { OCTAVE, "v" },          [0xD7] = { OCTAVE_STEP, "1" },     [0xD8] = { OCTAVE_STEP, "-" },
    [0xD9] = { TRANSPOSE, "v" },       [0xDA] = { TRANSPOSE_STEP, "v" },  [0xDB] = { DETUNE, "v" },
    [0xDC] = { INSTRUMENT, "v" },      [0xDD] = { ATTACK, "v" },          [0xDE] = { DECAY, "v" },
    [0xDF] = { SUSTAIN_LEVEL, "v" },   [0xE0] = { SUSTAIN_RATE, "v" },    [0xE1] = { ENVELOPE_RESET, "" },
    [0xE2] = { LOOP_START, "v" },      [0xE3] = { LOOP_END, "" },         [0xE4] = { SLUR_ON, "" },
    [0xE5] = { SLUR_OFF, "" },         [0xE6] = { ROLL_ON, "" },          [0xE7] = { ROLL_OFF, "" },
    [0xE8] = { LENGTH, "t" },          [0xE9] = { EFFECT_TRACK, "e" },    [0xEA] = { EFFECT_TRACK, "e" },
    [0xEB] = { END, "" },              [0xF0] = { TEMPO, "v" },           [0xF1] = { TEMPO_FADE, "tv" },
    [0xF2] = { ECHO_VOLUME, "v" },     [0xF3] = { ECHO_VOLUME_FADE, "tv" }, [0xF4] = { SONG_VOLUME, "v" },
    [0xF5] = { JUMP_ON_PASS, "va" },   [0xF6] = { JUMP, "a" },            [0xF7] = { ECHO_FEEDBACK, "tv" },
    [0xF8] = { ECHO_FILTER, "tv" },    [0xF9] = { MARK_RAISE, "" },       [0xFA] = { MARK_CLEAR, "" },
    [0xFB] = { OWN_VOLUME, "" },       [0xFC] = { JUMP_IF_ARMED, "a" },
};

/* The parts the sound program was made of: each has its length in front. Their places in the sound memory are what the
 * effects' and the small sounds' own addresses are counted from. */
#define PROGRAM 0xC5070E
#define PROGRAM_AT 0x0200
#define EFFECTS 0xC5205C
#define EFFECTS_AT 0x2C00
#define FIXED_SAMPLES 0xC51EC7
#define FIXED_SAMPLES_AT 0x4800
#define FIXED_PLACES 0xC52016
#define FIXED_ENVELOPES 0xC52038
#define FIXED_TUNINGS 0xC5204A
#define NOTE_PITCHES_AT 0x178F
#define ECHO_FILTERS_AT 0x17A9
#define NOTE_LENGTHS_AT 0x17D1
#define SYSTEM_SOUNDS_AT 0x17DF
#define EFFECT_COUNT 256
#define SYSTEM_SOUND_COUNT 16

#define FIXED_INSTRUMENTS 8
#define SONG_SAMPLES 63
#define SONG_INSTRUMENTS 16
#define FIRST_OF_SONG 32        /* a song's own instruments are numbered from here */
#define INSTRUMENT_OF_SONG 0xFE
#define NO_INSTRUMENT 0xFF
#define SONG_TRACKS 16
#define SONG_HEADER 36          /* where it was written for, the end, two sets of eight tracks */

/* Song 72 leaves out the time of its echo feedback, so that the two bytes of the volume behind it would be taken for
 * the feedback and for a note. */
#define CORRECTED_SONG 72
#define CORRECTED_AT (SONG_HEADER + 7)

#define BLOCK_BYTES 9
#define BLOCK_VALUES 16
#define MOST_PASSES 1000        /* of a loop, until it comes round to where it was */
#define PLACES 0x10000

typedef struct Part {
    const uint8_t *data;
    size_t size;
} Part;

typedef struct Event {
    Kind kind;
    int value, ticks, rate, shape;
    bool jumps;
    uint32_t to;                /* an address, then an offset */
    uint32_t size;              /* 0: nothing has been read there */
    uint32_t number;
} Event;

/* A song, or a set of effects or small sounds, whose tracks are followed. */
typedef struct Source {
    Part part;
    uint32_t base;              /* the place of the first byte as its own jumps count places, which start again from 0
                                 * after 0xFFFF */
    int song;                   /* or -1 */
    Event *events;              /* by offset */
} Source;

/* Tables by song and by sample. */
typedef struct SoundPlaces {
    uint32_t songs, lists, samples, loops, tunings, envelopes;
} SoundPlaces;

static const SoundPlaces OLD_PLACES = { 0xC53E96, 0xC53F95, 0xC53C5F, 0xC53D1C, 0xC53D9A, 0xC53E18 };
static const SoundPlaces BONUS_PLACES = { 0xF624D4, 0xF625D6, 0xF6324C, 0xF63096, 0xF63128, 0xF631BA };

static const SoundPlaces *s_places;
static const uint8_t *s_lengths;
static Bytes s_events;

static Part part_with_length(uint32_t place)
{
    size_t size = rom16(place);
    return (Part){ rom_at(place + 2, size), size };
}

static int byte_of(const Part *part, size_t at)
{
    if (at >= part->size) {
        fail("sound data breaks off");
    }
    return part->data[at];
}

static uint32_t word_of(const Part *part, size_t at)
{
    return (uint32_t)(byte_of(part, at) | byte_of(part, at + 1) << 8);
}

/* What a value byte means where the event holds something plainer: a pan is doubled, an echo volume is signed and
 * halved, a loop is played once more than its byte says unless that is 0, and the rest have bits without a meaning. */
static int value_of(Kind kind, int byte)
{
    switch (kind) {
    case VOLUME:
    case VOLUME_FADE:
        return byte & 0x7F;
    case PAN:
    case PAN_FADE:
        return byte * 2 & 0xFF;
    case NOISE_RATE:
    case SUSTAIN_RATE:
        return byte & 0x1F;
    case ATTACK:
        return byte & 0x0F;
    case DECAY:
    case SUSTAIN_LEVEL:
        return byte & 7;
    case LOOP_START:
        return byte ? (byte + 1) & 0xFF : 0;
    case ECHO_VOLUME:
    case ECHO_VOLUME_FADE:
        return (byte & 0x80) | byte >> 1;
    case ECHO_FILTER:
        return byte & 3;
    default:
        return byte;
    }
}

/* An effect's first or second track: its address. */
static uint32_t effect_track(const Source *source, int effect, bool second)
{
    uint32_t at = word_of(&source->part, (size_t)(effect * 4 + second * 2));
    if (source->song >= 0 || at >> 8 == 0) {
        fail("an effect goes on with one that is not there: %d", effect);
    }
    return at;
}

/* The event at an offset, and how many bytes it takes. */
static Event event_at(const Source *source, uint32_t at)
{
    int code = byte_of(&source->part, at);
    Event event = { .size = 1 };
    if (source->song == CORRECTED_SONG && at == CORRECTED_AT) {
        return (Event){ .kind = ECHO_FEEDBACK, .value = 0x3C, .size = 2 };
    }
    if (code < FIRST_COMMAND) {
        event.kind = code < FIRST_TIE ? NOTE : code < FIRST_REST ? TIE : REST;
        event.value = event.kind == NOTE ? code / LENGTHS : 0;
        event.ticks = s_lengths[code % LENGTHS];
        return event;
    }
    if (!COMMANDS[code].layout) {
        fail("a track has the command %02X, which there is not", (unsigned)code);
    }
    event.kind = COMMANDS[code].kind;
    for (const char *what = COMMANDS[code].layout; *what; what++) {
        if (*what == '0' || *what == '1' || *what == '-') {
            event.value = *what == '-' ? 0xFF : *what - '0';
            continue;
        }
        int byte = byte_of(&source->part, at + event.size++);
        switch (*what) {
        case 't':
            event.ticks = byte;
            break;
        case 'r':
            event.rate = byte;
            break;
        case 'v':
            event.value = value_of(event.kind, byte);
            break;
        case 'L':
            event.value = byte ? (byte & 0x3F) + 1 : 0;         /* 0 as a whole: none */
            event.shape = byte >= 0xC0 ? 2 : byte >= 0x80 ? 1 : 0;
            break;
        case 'a':
            event.jumps = true;
            event.to = (uint32_t)(byte | byte_of(&source->part, at + event.size++) << 8);
            break;
        case 'e':
            event.jumps = true;
            event.to = effect_track(source, byte, code == 0xEA);
            break;
        }
    }
    return event;
}

/* An instrument as a song's tracks name it: a fixed one, or one of the song's own samples (counted from 1). An effect
 * has the fixed ones, but for two that play whatever the song brought along first. */
static int instrument_of(int song, int n)
{
    if (n < FIXED_INSTRUMENTS) {
        return n;
    }
    if (song < 0 && n == FIRST_OF_SONG) {
        return INSTRUMENT_OF_SONG;
    }
    if (song >= 0 && n >= FIRST_OF_SONG && n < FIRST_OF_SONG + SONG_INSTRUMENTS) {
        int sample = rom16(s_places->lists + (uint32_t)(song * SONG_INSTRUMENTS + n - FIRST_OF_SONG) * 2);
        if (sample) {
            return FIXED_INSTRUMENTS + sample - 1;
        }
    }
    fail("a track plays an instrument that is not there: %d", n);
}

static bool ends_track(Kind kind)
{
    return kind == END || kind == JUMP || kind == EFFECT_TRACK;
}

static uint32_t offset_of(const Source *source, uint32_t place)
{
    return (place - source->base) & 0xFFFF;
}

/* Reads the track from a place on, through every jump, up to what has been read. */
static void follow(Source *source, uint32_t place)
{
    uint32_t *to_do = memory(PLACES * sizeof *to_do);
    size_t left = 0;
    to_do[left++] = offset_of(source, place);
    while (left) {
        uint32_t at = to_do[--left];
        while (at < PLACES && !source->events[at].size) {
            Event *event = &source->events[at];
            *event = event_at(source, at);
            if (event->jumps) {
                event->to = offset_of(source, event->to);
                to_do[left++] = event->to;
            }
            if (ends_track(event->kind)) {
                break;
            }
            at += event->size;
        }
    }
}

/* All that has been read, one event after the other. */
static void put_events(Source *source)
{
    uint32_t number = (uint32_t)(s_events.size / EVENT_BYTES), next = 0;
    bool goes_on = false;
    for (uint32_t at = 0; at < PLACES; at++) {
        Event *event = &source->events[at];
        if (!event->size) {
            continue;
        }
        if (goes_on && at != next) {
            fail("two readings of the same track at offset %04X", (unsigned)next);
        }
        event->number = number++;
        goes_on = !ends_track(event->kind);
        next = at + event->size;
    }
    for (uint32_t at = 0; at < PLACES; at++) {
        const Event *event = &source->events[at];
        if (event->size) {
            put32(&s_events, event->jumps ? source->events[event->to].number : 0);
            put8(&s_events, (int)event->kind);
            put8(&s_events, event->kind == INSTRUMENT ? instrument_of(source->song, event->value) : event->value);
            put8(&s_events, event->ticks);
            put8(&s_events, event->rate);
            put8(&s_events, event->shape);
            put_zeros(&s_events, 3);
        }
    }
}

static uint32_t number_at(const Source *source, uint32_t place)
{
    return source->events[offset_of(source, place)].number;
}

/* A SoundSong; its events go behind the others. */
static void put_song(Bytes *rows, uint32_t n)
{
    Source song = { .part = part_with_length(rom24(s_places->songs + n * 3)), .song = (int)n };
    uint32_t none = word_of(&song.part, 2);             /* what stands for no track */
    song.base = word_of(&song.part, 0) - SONG_HEADER;
    song.events = memory(PLACES * sizeof *song.events);
    for (size_t track = 0; track < SONG_TRACKS; track++) {
        if (word_of(&song.part, 4 + track * 2) != none) {
            follow(&song, word_of(&song.part, 4 + track * 2));
        }
    }
    put_events(&song);
    for (size_t track = 0; track < SONG_TRACKS; track++) {
        uint32_t at = word_of(&song.part, 4 + track * 2);
        put32(rows, at != none ? number_at(&song, at) : NO_TRACK);
    }
    int own = rom16(s_places->lists + n * SONG_INSTRUMENTS * 2);
    put8(rows, own ? FIXED_INSTRUMENTS + own - 1 : NO_INSTRUMENT);
    put_zeros(rows, 3);
}

static void read_songs(Bytes *rows)
{
    uint32_t count = rom8(0xC53C5E);
    for (uint32_t n = 0; n < count; n++) {
        put_song(rows, n);
    }
}

/* Tracks named by a table of addresses at the front of the part or in it; one below `least` stands for none. */
static void read_tracks(Bytes *rows, Part part, uint32_t base, size_t table, size_t count, uint32_t least)
{
    Source source = { .part = part, .base = base, .song = -1 };
    source.events = memory(PLACES * sizeof *source.events);
    for (size_t n = 0; n < count; n++) {
        if (word_of(&part, table + n * 2) >= least) {
            follow(&source, word_of(&part, table + n * 2));
        }
    }
    put_events(&source);
    for (size_t n = 0; n < count; n++) {
        uint32_t at = word_of(&part, table + n * 2);
        put32(rows, at >= least ? number_at(&source, at) : NO_TRACK);
    }
}

/* ---- instruments ---- */

/* The two values before a block, which it is made from. */
typedef struct Before {
    int last, second;
} Before;

/* The 15-bit values of whole packed blocks, put doubled as 16-bit ones. */
static void put_values(Bytes *out, const uint8_t *data, size_t size, Before *before)
{
    for (size_t at = 0; at < size; at += BLOCK_BYTES) {
        int shift = data[at] >> 4, way = data[at] >> 2 & 3;
        for (int n = 0; n < BLOCK_VALUES; n++) {
            int nibble = n & 1 ? data[at + 1 + (size_t)n / 2] & 15 : data[at + 1 + (size_t)n / 2] >> 4;
            nibble -= nibble >> 3 << 4;
            int value = shift <= 12 ? nibble * (1 << shift) >> 1 : nibble < 0 ? -2048 : 0;
            int last = before->last, second = before->second;
            if (way == 1) {
                value += last + (-last >> 4);
            } else if (way == 2) {
                value += 2 * last + (-last * 3 >> 5) - second + (second >> 4);
            } else if (way == 3) {
                value += 2 * last + (-last * 13 >> 6) - second + (second * 3 >> 4);
            }
            value = value < -32768 ? -32768 : value > 32767 ? 32767 : value;
            value = (value * 2 & 0x7FFF) - (value * 2 & 0x8000);        /* its lower 15 bits, doubled, with a sign */
            put16(out, value);
            before->second = last;
            before->last = value / 2;
        }
    }
}

/* An instrument's sound from its packed blocks at `at`: 16-bit values, and where the loop starts in them, their number
 * for none. `loop` counts bytes.
 *
 * A block is made from the two values before it, so a loop comes out differently on each pass until it has the same two
 * before it again. Most do after a pass or a few. Two of the short waves never settle: they wander for some eighty
 * passes before they come round, and what is heard is not a tone but the wind, or a rush of noise. So all of the passes
 * are written out, and the loop goes round where the sound itself does. A sound without a loop stops as its last block
 * begins. */
static size_t put_sample(Bytes *values, const Part *part, size_t at, size_t loop)
{
    struct { Before before; size_t start; } passes[MOST_PASSES + 1];
    size_t size = 0;
    int head;
    do {
        head = byte_of(part, at + size);
        size += BLOCK_BYTES;
    } while (!(head & 1));
    byte_of(part, at + size - 1);
    Before before = { 0, 0 };
    put_values(values, part->data + at, size, &before);
    if (!(head & 2)) {
        values->size -= BLOCK_VALUES * 2;
        return values->size / 2;
    }
    if (loop >= size || loop % BLOCK_BYTES) {
        fail("a loop does not begin at a block");
    }
    for (size_t pass = 0; pass <= MOST_PASSES; pass++) {
        for (size_t n = 0; n < pass; n++) {
            if (passes[n].before.last == before.last && passes[n].before.second == before.second) {
                return passes[n].start;
            }
        }
        passes[pass].before = before;
        passes[pass].start = values->size / 2;
        put_values(values, part->data + at + loop, size - loop, &before);
    }
    fail("a loop that does not come round");
}

/* `tuning` and `envelope` are the two bytes of each as they stand. */
static void put_instrument(Bytes *rows, Bytes *all, const Part *part, size_t at, size_t loop, const uint8_t *tuning,
                           const uint8_t *envelope)
{
    Bytes values = { 0 };
    size_t start = put_sample(&values, part, at, loop), count = values.size / 2;
    if (!(envelope[0] & 0x80)) {
        fail("an instrument without an envelope");
    }
    put32(rows, (uint32_t)(all->size / 2 + 1));
    put32(rows, (uint32_t)count);
    put32(rows, (uint32_t)start);
    put16(rows, tuning[0] << 8 | tuning[1]);
    put8(rows, envelope[0] & 15);
    put8(rows, envelope[0] >> 4 & 7);
    put8(rows, envelope[1] >> 5);
    put8(rows, envelope[1] & 31);
    put_zeros(rows, 2);
    put16(all, 0);                              /* one before the first, and the first three of the loop behind it */
    put(all, values.data, values.size);
    for (size_t n = start; n < start + 3; n++) {
        put16(all, n < count ? word_at(values.data, n * 2) : 0);
    }
}

static void put_song_sample(Bytes *rows, Bytes *values, uint32_t n)
{
    Part part = part_with_length(rom24(s_places->samples + n * 3));
    put_instrument(rows, values, &part, 0, rom16(s_places->loops + n * 2), rom_at(s_places->tunings + n * 2, 2),
                   rom_at(s_places->envelopes + n * 2, 2));
}

static void read_instruments(Bytes *rows, Bytes *values)
{
    Part fixed = part_with_length(FIXED_SAMPLES), places = part_with_length(FIXED_PLACES);
    Part envelopes = part_with_length(FIXED_ENVELOPES), tunings = part_with_length(FIXED_TUNINGS);
    if (places.size < FIXED_INSTRUMENTS * 4 || envelopes.size < FIXED_INSTRUMENTS * 2
        || tunings.size < FIXED_INSTRUMENTS * 2) {
        fail("the fixed instruments' tables break off");
    }
    for (size_t n = 0; n < FIXED_INSTRUMENTS; n++) {
        size_t at = word_of(&places, n * 4), loop = word_of(&places, n * 4 + 2);
        put_instrument(rows, values, &fixed, at - FIXED_SAMPLES_AT, loop - at, tunings.data + n * 2,
                       envelopes.data + n * 2);
    }
    for (uint32_t n = 0; n < SONG_SAMPLES; n++) {
        put_song_sample(rows, values, n);
    }
}

static const uint8_t *table_of(const Part *program, size_t at, size_t size)
{
    if (at - PROGRAM_AT + size > program->size) {
        fail("the sound program breaks off");
    }
    return program->data + (at - PROGRAM_AT);
}

void convert_sound(void)
{
    Part program = part_with_length(PROGRAM);
    Bytes songs = { 0 }, effects = { 0 }, system = { 0 }, rows = { 0 }, values = { 0 };
    s_events = (Bytes){ 0 };
    s_places = &OLD_PLACES;
    s_lengths = table_of(&program, NOTE_LENGTHS_AT, LENGTHS);
    read_songs(&songs);
    read_tracks(&effects, part_with_length(EFFECTS), EFFECTS_AT, 0, EFFECT_COUNT * 2, 0x100);
    read_tracks(&system, program, PROGRAM_AT, SYSTEM_SOUNDS_AT - PROGRAM_AT, SYSTEM_SOUND_COUNT, 1);
    pack_bytes("sound_events", &s_events, EVENT_BYTES);
    pack_bytes("sound_songs", &songs, SONG_BYTES);
    pack_bytes("sound_effects", &effects, 8);
    pack_bytes("system_sound_tracks", &system, 4);

    read_instruments(&rows, &values);
    pack_bytes("sound_instruments", &rows, INSTRUMENT_BYTES);
    pack_bytes("sound_sample_values", &values, 2);
    pack("note_pitches", table_of(&program, NOTE_PITCHES_AT, 24), 24, 2);
    pack("sound_echo_filters", table_of(&program, ECHO_FILTERS_AT, 32), 32, 8);

    pack_rom("short_song_requests", 0xC506B9, 16, 4);
    size_t interrupting = 1;
    while (rom8(0xC506F9 + (uint32_t)interrupting - 1) != 0xFF) {
        interrupting++;
    }
    pack_rom("songs_that_interrupt", 0xC506F9, interrupting, 1);
}

/* ---- the bonus content's one song ---- */

/* The patch lets the sound program run faster while its song plays: by its clock, which counts to 36 for a step, not
 * 39. */
enum { TEMPO_NOW = 13, TEMPO_THEN = 12 };

void put_bonus_song(Bytes *events, Bytes *songs, uint32_t number)
{
    Part program = part_with_length(PROGRAM);
    size_t before = events->size;
    s_events = *events;
    s_places = &BONUS_PLACES;
    s_lengths = table_of(&program, NOTE_LENGTHS_AT, LENGTHS);
    put_song(songs, number);
    for (size_t at = before; at < s_events.size; at += EVENT_BYTES) {
        uint8_t *event = s_events.data + at;            /* the number it jumps to, its kind, its value */
        if (event[4] == TEMPO) {
            event[5] = (uint8_t)((event[5] * TEMPO_NOW + TEMPO_THEN / 2) / TEMPO_THEN);
        }
    }
    *events = s_events;
}

void put_bonus_samples(Bytes *instruments, Bytes *values, uint32_t first, uint32_t end)
{
    s_places = &BONUS_PLACES;
    for (uint32_t n = first; n < end; n++) {
        put_song_sample(instruments, values, n);
    }
}
