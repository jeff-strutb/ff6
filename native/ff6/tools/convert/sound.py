"""sound.py: songs, effects and small sounds as events, and the instruments as 16-bit sound."""
import struct
from collections import namedtuple

# The kinds of an event, in the order of SoundEventKind (src/data/sound_tables.h).
KINDS = (
    'NOTE', 'TIE', 'REST', 'END', 'VOLUME', 'VOLUME_FADE', 'PAN', 'PAN_FADE', 'SLIDE', 'VIBRATO', 'VIBRATO_OFF',
    'TREMOLO', 'TREMOLO_OFF', 'PAN_LOOP', 'PAN_LOOP_OFF', 'NOISE_RATE', 'NOISE', 'PITCH_MOD', 'ECHO', 'OCTAVE',
    'OCTAVE_STEP', 'TRANSPOSE', 'TRANSPOSE_STEP', 'DETUNE', 'INSTRUMENT', 'ATTACK', 'DECAY', 'SUSTAIN_LEVEL',
    'SUSTAIN_RATE', 'ENVELOPE_RESET', 'LOOP_START', 'LOOP_END', 'SLUR_ON', 'SLUR_OFF', 'ROLL_ON', 'ROLL_OFF',
    'LENGTH', 'EFFECT_TRACK', 'TEMPO', 'TEMPO_FADE', 'ECHO_VOLUME', 'ECHO_VOLUME_FADE', 'SONG_VOLUME',
    'JUMP_ON_PASS', 'JUMP', 'ECHO_FEEDBACK', 'ECHO_FILTER', 'MARK_RAISE', 'MARK_CLEAR', 'OWN_VOLUME',
    'JUMP_IF_ARMED',
)
EVENT = 'I5B3x'                 # SoundEvent
SONG = '16IB3x'                 # SoundSong
INSTRUMENT = '3IH4B2x'          # SoundInstrument
NO_TRACK = 0xFFFFFFFF

LENGTHS = 14                    # a note's byte is its semitone times this and its length
FIRST_TIE, FIRST_REST, FIRST_COMMAND = 0xA8, 0xB6, 0xC4

# A command's kind and what its bytes are: t ticks, v value, r rate, L the depth and shape of a vibrato or tremolo,
# a a place in the song (two bytes), e an effect whose first or second track goes on. A number is the value itself.
COMMANDS = {
    0xC4: ('VOLUME', 'v'), 0xC5: ('VOLUME_FADE', 'tv'), 0xC6: ('PAN', 'v'), 0xC7: ('PAN_FADE', 'tv'),
    0xC8: ('SLIDE', 'tv'), 0xC9: ('VIBRATO', 'trL'), 0xCA: ('VIBRATO_OFF', ''), 0xCB: ('TREMOLO', 'trL'),
    0xCC: ('TREMOLO_OFF', ''), 0xCD: ('PAN_LOOP', 'tv'), 0xCE: ('PAN_LOOP_OFF', ''), 0xCF: ('NOISE_RATE', 'v'),
    0xD0: ('NOISE', 1), 0xD1: ('NOISE', 0), 0xD2: ('PITCH_MOD', 1), 0xD3: ('PITCH_MOD', 0), 0xD4: ('ECHO', 1),
    0xD5: ('ECHO', 0), 0xD6: ('OCTAVE', 'v'), 0xD7: ('OCTAVE_STEP', 1), 0xD8: ('OCTAVE_STEP', 0xFF),
    0xD9: ('TRANSPOSE', 'v'), 0xDA: ('TRANSPOSE_STEP', 'v'), 0xDB: ('DETUNE', 'v'), 0xDC: ('INSTRUMENT', 'v'),
    0xDD: ('ATTACK', 'v'), 0xDE: ('DECAY', 'v'), 0xDF: ('SUSTAIN_LEVEL', 'v'), 0xE0: ('SUSTAIN_RATE', 'v'),
    0xE1: ('ENVELOPE_RESET', ''), 0xE2: ('LOOP_START', 'v'), 0xE3: ('LOOP_END', ''), 0xE4: ('SLUR_ON', ''),
    0xE5: ('SLUR_OFF', ''), 0xE6: ('ROLL_ON', ''), 0xE7: ('ROLL_OFF', ''), 0xE8: ('LENGTH', 't'),
    0xE9: ('EFFECT_TRACK', 'e'), 0xEA: ('EFFECT_TRACK', 'e'), 0xEB: ('END', ''), 0xF0: ('TEMPO', 'v'),
    0xF1: ('TEMPO_FADE', 'tv'), 0xF2: ('ECHO_VOLUME', 'v'), 0xF3: ('ECHO_VOLUME_FADE', 'tv'),
    0xF4: ('SONG_VOLUME', 'v'), 0xF5: ('JUMP_ON_PASS', 'va'), 0xF6: ('JUMP', 'a'), 0xF7: ('ECHO_FEEDBACK', 'tv'),
    0xF8: ('ECHO_FILTER', 'tv'), 0xF9: ('MARK_RAISE', ''), 0xFA: ('MARK_CLEAR', ''), 0xFB: ('OWN_VOLUME', ''),
    0xFC: ('JUMP_IF_ARMED', 'a'),
}
LAST_OF_TRACK = ('END', 'JUMP', 'EFFECT_TRACK')

