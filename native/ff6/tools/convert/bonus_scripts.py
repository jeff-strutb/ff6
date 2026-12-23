"""bonus_scripts.py: the bonus content's event scripts, moved to behind the game's own.

In the Game Boy Advance version they lie between others of that version. They are followed here from where they are
begun, command by command; what no command reaches is left out, and what is reached lies behind the original's scripts
in the same order without gaps, with every place written in them changed to the new one."""
import struct

SCRIPTS = 0x7A0000                      # all of them: a place in the scripts counts from here
RETURN, CALL, TITLE = 0xFE, 0xB2, 0x66
NOTHING = 0xFF                          # behind a jump that is always taken
WALK, RIDE, FIELD = 'walk', 'ride', 'field'
WORLDS = 3                              # the maps whose scripts are the world's
MAP = 0x1FF
CHOICE = 0x15                           # in a message: before each answer
MESSAGE = 0x3FFF

# Where new scripts go on in ones that the original has as well: their places there and here.
ORIGINALS = {0x2EBEA: 0x0CB25, 0x3147D: 0x14EB1, 0x31486: 0x14EBA, 0x3148F: 0x14EC3, 0x31357: 0x05EA9, 0x31361: 0x05EB3,
             0x31DF2: 0x155B0, 0x32C1C: 0x0C6AC, 0x32D57: 0x0CB95}


def lengths(*groups):
    """Bytes by command, from texts of the commands of each length."""
    return {int(command, 16): length for length, commands in groups for command in commands.split()}


FIELD_LENGTHS = lengths(
    (1, '38 39 3A 3B 45 47 49 4A 4E 4F 54 5B 5C 66 67 75 7B 82 8E 8F 90 91 92 93 94 95 96 97 9A 9D A2 A6 A8 A9 AA AB '
        'AC AD AE AF B1 BB BF DE DF E0 E1 E2 E3 E4 F7 F8 FA FB FD FE'),
    (2, '35 36 3D 3E 41 42 46 50 52 55 56 57 58 59 5A 62 63 68 77 78 7C 7D 80 81 86 87 8D 98 9B 9C A1 A7 B0 B4 B5 B8 '
        'B9 BA D0 D1 D2 D3 D4 D5 D6 D7 D8 D9 DA DB DC DD E5 E6 E7 F0 F2 F3 F4 F9'),
    (3, '37 3F 40 43 44 48 4B 4C 4D 5D 5E 5F 60 64 65 70 71 72 7E 7F 83 84 85 8B 8C BC EF F1'),
    (4, '51 53 61 79 88 89 8A 99 B2 BD E8 E9 EA EB F5 F6'),
    (5, '3C 69 7A B3 B7'),
    (6, '6A 6B 6C'))
FIELD_PLACES = {0xB2: 1, 0xB3: 2, 0xB7: 2, 0xBD: 1, 0x7A: 2}   # where in a command the place is
OBJECT_LENGTHS = lengths((2, 'C8 C9 E0 E1 E2 E3 E4 E5 E6 FA FB FC FD'), (3, 'D5'), (4, 'F9'))
WALK_LENGTHS = lengths((2, 'E0'), (3, 'C5 C6 C7 C8 C9'), (4, 'D4'), (5, 'D5'), (6, 'D2 D3'))
RIDE_LENGTHS = lengths((2, 'C0 E0'), (3, 'C1 C2 C3 C4 C5 C6 C7 C8 C9 CA CB CC CD CE CF DE'), (6, 'D2 D3'))
WALK_PLACES = {0xD4: 1, 0xD5: 2}


