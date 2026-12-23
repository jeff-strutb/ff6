/* bonus_music.c: Gilgamesh's song of the bonus content, from the Game Boy Advance version's score and instruments.
 *
 * There a song has any number of tracks, and a track can sound several notes at once. This one has eleven, and up to
 * nine notes at a time. Here a song has eight tracks of one note each, so its notes are dealt out: each goes to the
 * track that most of its own track's notes are on, or to the one that was silent the longest. One of the eleven only
 * doubles the bass, softly: it is heard wherever there is a track left for it. A tick there is a tick here. */
#include <stdlib.h>
#include <string.h>

#include "bonus_parts.h"
#include "sound_parts.h"

#define SONG 0x4C8114
#define INSTRUMENTS_THERE 0x1C41C8
#define INSTRUMENT_THERE 12     /* bytes */
#define ADDED 0x08000000        /* to a place written in the cartridge */
#define OLD_INSTRUMENTS (FIXED_INSTRUMENTS + SONG_SAMPLES)
enum { TRACKS = 8, TRACKS_THERE = 11, INSTRUMENTS = 26 };
enum { LOOP_BEGINS = 774, LOOP_ENDS = 14406 };          /* ticks */

/* ---- the score ---- */

static const int LONG_WAITS[] = {                       /* the shorter ones are 0 to 24 */
    28, 30, 32, 36, 40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76, 78, 80, 84, 88, 90, 92, 96
};
enum { SHORT_WAITS = 25 };
enum {
    WAIT_0 = 0x80, LAST_WAIT = 0xB0, GO_TO = 0xB2, PART = 0xB3, PART_END = 0xB4,
    TEMPO_THERE = 0xBB, FIRST_STATE = 0xBC, FIRST_REPEATED = 0xBD,  /* from here on left out where they are the same */
    LAST_STATE = 0xC1, LET_GO = 0xCE, HELD = 0xCF       /* a note's length is counted from HELD, which has none */
};
typedef enum State { KEY_SHIFT, ITS_INSTRUMENT, ITS_VOLUME, ITS_PAN, BEND, BEND_RANGE, STATES } State;
enum { MIDDLE = 64, KEYS = 128 };

typedef struct Note {
    int start, end, key, force, track, instrument, volume, pan, detune;
} Note;

typedef struct Notes {
    Note *notes;
    int count, room;
} Notes;

typedef struct Tempo {
    int at, value;
} Tempo;

/* What is to be done at some of the ticks: only the first track changes the tempo. */
typedef struct Tempos {
    Tempo all[64];
    int count;
} Tempos;

static void add_note(Notes *notes, Note note)
{
    if (notes->count == notes->room) {
        int room = notes->room ? notes->room * 2 : 256;
        Note *wider = memory((size_t)room * sizeof *wider);
        if (notes->count) {
            memcpy(wider, notes->notes, (size_t)notes->count * sizeof *wider);
        }
        notes->notes = wider;
        notes->room = room;
    }
    notes->notes[notes->count++] = note;
}

static int ticks_of(int wait)
{
    return wait < SHORT_WAITS ? wait : LONG_WAITS[wait - SHORT_WAITS];
}

static void add_tempo(Tempos *tempos, int at, int value)
{
    if (tempos->count == COUNT(tempos->all)) {
        fail("the song changes its tempo too often");
    }
    tempos->all[tempos->count++] = (Tempo){ at, value };
}