# What a value byte means where the event holds something plainer: a pan is doubled, an echo volume is signed and
# halved, a loop is played once more than its byte says unless that is 0, and the rest have bits without a meaning.
VALUES = {
    'VOLUME': lambda v: v & 0x7F, 'VOLUME_FADE': lambda v: v & 0x7F,
    'PAN': lambda v: v * 2 & 0xFF, 'PAN_FADE': lambda v: v * 2 & 0xFF,
    'NOISE_RATE': lambda v: v & 0x1F, 'ATTACK': lambda v: v & 0x0F, 'DECAY': lambda v: v & 7,
    'SUSTAIN_LEVEL': lambda v: v & 7, 'SUSTAIN_RATE': lambda v: v & 0x1F,
    'LOOP_START': lambda v: v + 1 & 0xFF if v else 0,
    'ECHO_VOLUME': lambda v: v & 0x80 | v >> 1, 'ECHO_VOLUME_FADE': lambda v: v & 0x80 | v >> 1,
    'ECHO_FILTER': lambda v: v & 3,
}

# The parts the sound program was made of: each has its length in front. Their places in the sound memory are what the
# effects' and the small sounds' own addresses are counted from.
PROGRAM, PROGRAM_AT = 0xC5070E, 0x0200
EFFECTS, EFFECTS_AT = 0xC5205C, 0x2C00
FIXED_SAMPLES, FIXED_SAMPLES_AT = 0xC51EC7, 0x4800
FIXED_PLACES, FIXED_ENVELOPES, FIXED_TUNINGS = 0xC52016, 0xC52038, 0xC5204A
NOTE_PITCHES_AT, ECHO_FILTERS_AT, NOTE_LENGTHS_AT, SYSTEM_SOUNDS_AT = 0x178F, 0x17A9, 0x17D1, 0x17DF
EFFECT_COUNT, SYSTEM_SOUND_COUNT = 256, 16

FIXED_INSTRUMENTS = 8
SONG_SAMPLES = 63
FIRST_OF_SONG = 32              # a song's own instruments are numbered from here, 16 at the most
INSTRUMENT_OF_SONG, NO_INSTRUMENT = 0xFE, 0xFF
Places = namedtuple('Places', 'songs lists samples loops tunings envelopes')        # tables by song and by sample
PLACES = Places(0xC53E96, 0xC53F95, 0xC53C5F, 0xC53D1C, 0xC53D9A, 0xC53E18)
SONG_HEADER = 36                # where it was written for, the end, two sets of eight tracks

# Events of a song that are not what its data says, by song and offset. Song 72 leaves out the time of its echo
# feedback, so that the two bytes of the volume behind it would be taken for the feedback and for a note.
CORRECTED = {72: {SONG_HEADER + 7: ('ECHO_FEEDBACK', {'t': 0, 'v': 0x3C}, 2)}}

BLOCK_BYTES, BLOCK_VALUES = 9, 16
MOST_PASSES = 1000              # of a loop, until it comes round to where it was


def block_with_length(rom, place):
    return rom.bytes(place + 2, rom.u16(place)[0])


def word(data, at):
    return data[at] | data[at + 1] << 8


