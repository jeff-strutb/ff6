"""event_writer.py: writing event scripts of our own: their commands by name, places by label, and messages as text.

A script is begun at the place where it will stand. What refers to a label that comes later is filled in at the end.
"""
import struct

from . import bonus_words as words

NEW_LINE, NEW_PAGE, CHOICE, QUARTERS, BY_ITSELF = b'\x01', b'\x13', b'\x15', b'\x11', b'\x12'
PAGE_LINES, LINE_DOTS = 4, 220
SET = 0x8000
BELOW, BARE = 0x8000, 0x4000

LEADER, CAMERA = 0x31, 0x30             # among the numbers of objects
UP, RIGHT, DOWN, LEFT = range(4)
END = 0xFF


# ---- what an object does ----

def walk(way, tiles):
    """A straight walk, as many commands as it takes."""
    out = b''
    while tiles:
        some = min(tiles, 8)
        out += bytes((0x80 | (some - 1) << 2 | way,))
        tiles -= some
    return out


def face(way):
    return bytes((0xCC + way,))


def speed(number):
    return bytes((0xC0 + number,))


def rest(turns):
    """A turn is four frames."""
    return bytes((0xE0, turns))


def put(x, y):
    return bytes((0xD5, x, y))


def pose(number):
    return bytes((number,))


def over_again(moves):
    """The same moves for ever."""
    if len(moves) > 0xFF:
        raise ValueError('too long a round')
    return moves + bytes((0xFC, len(moves)))


SHOW, HIDE, JUMP, JUMP_HIGH = b'\xD0', b'\xD1', b'\xDC', b'\xDD'
UP_RIGHT, DOWN_RIGHT, DOWN_LEFT, UP_LEFT = b'\xA0', b'\xA1', b'\xA2', b'\xA3'


# ---- the script ----

class Writer:
    def __init__(self, at, first_message, widths):
        self.at, self.first_message, self.widths = at, first_message, widths
        self.out = bytearray()
        self.labels, self.wanted, self.timers = {}, [], []
        self.texts, self.names = [], 0
        self.below = False              # whether the texts that follow have their window at the bottom
        self.bare = False               # or no window at all

    def label(self, name):
        if name in self.labels:
            raise ValueError('two labels of the name ' + name)
        self.labels[name] = self.at + len(self.out)

    def own_label(self):
        self.names += 1
        return '.%d' % self.names

    def do(self, *command):
        for part in command:
            self.out += bytes((part,)) if isinstance(part, int) else part

    def to(self, label):
        """The place of a label, as an operand; a number is a place already."""
        if isinstance(label, int):
            self.do(label.to_bytes(3, 'little'))
        else:
            self.wanted.append((len(self.out), label))
            self.do(b'\0\0\0')

    def timer_leads_to(self, label, flags):
        """The same with a timer's flags in the bits above the place."""
        self.timers.append((len(self.out), label, flags))
        self.do(b'\0\0\0')

    def finish(self):
        for at, label in self.wanted:
            self.out[at:at + 3] = self.labels[label].to_bytes(3, 'little')
        for at, label, flags in self.timers:
            if self.labels[label] >> 18:
                raise ValueError('too far for a timer: ' + label)
            self.out[at:at + 3] = (self.labels[label] | flags << 16).to_bytes(3, 'little')
        return bytes(self.out)

    # ---- its course ----

    def flag(self, number, on=True):
        self.do(0xD0 + 2 * (number >> 8) + (not on), number & 0xFF)

    def when(self, number, label, on=True):
        """On to a label if a flag is set, or if it is not."""
        self.do(0xC0, struct.pack('<H', number | (SET if on else 0)))
        self.to(label)

    def go(self, label):
        """The answer is always 0 when nothing has been asked."""
        self.do(0xB6)
        self.to(label)

    def call(self, label):
        self.do(0xB2)
        self.to(label)

    def back(self):
        self.do(0xFE)

    def frames(self, count):
        self.do(0xB4, count)

    def quarters(self, count):
        self.do(0xB5, count)

    # ---- people ----

    def move(self, number, *moves, wait=True):
        script = b''.join(moves) + bytes((END,))
        if len(script) > 0x7F:
            raise ValueError('too many moves at once')
        self.do(number, len(script) | (0x80 if wait else 0), script)

    def until_done(self, number):
        """Holds the script until somebody's moves are over: he would go on with them on the next map."""
        self.do(0x35, number)

    def appears(self, *numbers):
        for number in numbers:
            self.do(0x3D, number, 0x41, number)

    def goes(self, *numbers):
        for number in numbers:
            self.do(0x42, number, 0x3E, number)

    def rounds(self, number, left, right, rests, looks):
        """Up and down between two columns; at the right one he looks somewhere."""
        self.do(0xFC, number, left, right, *rests, looks)

    def watch(self, number, sight, hearing, seen=0, heard=0):
        self.do(0xEC, number, sight, hearing)
        self.to(seen)
        self.to(heard)

    def watch_ends(self, number):
        self.do(0xED, number)

    def map(self, number, x, y, facing, name=False):
        """Another map, with its entrance script, still in the dark."""
        self.do(0x6B, struct.pack('<H', number | (facing << 4 | (8 if name else 0)) << 8), x, y, 0xC0)

    # ---- words ----

    def letters(self, text):
        out = b''
        for page in text.split('\f'):
            lines = 0
            for line in page.split('\n'):
                lines += self.lines_of(line)
            if lines > PAGE_LINES:
                raise ValueError('more than a page: ' + page)
            out += (NEW_PAGE if out else b'') + NEW_LINE.join(words.codes(line, 'us') for line in page.split('\n'))
        return out

    def lines_of(self, line):
        """How many lines of the window the game makes of one."""
        def wide(word):
            return sum(self.widths[code] for code in words.codes(word, 'us'))

        count, used = 1, 0
        for word in line.split(' '):
            if used and used + wide(' ' + word) > LINE_DOTS:
                count, used = count + 1, 0
            used += wide(' ' + word) if used else wide(word)
        return count

    def message(self, data):
        self.texts.append(data + b'\0')
        return self.first_message + len(self.texts) - 1

    def window(self, message):
        return struct.pack('<H', message | (BELOW if self.below else 0) | (BARE if self.bare else 0))

    def say(self, text):
        """A text of our own, or a message the game has, by number."""
        number = text if isinstance(text, int) else self.message(self.letters(text))
        self.do(0x4B, self.window(number))

    def shout(self, text, quarters):
        """One that goes away by itself, while everything goes on."""
        number = self.message(self.letters(text) + QUARTERS + bytes((quarters,)) + BY_ITSELF)
        self.do(0x48, self.window(number))

    def ask(self, question, *answers):
        """A question, or none, and pairs of an answer and the label it leads to."""
        lines = [self.letters(question)] if question else []
        lines += [CHOICE + words.codes(' ' + answer, 'us') for answer, _ in answers]
        if len(lines) > PAGE_LINES:
            raise ValueError('more answers than lines')
        self.do(0x4B, self.window(self.message(NEW_LINE.join(lines))), 0xB6)
        for _, label in answers:
            self.to(label)
