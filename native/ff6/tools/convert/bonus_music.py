"""bonus_music.py: Gilgamesh's song of the bonus content (bonus.py), from that version's score and instruments.

There a song has any number of tracks, and a track can sound several notes at once. This one has eleven, and up to nine
notes at a time. Here a song has eight tracks of one note each, so its notes are dealt out: each goes to the track that
most of its own track's notes are on, or to the one that was silent the longest. One of the eleven only doubles the
bass, softly: it is heard wherever there is a track left for it. A tick there is a tick here.
"""
import struct
from collections import namedtuple

from . import sound

SONG, INSTRUMENTS_THERE = 0x4C8114, 0x1C41C8
BASE = 0x08000000                       # what is added to a place written in the cartridge
OLD_SONGS, OLD_INSTRUMENTS, INSTRUMENTS = 85, sound.FIXED_INSTRUMENTS + sound.SONG_SAMPLES, 26
ROOM = {'sound_songs': OLD_SONGS + 1, 'sound_instruments': OLD_INSTRUMENTS + INSTRUMENTS}
TRACKS = 8
LOOP_START, LOOP_END = 774, 14406       # ticks

# ---- the score ----

LONG_WAITS = 28, 30, 32, 36, 40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76, 78, 80, 84, 88, 90, 92, 96
WAITS = (*range(25), *LONG_WAITS)
WAIT, LAST_WAIT, GO_TO, PART, PART_END = 0x80, 0xB0, 0xB2, 0xB3, 0xB4
KEY_SHIFT, TEMPO, INSTRUMENT, VOLUME, PAN, BEND, BEND_RANGE = 0xBC, 0xBB, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1
FIRST_REPEATED = 0xBD                   # commands from here on are left out where they are the same again
LET_GO, HELD, NOTE = 0xCE, 0xCF, 0xCF   # a note's length is counted from HELD, which has none itself
MIDDLE = 64

Note = namedtuple('Note', 'start end key force track instrument volume pan detune')


def score_track(us, place, number):
    """A track's notes, up to where it goes back; and its changes of the tempo."""
    notes, tempos, held = [], [], {}
    state = {KEY_SHIFT: 0, INSTRUMENT: 0, VOLUME: 0, PAN: MIDDLE, BEND: MIDDLE, BEND_RANGE: 2}
    time, command, key, force, back = 0, 0, 0, 0, None
    while True:
        byte = us.u8(place)[0]
        if byte >= 0x80:
            command = byte if byte >= FIRST_REPEATED else command
            place += 1
        else:
            byte = command
        if byte <= LAST_WAIT:
            time += WAITS[byte - WAIT]
        elif byte == GO_TO:
            break
        elif byte == PART:
            back, place = place + 4, us.u32(place)[0] - BASE
        elif byte == PART_END:
            if back is not None:
                back, place = None, back
        elif byte >= LET_GO:
            values = []
            while len(values) < 3 and us.u8(place)[0] < 0x80:
                values.append(us.u8(place)[0])
                place += 1
            key = values[0] if values else key
            if byte == LET_GO:
                at = held.pop(key)
                notes[at] = notes[at]._replace(end=time)
                continue
            force = values[1] if len(values) > 1 else force
            end = time + WAITS[byte - NOTE] + (values[2] if len(values) > 2 else 0)
            if byte == HELD:
                held[key] = len(notes)
            detune = ((state[BEND] - MIDDLE) * state[BEND_RANGE] * 61 + 128) // 256     # 64ths of a semitone in 256ths
            notes.append(Note(time, end, key, force, number, state[INSTRUMENT], state[VOLUME], state[PAN], detune))
        else:
            value = us.u8(place)[0]
            place += 1
            if byte == TEMPO:
                tempos.append((time, value))
            elif byte in state:
                state[byte] = value
            else:
                raise ValueError('an unknown command in the song: %02X' % byte)
    if time != LOOP_END or held:
        raise ValueError('a track of the song does not end where it did')
    return notes, tempos


# ---- the instruments ----

