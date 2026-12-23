"""after_the_end.py: the event scripts before and behind the ending, which let the player save the game that was won.

The original stays on the last picture for ever. The script behind it puts everybody back on the airship, with the tower
as it was before they went in, so that the game can go on from there. The ending changes for its scenes some flags that
tell who is with the party: a script before it keeps them. The patch with the bonus content brings such scripts of its
own; these are for a game without it."""
import struct

from . import bonus_japanese

NOBODY, SETZER, MEMBERS = 0x31, 9, 14
CHOICE = b'\x15'
NEW_LINE = b'\x01'

# commands of a script
PARTY, WHERE, MAKE, AWAY, PLACES_ANEW, IN_FRONT = 0x46, 0x3F, 0x3D, 0x3E, 0x45, 0x47
HEAL, REFRESH, CURE, CAME_FROM, MAP = 0x8B, 0x8C, 0x88, 0x6C, 0x6B
HIDE, SHOW, FADE_IN, FADED = 0x42, 0x41, 0x96, 0x5C
MESSAGE, BY_ANSWER, IF = 0x4B, 0xB6, 0xC0             # IF: the flag is clear, or with SET added set
SAVE, TITLE = 0x67, 0xED
FULL, KNOCKED_OUT, SET = 0x7F, 0x4000, 0x8000

# a flag that the ending changes, and the one it is kept in: those are the tower's, whose use is over by then
KEPT = ((0x2E3, 0x62), (0x2F3, 0x63), (0x2F0, 0x64), (0x3F5, 0x65), (0x2FF, 0x67))
THEY_ARE_KEPT = 0x66
ENDING_PEOPLE = (0x39A, 0x39C, 0x39D, 0x39E, 0x39F)     # who stands in the ending's scenes
ENDING_BEGINS = bytes((IF, 0x2F, 0x02))           # the jump to it: with its place, and then what is behind it
BEHIND_THAT = b'\xFE\xB0\x04'
# the three parties' ways through the tower, its switches and doors, and the last fight
TOWER_CLEAR = (0x1CC, 0x1CD, 0x2BC, 0x71, 0x67, 0x66, 0x65, 0x64, 0x63, 0x62, 0x80, 0x7F, 0xD0, 0x6AA, 0x6AB,
               *range(0x2C4, 0x2D0), 0x2BE, 0x1CE)
TOWER_SET = (0x6A5, 0x6A7, 0x6A6)
SEEN, IF_NOT_SEEN = 0x74, ((0x6AF, True), (0x6B2, False))

QUESTIONS = {
    'us': (('Save cleared game data?', ' Yes', ' No'), ('Return to the title screen\nwithout saving?', ' No', ' Yes')),
    'jp': (('クリアデータを\nセーブしますか?', ' はい', ' いいえ'),
           ('セーブしないで\nタイトルに もどりますか?', ' いいえ', ' はい')),
}
ENGLISH_LETTERS = (0x20, 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?'), (0x7F, ' ')


def questions(version):
    """The two messages, each with its two answers."""
    letters = {'us': ENGLISH_LETTERS, 'jp': bonus_japanese.LETTERS}[version]
    codes = {letter: bytes([first + n]) for first, row in letters for n, letter in enumerate(row)}
    codes['\n'] = NEW_LINE

    def written(text):
        return b''.join(codes[letter] for letter in text)

    return [b''.join((written(asked), *(NEW_LINE + CHOICE + written(answer) for answer in answers), b'\0'))
            for asked, *answers in QUESTIONS[version]]


def flag(number, on):
    return bytes((0xD0 + 2 * (number >> 8) + (not on), number & 0xFF))


def place(at):
    return at.to_bytes(3, 'little')


def copies(at, pairs):
    """Flags made like others: a script at a place."""
    out = b''
    for one, like in pairs:
        out += flag(one, False)
        out += struct.pack('<BH', IF, like) + place(at + len(out) + 8) + flag(one, True)
    return out


def people_away():
    return b''.join(flag(number, False) for number in ENDING_PEOPLE)


def before_the_ending(at, ending):
    """What is run in the ending's place, and goes on with it."""
    out = copies(at, [(kept_in, number) for number, kept_in in KEPT]) + flag(THEY_ARE_KEPT, True) + people_away()
    return out + struct.pack('<BH', IF, SET | THEY_ARE_KEPT) + place(ending)       # which is so


def script(at, first_message):
    """The script behind the ending, as it is at a place."""
    out = bytearray((PARTY, 1, PLACES_ANEW)) + people_away()
    out += struct.pack('<BH', IF, THEY_ARE_KEPT)
    given_back = copies(at + len(out) + 3, KEPT)
    out += place(at + len(out) + 3 + len(given_back)) + given_back

    out += bytes((MAKE, SETZER, PLACES_ANEW, WHERE, SETZER, 1))
    others = [n for n in range(MEMBERS) if n != SETZER]
    for n in others:
        out += bytes((WHERE, n, 0))
    out += bytes((PLACES_ANEW, IN_FRONT))
    for n in others:
        out += bytes((AWAY, n))
    out += bytes((PLACES_ANEW, HEAL, NOBODY, FULL, REFRESH, NOBODY, FULL)) + struct.pack('<BBH', CURE, NOBODY,
                                                                                       KNOCKED_OUT)
    out += struct.pack('<BHBBB', CAME_FROM, 1, 137, 197, 0)
    for number in TOWER_CLEAR:
        out += flag(number, False)
    for number in TOWER_SET:
        out += flag(number, True)
    out += struct.pack('<BH', IF, SET | SEEN) + place(at + len(out) + 6 + 2 * len(IF_NOT_SEEN))
    for number, on in IF_NOT_SEEN:
        out += flag(number, on)

    out += struct.pack('<BHBBB', MAP, 0x0DF, 8, 8, 0x40) + bytes((HIDE, NOBODY, FADE_IN, FADED))
    asks = at + len(out)
    sure = asks + 3 + 7
    leaves = sure + 3 + 7
    saves = leaves + 1
    out += struct.pack('<BH', MESSAGE, first_message) + bytes((BY_ANSWER,)) + place(saves) + place(sure)
    out += struct.pack('<BH', MESSAGE, first_message + 1) + bytes((BY_ANSWER,)) + place(asks) + place(leaves)
    out += bytes((TITLE,))
    out += struct.pack('<BHBBB', MAP, 0x300B, 16, 8, 0xC0) + bytes((SHOW, NOBODY, SAVE, TITLE))
    return bytes(out)


def add_questions(pack, version, first_message):
    blocks = pack.blocks_of('dialog_messages')
    blocks[first_message:first_message + 2] = questions(version)
    pack.change_blocks('dialog_messages', blocks)


def add_scripts(pack, at, first_message):
    """Both scripts, behind the original's in the room there is. Gives back the second's place."""
    own = pack.data('event_script')
    jumps = [n for n in range(at) if own.startswith(ENDING_BEGINS, n) and own.startswith(BEHIND_THAT, n + 6)]
    if len(jumps) != 1:
        raise ValueError('the ending does not begin where it did')
    ending = int.from_bytes(own[jumps[0] + 3:jumps[0] + 6], 'little')
    before = before_the_ending(at, ending)
    pack.put('event_script', jumps[0] + 3, place(at))
    pack.put('event_script', at, before + script(at + len(before), first_message))
    return at + len(before)
