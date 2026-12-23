"""bonus_scripts.py: the bonus content's event scripts, moved to behind the game's own.

In the patched cartridge they lie far behind the others. They are followed here from where they are begun, command by
command, so that every place written in them can be moved too; what no command reaches is left out."""
import struct

from .field_events import SCRIPTS

OWN_SCRIPTS = 0x2FE00                   # from here on no script is the original's
# where the stretches of new scripts begin, and their bytes
STRETCHES = ((0x2FE20, 0x140), (0x270000, 0x4130), (0x35F000, 0x90))
AFTER_THE_END = 0x273625                # asks whether to save the game when it is over
RETURN = 0xFE
NOTHING = 0xFF                          # behind a jump that is always taken
WALK, RIDE, FIELD = 'walk', 'ride', 'field'
WORLDS = 3                              # the maps whose scripts are the world's
MAP = 0x1FF
CHOICE = 0x15                           # in a message: before each answer

# Commands of the original's scripts that lead to new ones, with how many answers they have.
CHANGED = ((0x077E4, 2), (0x08CE7, 2), (0x14E56, 2), (0x14ECC, 0), (0x178CE, 2), (0x178E3, 0), (0x1796D, 0),
           (0x219E8, 0), (0x22042, 0))
OWN_MESSAGES, MESSAGES = 0xF20, 3084    # the first new message's number, there and with us
MESSAGE = 0x3FFF
# The patch has the Excalipoor in the bag while an event flag is set. With us it is a thing like others: the commands
# that set and clear the flag become our own two, which give or take one of the new items, here the first.
POOR_FLAG, POOR = 0xE4, {0xD2: 0x66, 0xD3: 0x68}


def lengths(*groups):
    """Bytes by command, from texts of the commands of each length."""
    return {int(command, 16): length for length, commands in groups for command in commands.split()}


FIELD_LENGTHS = lengths(
    (1, '38 39 3A 3B 45 47 49 4A 4E 4F 54 5B 5C 67 75 7B 82 8E 8F 90 91 92 93 94 95 96 97 9A 9D A2 A6 A8 A9 AA AB AC AD '
        'AE AF B1 BB BF DE DF E0 E1 E2 E3 E4 ED F7 F8 FA FB FD FE'),
    (2, '35 36 3D 3E 41 42 46 50 52 55 56 57 58 59 5A 62 63 77 78 7C 7D 80 81 86 87 8D 98 9B 9C A1 A7 B0 B4 B5 B8 B9 '
        'BA D0 D1 D2 D3 D4 D5 D6 D7 D8 D9 DA DB DC DD E5 E6 E7 F0 F2 F3 F4 F9'),
    (3, '37 3F 40 43 44 48 4B 4C 4D 5D 5E 5F 60 64 65 70 71 72 7E 7F 84 85 8B 8C BC EF F1'),
    (4, '51 53 61 79 88 89 8A 99 B2 BD E8 E9 EA EB F5 F6'),
    (5, '3C 69 7A B3 B7'),
    (6, '6A 6B 6C'))
FIELD_PLACES = {0xB2: 1, 0xB3: 2, 0xB7: 2, 0xBD: 1, 0x7A: 2}   # where in a command the place is
OBJECT_LENGTHS = lengths((2, 'C8 C9 E0 E1 E2 E3 E4 E5 E6 FA FB FC FD'), (3, 'D5'), (4, 'F9'))
WALK_LENGTHS = lengths((2, 'E0'), (3, 'C5 C6 C7 C8 C9'), (4, 'D4'), (5, 'D5'), (6, 'D2 D3'))
RIDE_LENGTHS = lengths((2, 'C0 E0'), (3, 'C1 C2 C3 C4 C5 C6 C7 C8 C9 CA CB CC CD CE CF DE'), (6, 'D2 D3'))
WALK_PLACES = {0xD4: 1, 0xD5: 2}


def moved(place, base):
    """Where a place of the patched cartridge's scripts is in ours."""
    for start, size in STRETCHES:
        if start <= place < start + size:
            return base + place - start
        base += size
    return place


def moved_message(number):
    return number if number < OWN_MESSAGES else number - OWN_MESSAGES + MESSAGES


class Scripts:
    """The scripts found so far, and what they say."""

    def __init__(self, more, messages, base):
        self.more, self.messages, self.base = more, messages, base
        self.out = bytearray([RETURN]) * sum(size for _, size in STRETCHES)
        self.seen = set()
        self.answers = 0                # of the message shown last

    def bytes(self, place, size):
        return self.more.bytes(SCRIPTS + place, size)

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
            message = moved_message(int.from_bytes(self.bytes(at + 1, 2), 'little') & MESSAGE)
            self.answers = self.messages[message].count(CHOICE) or self.answers
        places = [at + FIELD_PLACES[command]] if command in FIELD_PLACES else []
        follows = FIELD
        if command in (0x6A, 0x6B):
            number, _, _, how = struct.unpack('<HBBB', self.bytes(at + 1, 5))
            if number & MAP < WORLDS:
                follows = RIDE if how & 3 == 1 else WALK
        return FIELD_LENGTHS[command], places, command in (RETURN, 0x4F, 0xED), follows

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

    def write(self, at, length, places, kind=FIELD):
        """A command of ours, with its places and its message moved."""
        data = bytearray(self.bytes(at, length))
        if kind == FIELD and data[0] in POOR and data[1] == POOR_FLAG:
            data[:] = POOR[data[0]], 0
        if kind == FIELD and data[0] in (0x48, 0x4B):
            word = data[1] | data[2] << 8
            data[1:3] = (word & ~MESSAGE | moved_message(word & MESSAGE)).to_bytes(2, 'little')
        for place in places:
            data[place - at:place - at + 3] = moved(self.place_at(place), self.base).to_bytes(3, 'little')
        return data

    def follow(self, place, kind=FIELD):
        """A new script and all that it leads to."""
        waiting = [(place, kind)]
        while waiting:
            at, kind = waiting.pop()
            while at >= OWN_SCRIPTS and at not in self.seen:
                self.seen.add(at)
                length, places, ends, next_kind = self.command(at, kind)
                to = moved(at, 0)
                self.out[to:to + length] = self.write(at, length, places, kind)
                waiting += [(self.place_at(where), kind) for where in places]
                if ends:
                    break
                at, kind = at + length, next_kind

    def changed(self, at, answers):
        """A command of the original's scripts as it is now."""
        self.answers = answers
        length, places, _, _ = self.field_command(at)
        for where in places:
            self.follow(self.place_at(where))
        return self.write(at, length, places)