class Tracks:
    """All events, one song or set of effects after the other."""

    def __init__(self, lengths):
        self.lengths = lengths
        self.rows = []

    def event(self, data, at):
        """The byte's kind and operands, and how many bytes they take."""
        code = data[at]
        if code < FIRST_COMMAND:
            kind = 'NOTE' if code < FIRST_TIE else 'TIE' if code < FIRST_REST else 'REST'
            return kind, {'v': code // LENGTHS if kind == 'NOTE' else 0, 't': self.lengths[code % LENGTHS]}, 1
        kind, layout = COMMANDS[code]
        if isinstance(layout, int):
            return kind, {'v': layout}, 1
        operands, size = {}, 1
        for part in layout:
            byte = data[at + size]
            size += 1
            if part == 'a':
                operands['a'] = byte | data[at + size] << 8
                size += 1
            elif part == 'e':
                operands['e'] = byte, code == 0xEA
            elif part == 'L':
                operands['v'] = (byte & 0x3F) + 1 if byte else 0        # 0 as a whole: none
                operands['s'] = 2 if byte >= 0xC0 else 1 if byte >= 0x80 else 0
            else:
                operands[part] = VALUES.get(kind, int)(byte) if part == 'v' else byte
        return kind, operands, size

    def add(self, data, base, starts, instruments, effect_place=None, corrected=None):
        """Follows the tracks from `starts` through every jump. `base` is the place of the first byte of `data` as its
        own jumps count places, which start again from 0 after 0xFFFF. `corrected` has events to read in place of what
        is there, by their offset. Gives back a function from a place to the number of its event."""
        def offset(place):
            return place - base & 0xFFFF

        found = {}
        to_do = [offset(place) for place in starts]
        while to_do:
            at = to_do.pop()
            while at not in found:
                kind, operands, size = found[at] = (corrected or {}).get(at) or self.event(data, at)
                if 'e' in operands:
                    operands['a'] = effect_place(*operands['e'])
                if 'a' in operands:
                    operands['a'] = offset(operands['a'])
                    to_do.append(operands['a'])
                if kind in LAST_OF_TRACK:
                    break
                at += size
        places = sorted(found)
        numbers = {at: len(self.rows) + i for i, at in enumerate(places)}
        for i, at in enumerate(places):
            kind, operands, size = found[at]
            if kind not in LAST_OF_TRACK and places[i + 1] != at + size:
                raise ValueError('two readings of the same track at offset %04X' % at)
            value = operands.get('v', 0)
            if kind == 'INSTRUMENT':
                value = instruments(value)
            self.rows.append((numbers[operands['a']] if 'a' in operands else 0, KINDS.index(kind), value,
                              operands.get('t', 0), operands.get('r', 0), operands.get('s', 0)))
        return lambda place: numbers[offset(place)]


def song_instrument(own):
    """An instrument as a song's tracks name it: a fixed one, or one of the song's own samples (counted from 1)."""
    def number(n):
        if n < FIXED_INSTRUMENTS:
            return n
        sample = own[n - FIRST_OF_SONG]
        if n < FIRST_OF_SONG or sample == 0:
            raise ValueError('a song plays an instrument it does not have: %d' % n)
        return FIXED_INSTRUMENTS + sample - 1
    return number


def effect_instrument(n):
    """An effect has the fixed ones, but for two that play whatever the song brought along first."""
    if n < FIXED_INSTRUMENTS:
        return n
    if n == FIRST_OF_SONG:
        return INSTRUMENT_OF_SONG
    raise ValueError('an effect plays an instrument that is not there: %d' % n)


def song(rom, n, tracks, places):
    """A SoundSong; its events go to `tracks`."""
    data = block_with_length(rom, rom.u24(places.songs + n * 3)[0])
    own = rom.u16(places.lists + n * 32, 16)
    base, none = word(data, 0), word(data, 2)       # the address of its first event, and what stands for no track
    named = [word(data, 4 + i * 2) for i in range(16)]
    starts = [at for at in named if at != none]
    number = tracks.add(data, base - SONG_HEADER, starts, song_instrument(own), corrected=CORRECTED.get(n))
    return ([number(at) if at != none else NO_TRACK for at in named]
            + [FIXED_INSTRUMENTS + own[0] - 1 if own[0] else NO_INSTRUMENT])


def songs(rom, tracks):
    return [song(rom, n, tracks, PLACES) for n in range(rom.u8(0xC53C5E)[0])]


def effects(rom, tracks):
    data = block_with_length(rom, EFFECTS)
    named = [word(data, i * 2) for i in range(EFFECT_COUNT * 2)]

    def place(effect, second):
        at = named[effect * 2 + second]
        if at >> 8 == 0:
            raise ValueError('an effect goes on with one that is not there: %d' % effect)
        return at

    number = tracks.add(data, EFFECTS_AT, [at for at in named if at >> 8], effect_instrument, place)
    starts = [number(at) if at >> 8 else NO_TRACK for at in named]
    return [starts[i:i + 2] for i in range(0, len(starts), 2)]


def system_sounds(program, tracks):
    named = [word(program, SYSTEM_SOUNDS_AT - PROGRAM_AT + i * 2) for i in range(SYSTEM_SOUND_COUNT)]
    number = tracks.add(program, PROGRAM_AT, [at for at in named if at], effect_instrument)
    return [number(at) if at else NO_TRACK for at in named]


def clamp(value):
    return -32768 if value < -32768 else 32767 if value > 32767 else value


def decode(data, before, before_that):
    """The 15-bit values of whole packed blocks, from the two values before them on; and the last two."""
    out = []
    for at in range(0, len(data), BLOCK_BYTES):
        head = data[at]
        shift, way = head >> 4, head >> 2 & 3
        for byte in data[at + 1:at + BLOCK_BYTES]:
            for nibble in (byte >> 4, byte & 15):
                nibble -= nibble >> 3 << 4
                value = nibble << shift >> 1 if shift <= 12 else (nibble >> 3) << 11
                if way == 1:
                    value += before + (-before >> 4)
                elif way == 2:
                    value += 2 * before + (-before * 3 >> 5) - before_that + (before_that >> 4)
                elif way == 3:
                    value += 2 * before + (-before * 13 >> 6) - before_that + (before_that * 3 >> 4)
                value = ((clamp(value) << 1 & 0xFFFF) ^ 0x8000) - 0x8000 >> 1
                out.append(value)
                before_that, before = before, value
    return out, before, before_that


def sample(data, at, loop):
    """An instrument's sound from its packed blocks at `at`: 16-bit values and where the loop starts in them, their
    number for none. `loop` counts bytes.

    A block is made from the two values before it, so a loop comes out differently on each pass until it has the same
    two before it again. Most do after a pass or a few. Two of the short waves never settle: they wander for some eighty
    passes before they come round, and what is heard is not a tone but the wind, or a rush of noise. So all of the
    passes are written out, and the loop goes round where the sound itself does. A sound without a loop stops as its
    last block begins."""
    size = BLOCK_BYTES
    while not data[at + size - BLOCK_BYTES] & 1:
        size += BLOCK_BYTES
    looped = data[at + size - BLOCK_BYTES] & 2
    blocks = data[at:at + size]
    values, before, before_that = decode(blocks, 0, 0)
    if not looped:
        values = values[:-BLOCK_VALUES]
        return [v * 2 for v in values], len(values)
    passes = {(before, before_that): len(values)}       # where a pass began, by the two values before it
    for _ in range(MOST_PASSES):
        again, before, before_that = decode(blocks[loop:], before, before_that)
        values += again
        if (before, before_that) in passes:
            return [v * 2 for v in values], passes[before, before_that]
        passes[before, before_that] = len(values)
    raise ValueError('a loop that does not come round')


class Instruments:
    def __init__(self):
        self.values = []
        self.rows = []

    def add(self, data, at, loop, tuning, envelope):
        """`tuning` and `envelope` are the two bytes of each as they stand."""
        values, start = sample(data, at, loop)
        after = (values[start:] + [0, 0, 0])[:3]
        if not envelope[0] & 0x80:
            raise ValueError('an instrument without an envelope')
        self.rows.append((len(self.values) + 1, len(values), start, tuning[0] << 8 | tuning[1],
                          envelope[0] & 15, envelope[0] >> 4 & 7, envelope[1] >> 5, envelope[1] & 31))
        self.values += [0] + values + after


def song_sample(rom, n, made, places):
    made.add(block_with_length(rom, rom.u24(places.samples + n * 3)[0]), 0, rom.u16(places.loops + n * 2)[0],
             rom.bytes(places.tunings + n * 2, 2), rom.bytes(places.envelopes + n * 2, 2))


def instruments(rom):
    made = Instruments()
    fixed = block_with_length(rom, FIXED_SAMPLES)
    places = block_with_length(rom, FIXED_PLACES)
    envelopes = block_with_length(rom, FIXED_ENVELOPES)
    tunings = block_with_length(rom, FIXED_TUNINGS)
    for n in range(FIXED_INSTRUMENTS):
        at, loop = struct.unpack_from('<2H', places, n * 4)
        made.add(fixed, at - FIXED_SAMPLES_AT, loop - at, tunings[n * 2:n * 2 + 2], envelopes[n * 2:n * 2 + 2])
    for n in range(SONG_SAMPLES):
        song_sample(rom, n, made, PLACES)
    return made


def build(rom, pack):
    program = block_with_length(rom, PROGRAM)

    def table(at, size):
        return program[at - PROGRAM_AT:at - PROGRAM_AT + size]

    tracks = Tracks(table(NOTE_LENGTHS_AT, LENGTHS))
    song_rows = songs(rom, tracks)
    effect_rows = effects(rom, tracks)
    system_rows = system_sounds(program, tracks)
    pack.records('sound_events', EVENT, tracks.rows)
    pack.records('sound_songs', SONG, song_rows)
    pack.records('sound_effects', '2I', effect_rows)
    pack.numbers('system_sound_tracks', 'u32', system_rows)

    made = instruments(rom)
    pack.records('sound_instruments', INSTRUMENT, made.rows)
    pack.numbers('sound_sample_values', 's16', made.values)
    pack.numbers('note_pitches', 'u16', struct.unpack('<12H', table(NOTE_PITCHES_AT, 24)))
    pack.raw('sound_echo_filters', table(ECHO_FILTERS_AT, 32), 8)

    pack.raw('short_song_requests', rom.bytes(0xC506B9, 64), 4)
    interrupting = rom.u8(0xC506F9, 5)
    pack.numbers('songs_that_interrupt', 'u8', interrupting[:interrupting.index(0xFF) + 1])