BY_KEY, SPLIT, OWN_WAVE = 0x80, 0x40, 0x03      # kinds: another one for each key, or for each range of keys; 32 values
OWN_PAN, OWN_PAN_MIDDLE = 0x80, 0xC0
LOOPED = 0x4000
MIDDLE_KEY = 60
FRAMES_A_SECOND = 32000                 # what a pitch of 4096 plays of a sample: NSHVC_SOUND_HZ
WAVE_RATE = 4186 * 1024                 # of the 32 values at the middle key
WAVE_SOFTER = 5                         # than the others, by the machine
# attack, decay and the level it falls to there, and the envelope here
ENVELOPES = {(255, 0, 255): (15, 0, 7, 0), (64, 0, 255): (9, 0, 7, 0), (255, 235, 103): (15, 2, 2, 0),
             (255, 235, 154): (15, 2, 4, 0), (0, 0, 15): (15, 0, 7, 0)}


class Instruments:
    """The new ones, in the order they are asked for."""

    def __init__(self, us, pitches, values_before):
        self.us, self.pitches, self.before = us, pitches, values_before
        self.values, self.rows, self.numbers, self.sounds = [], [], {}, {}

    def of(self, instrument, key):
        """The number of what an instrument plays for a key, how far the note is from that key, the note's own key, and
        its place between left and right."""
        place = INSTRUMENTS_THERE + 12 * instrument
        kind, _, _, pan = self.us.u8(place, 4)
        pan = 0
        if kind & (BY_KEY | SPLIT):
            others, keys = (at - BASE for at in self.us.u32(place + 4, 2))
            place = others + 12 * (key if kind & BY_KEY else self.us.u8(keys + key)[0])
        if kind & BY_KEY:
            _, key, _, pan = self.us.u8(place, 4)
            pan = (pan - OWN_PAN_MIDDLE) * 2 if pan & OWN_PAN else 0
        data = self.us.u8(place, 12)
        what = data[0], bytes(data[4:11])
        if what not in self.numbers:
            self.numbers[what] = self.add(data[0], struct.unpack('<I', what[1][:4])[0] - BASE, data[8:11])
        number, further = self.numbers[what]
        return number, key + further, pan, data[0] == OWN_WAVE

    def sound(self, kind, place):
        """Where a sample's values are here, how many, where it loops, and its rate at the middle key in 1024ths."""
        if kind == OWN_WAVE:
            values = [(2 * n - 15) * 2184 for byte in self.us.u8(place, 16) for n in (byte >> 4, byte & 15)]
            loop, rate = 0, WAVE_RATE
        else:
            _, marks, rate, loop, length = struct.unpack('<2H3I', self.us.bytes(place, 16))
            values = [n * 256 for n in struct.unpack('<%db' % length, self.us.bytes(place + 16, length))]
            loop = loop if marks & LOOPED else length
        start = self.before + len(self.values) + 1
        self.values += [0] + values + (values[loop:] + [0, 0, 0])[:3]
        return start, len(values), loop, rate

    def add(self, kind, place, envelope):
        if place not in self.sounds:
            self.sounds[place] = self.sound(kind, place)
        *where, rate = self.sounds[place]

        def tuning(further):
            """In 65536ths, with a note so many semitones further than its key."""
            octave, semitone = divmod(MIDDLE_KEY + further, 12)
            whole = 1024 * FRAMES_A_SECOND * self.pitches[semitone] << octave
            return ((rate << 32) + whole // 2) // whole

        further = min(range(-MIDDLE_KEY, 36), key=lambda n: abs(tuning(n) - 65536))
        self.rows.append((*where, tuning(further) & 0xFFFF, *ENVELOPES[tuple(envelope)]))
        return OLD_INSTRUMENTS + len(self.rows) - 1, further


# ---- its notes on eight tracks ----

BASS_DOUBLED = 3                        # the track there that is left out where there is no room
HOMES = 0, 3, 4, 7, 5, 6, 1, 2, 7, 7, 7     # the effects take the last four from the song: what matters most is before
LONGEST = 255                           # ticks of an event
LET_GO_BEFORE = 2                       # so many ticks before a note's end it is let go
NOTE_OF_OCTAVE_0 = 10
FULL = 255


def dealt(notes):
    """The notes of each of the eight tracks."""
    tracks = [[] for _ in range(TRACKS)]
    for note in sorted((note for note in notes if note.track != BASS_DOUBLED), key=lambda note: note.start):
        free = [n for n, own in enumerate(tracks) if not own or own[-1].end <= note.start]
        home = HOMES[note.track]
        tracks[home if home in free else min(free, key=lambda n: tracks[n][-1].end if tracks[n] else 0)].append(note)
    for note in notes:
        if note.track == BASS_DOUBLED:
            if note.start < LOOP_START < note.end:
                note = note._replace(end=LOOP_START)
            for own in reversed(tracks):
                if all(other.end <= note.start or note.end <= other.start for other in own):
                    own.append(note)
                    own.sort(key=lambda one: one.start)
                    break
    return tracks


def loudness(note, own_pan, soft):
    """Volume, and place between left and right, of a note: both sides as they are there, put together again."""
    right = note.force * note.volume * (2 * note.pan) * (128 + own_pan)
    left = note.force * note.volume * (255 - 2 * note.pan) * (127 - own_pan)
    both = left + right
    volume = (both + (1 << 21)) >> 22
    return max(1, volume // WAVE_SOFTER if soft else min(volume, 127)), (right * FULL + both // 2) // both


class Track:
    """The events of one track, as rows of a kind, a value and ticks."""

    def __init__(self):
        self.rows, self.time, self.known = [], 0, {}

    def add(self, kind, value=0, ticks=0):
        self.rows.append((kind, value & 0xFF, ticks))

    def last(self, kind, until, stops):
        """Lets time pass with a rest or a tie, with something to do at some of the `stops`."""
        while self.time < until:
            to = min([until, self.time + LONGEST] + [at for at in stops if self.time < at])
            self.add(kind, 0, to - self.time)
            self.time = to
            for own, value in stops.get(to, ()):
                self.add(own, value)

    def know(self, kind, value):
        if self.known.get(kind) != value:
            self.known[kind] = value
            self.add(kind, value)


def track_events(notes, instruments, tempos):
    """A track's events, and the number of the one it goes back to."""
    track, loop = Track(), None
    stops = {at: [('TEMPO', value)] for at, value in tempos}
    for own, value in stops.pop(0, ()):
        track.add(own, value)
    marks = [LOOP_START, LOOP_END]
    for n, note in enumerate([*notes, None]):
        start = note.start if note else LOOP_END
        if loop is None and start >= LOOP_START:
            track.last('REST', LOOP_START, stops)
            loop, track.known = len(track.rows), {}
        track.last('REST', start, stops)
        if note is None:
            break
        until = min([note.end + LET_GO_BEFORE] + [other.start for other in notes[n + 1:n + 2]]
                    + [at for at in marks if note.start < at])
        number, key, own_pan, soft = instruments.of(note.instrument, note.key)
        volume, pan = loudness(note, own_pan, soft)
        octave, semitone = divmod(key + NOTE_OF_OCTAVE_0, 12)
        for kind, value in (('INSTRUMENT', number), ('VOLUME', volume), ('PAN', pan), ('DETUNE', note.detune),
                            ('OCTAVE', octave)):
            track.know(kind, value)
        first = min([until, note.start + LONGEST] + [at for at in stops if note.start < at])
        track.add('NOTE', semitone, first - note.start)
        track.time = first
        for own, value in stops.get(first, ()):
            track.add(own, value)
        track.last('TIE', until, stops)
    return track.rows, loop


def build(pack, us):
    count = us.u8(SONG)[0]
    notes, tempos = [], []
    for number, place in enumerate(us.u32(SONG + 8, count)):
        own, changes = score_track(us, place - BASE, number)
        notes += own
        tempos += changes

    pitches = struct.unpack('<12H', pack.data('note_pitches'))
    instruments = Instruments(us, pitches, len(pack.data('sound_sample_values')) // 2)
    first = len(pack.data('sound_events')) // struct.calcsize('<' + sound.EVENT)
    events, starts = [], []
    for number, own in enumerate(dealt(notes)):
        starts.append(first + len(events))
        begin = [('ECHO_VOLUME', 0, 0)] if number == 0 else []
        rows, loop = track_events(own, instruments, tempos if number == 0 else [])
        events += [(0, sound.KINDS.index(kind), value, ticks, 0, 0) for kind, value, ticks in begin + rows]
        events.append((starts[-1] + len(begin) + loop, sound.KINDS.index('JUMP'), 0, 0, 0, 0))
    if len(instruments.rows) != INSTRUMENTS:
        raise ValueError('the song has %d instruments' % len(instruments.rows))

    def add(name, form, rows):
        pack.add(name, b''.join(struct.pack('<' + form, *row) for row in rows))

    add('sound_events', sound.EVENT, events)
    add('sound_songs', sound.SONG, [[*starts, *starts, OLD_INSTRUMENTS]])
    add('sound_instruments', sound.INSTRUMENT, instruments.rows)
    pack.add('sound_sample_values', struct.pack('<%dh' % len(instruments.values), *instruments.values))