/* A track's notes, up to where it goes back; and its changes of the tempo. */
static void read_track(Notes *notes, Tempos *tempos, uint32_t place, int number)
{
    int state[STATES] = { 0, 0, 0, MIDDLE, MIDDLE, 2 };
    int held[KEYS], held_count = 0, time = 0, command = 0, key = 0, force = 0;
    uint32_t back = 0;
    memset(held, -1, sizeof held);
    for (;;) {
        int byte = rom8(place);
        if (byte < 0x80) {
            byte = command;                             /* the last one again */
        } else {
            place++;
            command = byte >= FIRST_REPEATED ? byte : command;
        }
        if (byte <= LAST_WAIT) {
            time += ticks_of(byte - WAIT_0);
        } else if (byte == GO_TO) {
            break;
        } else if (byte == PART) {
            back = place + 4;
            place = rom32(place) - ADDED;
        } else if (byte == PART_END) {
            place = back ? back : place;
            back = 0;
        } else if (byte >= LET_GO) {
            int values[3], count = 0;
            while (count < 3 && rom8(place) < 0x80) {
                values[count++] = rom8(place++);
            }
            key = count > 0 ? values[0] : key;
            if (byte == LET_GO) {
                if (held[key] < 0) {
                    fail("the song lets go of a note that is not held");
                }
                notes->notes[held[key]].end = time;
                held[key] = -1;
                held_count--;
                continue;
            }
            force = count > 1 ? values[1] : force;
            if (byte == HELD) {
                held_count += held[key] < 0;
                held[key] = notes->count;
            }
            add_note(notes, (Note){
                .start = time, .end = time + ticks_of(byte - HELD) + (count > 2 ? values[2] : 0), .key = key,
                .force = force, .track = number, .instrument = state[ITS_INSTRUMENT], .volume = state[ITS_VOLUME],
                .pan = state[ITS_PAN],
                /* 64ths of a semitone in 256ths */
                .detune = ((state[BEND] - MIDDLE) * state[BEND_RANGE] * 61 + 128) >> 8
            });
        } else {
            int value = rom8(place++);
            if (byte == TEMPO_THERE) {
                add_tempo(tempos, time, value);
            } else if (byte >= FIRST_STATE && byte <= LAST_STATE) {
                state[byte - FIRST_STATE] = value;
            } else {
                fail("an unknown command in the song: %02X", (unsigned)byte);
            }
        }
    }
    if (time != LOOP_ENDS || held_count) {
        fail("a track of the song does not end where it did");
    }
}

/* ---- the instruments ---- */

enum { BY_KEY = 0x80, SPLIT = 0x40, OWN_WAVE = 0x03 };  /* kinds: another one for each key, or for each range of keys;
                                                         * and 32 values */
enum { OWN_PAN = 0x80, OWN_PAN_MIDDLE = 0xC0, LOOPED = 0x4000, MIDDLE_KEY = 60, LAST_FURTHER = 35 };
#define FRAMES_A_SECOND 32000           /* what a pitch of 4096 plays of a sample: NSHVC_SOUND_HZ */
#define WAVE_RATE (4186u * 1024)        /* of the 32 values at the middle key */
#define WAVE_SOFTER 5                   /* than the others, by the machine */

/* Attack, decay and the level it falls to there, and the envelope here. */
static const struct { uint8_t there[3], here[4]; } ENVELOPES[] = {
    { { 255, 0, 255 }, { 15, 0, 7, 0 } }, { { 64, 0, 255 }, { 9, 0, 7, 0 } }, { { 255, 235, 103 }, { 15, 2, 2, 0 } },
    { { 255, 235, 154 }, { 15, 2, 4, 0 } }, { { 0, 0, 15 }, { 15, 0, 7, 0 } }
};

/* A sample's values, how many, where it loops, and its rate at the middle key in 1024ths. */
typedef struct Sound {
    uint32_t start, count, loop, rate;
} Sound;

/* The new ones, in the order they are asked for. */
typedef struct Instruments {
    Bytes values, rows;
    uint32_t values_before;
    const uint8_t *pitches;             /* of the twelve notes of an octave */
    Found numbers, places;
    Sound sounds[INSTRUMENTS];
    int further[INSTRUMENTS];           /* how far from its key a note is written */
    int sounds_count, count;
} Instruments;

/* What an instrument plays for a key. */
typedef struct Played {
    int number, key, pan;
    bool wave;
} Played;

static Sound add_sound(Instruments *instruments, int kind, uint32_t place)
{
    Bytes *values = &instruments->values;
    Sound sound = { .start = instruments->values_before + (uint32_t)(values->size / 2) + 1 };
    size_t first = values->size + 2;
    put16(values, 0);                   /* one before the first, and the first three of the loop behind it */
    if (kind == OWN_WAVE) {
        for (uint32_t n = 0; n < 32; n++) {
            int byte = rom8(place + n / 2);
            put16(values, (2 * (n & 1 ? byte & 15 : byte >> 4) - 15) * 2184);
        }
        sound.count = 32;
        sound.rate = WAVE_RATE;
    } else {
        sound.count = rom32(place + 12);
        sound.loop = rom16(place + 2) & LOOPED ? rom32(place + 8) : sound.count;
        sound.rate = rom32(place + 4);
        const uint8_t *data = rom_at(place + 16, sound.count);
        for (uint32_t n = 0; n < sound.count; n++) {
            put16(values, data[n] << 8);
        }
    }
    for (uint32_t n = sound.loop; n < sound.loop + 3; n++) {
        put16(values, n < sound.count ? word_at(values->data, first + n * 2) : 0);
    }
    return sound;
}