class Scripts:
    """The scripts found so far. `messages` are all there are, with the new ones, and `base` where the scripts go."""

    def __init__(self, rom, messages, base):
        self.rom, self.messages, self.base = rom, messages, base
        self.found = {}                 # by place: a command's length, where in it places are, and its kind
        self.answers = 0                # of the message shown last

    def bytes(self, place, size):
        return self.rom.bytes(SCRIPTS + place, size)

    def place_at(self, place):
        return int.from_bytes(self.bytes(place, 3), 'little')

    def object_places(self, start, end):
        """The places in an object's movements."""
        found = []
        while start < end:
            command = self.bytes(start, 1)[0]
            if command == 0xF9:
                found.append(start + 1)
            start += OBJECT_LENGTHS.get(command, 1)
        return found

    def field_command(self, at):
        """A command's length, where the places in it are, whether it ends the script, and what goes on behind it."""
        command, second = self.bytes(at, 2)
        if command == NOTHING:
            return 1, [], True, FIELD
        if command < 0x35:
            length = (second & 0x7F) + 2
            return length, self.object_places(at + 2, at + length), False, FIELD
        if command in (0x73, 0x74):
            width, height = self.bytes(at + 3, 2)
            return 5 + width * height, [], False, FIELD
        if command == 0xB6:
            return 1 + 3 * self.answers, [at + 1 + 3 * n for n in range(self.answers)], True, FIELD
        if 0xC0 <= command < 0xD0:
            flags = 1 + 2 * ((command & 7) + 1)
            return flags + 3, [at + flags], False, FIELD
        if command in (0x48, 0x4B):
            message = int.from_bytes(self.bytes(at + 1, 2), 'little') & MESSAGE
            self.answers = self.messages[message].count(CHOICE) or self.answers
        places = [at + FIELD_PLACES[command]] if command in FIELD_PLACES else []
        follows = FIELD
        if command in (0x6A, 0x6B):
            number, _, _, how = struct.unpack('<HBBB', self.bytes(at + 1, 5))
            if number & MAP < WORLDS:
                follows = RIDE if how & 3 == 1 else WALK
        return FIELD_LENGTHS[command], places, command in (RETURN, 0x4F, TITLE), follows

    def world_command(self, at, kind):
        command = self.bytes(at, 1)[0]
        if 0xB0 <= command < 0xC0:
            flags = 1 + 2 * ((command & 7) + 1)
            return flags + 3, [at + flags], False, kind
        if kind == RIDE:
            return 2 if command < 0x80 else RIDE_LENGTHS.get(command, 1), [], command == 0xFF, self.behind(at, kind)
        places = [at + WALK_PLACES[command]] if command in WALK_PLACES else []
        return WALK_LENGTHS.get(command, 1), places, command == 0xFF, self.behind(at, kind)

    def behind(self, at, kind):
        """A world script that loads a map goes on as one of the field's."""
        command, low, high = self.bytes(at, 3)
        return FIELD if command in (0xD2, 0xD3) and (low | high << 8) & MAP >= WORLDS else kind

    def command(self, at, kind):
        return self.field_command(at) if kind == FIELD else self.world_command(at, kind)

    def follow(self, place, kind=FIELD):
        """A new script and all that it leads to."""
        waiting = [(place, kind)]
        while waiting:
            at, kind = waiting.pop()
            while at not in ORIGINALS and at not in self.found:
                length, places, ends, next_kind = self.command(at, kind)
                self.found[at] = length, places
                waiting += [(self.place_at(where), kind) for where in places]
                if ends:
                    break
                at, kind = at + length, next_kind

    def finish(self):
        """All that were found, in one piece; from then on `moved` tells where a place is in it."""
        self.places, out, end = {}, bytearray(), 0
        for at, (length, _) in sorted(self.found.items()):
            if at < end:
                raise ValueError('two commands of the scripts lie over each other at %05X' % at)
            self.places[at] = self.base + len(out)
            out += self.bytes(at, length)
            end = at + length
        for at, (_, places) in self.found.items():
            for place in places:
                to = self.places[at] - self.base + place - at
                out[to:to + 3] = self.moved(self.place_at(place)).to_bytes(3, 'little')
        return bytes(out)

    def moved(self, place):
        return ORIGINALS[place] if place in ORIGINALS else self.places[place]