/* A sound's tuning in 65536ths, with a note so many semitones further than its key. */
static int64_t tuning(const Instruments *instruments, uint32_t rate, int further)
{
    int key = MIDDLE_KEY + further;
    uint64_t whole = ((uint64_t)1024 * FRAMES_A_SECOND * word_at(instruments->pitches, (size_t)(key % 12) * 2))
        << key / 12;
    return (int64_t)((((uint64_t)rate << 32) + whole / 2) / whole);
}

static void add_instrument(Instruments *instruments, int kind, uint32_t place, const uint8_t *envelope)
{
    if (instruments->count == INSTRUMENTS) {
        fail("the song has too many instruments");
    }
    int number = *found_number(&instruments->places, place, instruments->sounds_count);
    if (number == instruments->sounds_count) {
        instruments->sounds[instruments->sounds_count++] = add_sound(instruments, kind, place);
    }
    const Sound *sound = &instruments->sounds[number];
    int further = -MIDDLE_KEY;
    int64_t nearest = INT64_MAX;
    for (int n = -MIDDLE_KEY; n <= LAST_FURTHER; n++) {
        int64_t apart = llabs(tuning(instruments, sound->rate, n) - 65536);
        if (apart < nearest) {
            nearest = apart;
            further = n;
        }
    }
    size_t which = 0;
    while (which < COUNT(ENVELOPES) && memcmp(ENVELOPES[which].there, envelope, 3) != 0) {
        which++;
    }
    if (which == COUNT(ENVELOPES)) {
        fail("an instrument of the song has another envelope");
    }
    put32(&instruments->rows, sound->start);
    put32(&instruments->rows, sound->count);
    put32(&instruments->rows, sound->loop);
    put16(&instruments->rows, (int)(tuning(instruments, sound->rate, further) & 0xFFFF));
    put(&instruments->rows, ENVELOPES[which].here, 4);
    put_zeros(&instruments->rows, 2);
    instruments->further[instruments->count++] = further;
}

static Played played(Instruments *instruments, int instrument, int key)
{
    uint32_t place = INSTRUMENTS_THERE + INSTRUMENT_THERE * (uint32_t)instrument;
    int kind = rom8(place), pan = 0;
    if (kind & (BY_KEY | SPLIT)) {
        uint32_t others = rom32(place + 4) - ADDED, keys = rom32(place + 8) - ADDED;
        int which = kind & BY_KEY ? key : rom8(keys + (uint32_t)key);
        place = others + INSTRUMENT_THERE * (uint32_t)which;
    }
    if (kind & BY_KEY) {
        key = rom8(place + 1);
        pan = rom8(place + 3);
        pan = pan & OWN_PAN ? (pan - OWN_PAN_MIDDLE) * 2 : 0;
    }
    const uint8_t *data = rom_at(place, INSTRUMENT_THERE);
    uint8_t what[8] = { data[0] };      /* the kind, where its sound is, and three numbers of its envelope */
    memcpy(what + 1, data + 4, 7);
    int number = *found(&instruments->numbers, what, sizeof what, instruments->count);
    if (number == instruments->count) {
        add_instrument(instruments, data[0], rom32(place + 4) - ADDED, data + 8);
    }
    return (Played){ OLD_INSTRUMENTS + number, key + instruments->further[number], pan, data[0] == OWN_WAVE };
}

/* ---- its notes on eight tracks ---- */

#define BASS_DOUBLED 3                  /* the track there that is left out where there is no room */
/* The effects take the last four from the song: what matters most is before. */
static const int HOMES[TRACKS_THERE] = { 0, 3, 4, 7, 5, 6, 1, 2, 7, 7, 7 };
enum {
    LONGEST = 255,                      /* ticks of an event */
    LET_GO_BEFORE = 2,                  /* so many ticks after a note's end it is let go */
    NOTE_OF_OCTAVE_0 = 10, FULL = 255
};

/* Notes in the order of their starts, those of the same start as they were. */
static void sort_notes(Notes *notes)
{
    for (int n = 1; n < notes->count; n++) {
        Note note = notes->notes[n];
        int at = n;
        for (; at > 0 && notes->notes[at - 1].start > note.start; at--) {
            notes->notes[at] = notes->notes[at - 1];
        }
        notes->notes[at] = note;
    }
}

static bool has_room(const Notes *notes, const Note *note)
{
    for (int n = 0; n < notes->count; n++) {
        if (notes->notes[n].end > note->start && note->end > notes->notes[n].start) {
            return false;
        }
    }
    return true;
}

static void deal(Notes tracks[TRACKS], const Notes *notes)
{
    Notes sorted = { 0 };
    for (int n = 0; n < notes->count; n++) {
        if (notes->notes[n].track != BASS_DOUBLED) {
            add_note(&sorted, notes->notes[n]);
        }
    }
    sort_notes(&sorted);
    for (int n = 0; n < sorted.count; n++) {
        const Note *note = &sorted.notes[n];
        int to = -1, silent_since = 0, home = HOMES[note->track];
        for (int track = 0; track < TRACKS; track++) {
            const Notes *own = &tracks[track];
            int end = own->count ? own->notes[own->count - 1].end : 0;
            if ((own->count == 0 || end <= note->start) && to != home
                && (to < 0 || track == home || end < silent_since)) {
                to = track;
                silent_since = end;
            }
        }
        if (to < 0) {
            fail("the song has more notes at a time than there are tracks");
        }
        add_note(&tracks[to], *note);
    }
    for (int n = 0; n < notes->count; n++) {
        Note note = notes->notes[n];
        if (note.track != BASS_DOUBLED) {
            continue;
        }
        if (note.start < LOOP_BEGINS && note.end > LOOP_BEGINS) {
            note.end = LOOP_BEGINS;
        }
        for (int track = TRACKS - 1; track >= 0; track--) {
            if (has_room(&tracks[track], &note)) {
                add_note(&tracks[track], note);
                sort_notes(&tracks[track]);
                break;
            }
        }
    }
}

/* A track's events while they are made. `known` is what the last note was played with, by kind. */
typedef struct Track {
    Bytes *events;
    const Tempos *tempos;
    int time, known[JUMP_IF_ARMED + 1];
} Track;

static void put_event(Bytes *events, uint32_t number, Kind kind, int value, int ticks)
{
    put32(events, number);
    put8(events, kind);
    put8(events, value);
    put8(events, ticks);
    put_zeros(events, EVENT_BYTES - 7);
}

/* The next tick on from `time` where something is to be done, or `until` when that is before. */
static int next_stop(const Track *track, int time, int until)
{
    for (int n = 0; track->tempos && n < track->tempos->count; n++) {
        int at = track->tempos->all[n].at;
        until = at > time && at < until ? at : until;
    }
    return until;
}

static void change_tempo(Track *track)
{
    for (int n = 0; track->tempos && n < track->tempos->count; n++) {
        if (track->tempos->all[n].at == track->time) {
            put_event(track->events, 0, TEMPO, track->tempos->all[n].value, 0);
        }
    }
}

/* Lets time pass until a tick, with what is to be done on the way. */
static void last(Track *track, Kind kind, int until)
{
    while (track->time < until) {
        int to = track->time + LONGEST < until ? track->time + LONGEST : until;
        to = next_stop(track, track->time, to);
        put_event(track->events, 0, kind, 0, to - track->time);
        track->time = to;
        change_tempo(track);
    }
}

static void know(Track *track, Kind kind, int value)
{
    if (track->known[kind] != value) {
        track->known[kind] = value;
        put_event(track->events, 0, kind, value, 0);
    }
}

static void forget(Track *track)
{
    for (size_t kind = 0; kind < COUNT(track->known); kind++) {
        track->known[kind] = INT32_MIN;
    }
}

/* Volume, and place between left and right, of a note: both sides as they are there, put together again. */
static void know_loudness(Track *track, const Note *note, const Played *how)
{
    int64_t loud = (int64_t)note->force * note->volume;
    int64_t right = loud * (2 * note->pan) * (128 + how->pan), left = loud * (255 - 2 * note->pan) * (127 - how->pan);
    int64_t both = left + right;
    if (!both) {
        fail("a note of the song that is not heard");
    }
    int volume = (int)((both + (1 << 21)) >> 22);
    volume = how->wave ? volume / WAVE_SOFTER : volume < 127 ? volume : 127;
    know(track, VOLUME, volume > 1 ? volume : 1);
    know(track, PAN, (int)((right * FULL + both / 2) / both));
}

static void put_note(Track *track, const Note *note, const Note *next, Instruments *instruments)
{
    int until = note->end + LET_GO_BEFORE;
    until = next && next->start < until ? next->start : until;
    until = note->start < LOOP_BEGINS && LOOP_BEGINS < until ? LOOP_BEGINS : until;
    until = note->start < LOOP_ENDS && LOOP_ENDS < until ? LOOP_ENDS : until;
    Played how = played(instruments, note->instrument, note->key);
    know(track, INSTRUMENT, how.number);
    know_loudness(track, note, &how);
    know(track, DETUNE, note->detune);
    know(track, OCTAVE, (how.key + NOTE_OF_OCTAVE_0) / 12);
    int first = note->start + LONGEST < until ? note->start + LONGEST : until;
    first = next_stop(track, note->start, first);
    put_event(track->events, 0, NOTE, (how.key + NOTE_OF_OCTAVE_0) % 12, first - note->start);
    track->time = first;
    change_tempo(track);
    last(track, TIE, until);
}

/* A track's events, and the jump back to where the song goes on again. `before` events are there already. */
static void put_track(Bytes *events, const Notes *notes, Instruments *instruments, const Tempos *tempos, size_t before)
{
    Track track = { .events = events, .tempos = tempos };
    uint32_t loop = 0;
    bool looped = false;
    forget(&track);
    change_tempo(&track);
    for (int n = 0; n <= notes->count; n++) {
        const Note *note = n < notes->count ? &notes->notes[n] : NULL;
        int start = note ? note->start : LOOP_ENDS;
        if (!looped && start >= LOOP_BEGINS) {
            last(&track, REST, LOOP_BEGINS);
            loop = (uint32_t)(before + events->size / EVENT_BYTES);
            looped = true;
            forget(&track);
        }
        last(&track, REST, start);
        if (note) {
            put_note(&track, note, n + 1 < notes->count ? note + 1 : NULL, instruments);
        }
    }
    put_event(events, loop, JUMP, 0, 0);
}

void add_song(void)
{
    Notes notes = { 0 }, tracks[TRACKS] = { { 0 } };
    Tempos tempos = { 0 };
    Bytes pitches = section("note_pitches"), events = { 0 }, song = { 0 };
    Instruments *instruments = memory(sizeof *instruments);
    instruments->pitches = pitches.data;
    instruments->values_before = (uint32_t)section_count("sound_sample_values");
    size_t before = section_count("sound_events");

    if (rom8(SONG) != TRACKS_THERE) {
        fail("the song is not the one it was");
    }
    for (int number = 0; number < TRACKS_THERE; number++) {
        read_track(&notes, &tempos, rom32(SONG + 8 + 4 * (uint32_t)number) - ADDED, number);
    }
    deal(tracks, &notes);
    for (int number = 0; number < TRACKS; number++) {
        put32(&song, (uint32_t)(before + events.size / EVENT_BYTES));
        if (number == 0) {
            put_event(&events, 0, ECHO_VOLUME, 0, 0);
        }
        put_track(&events, &tracks[number], instruments, number == 0 ? &tempos : NULL, before);
    }
    if (instruments->count != INSTRUMENTS) {
        fail("the song has %d instruments", instruments->count);
    }
    Bytes starts = { 0 };
    put(&starts, song.data, song.size);
    put(&song, starts.data, starts.size);           /* the second set of tracks is the same */
    put8(&song, OLD_INSTRUMENTS);
    put_zeros(&song, 3);
    section_add("sound_events", &events);
    section_add("sound_songs", &song);
    section_add("sound_instruments", &instruments->rows);
    section_add("sound_sample_values", &instruments->values);
}
