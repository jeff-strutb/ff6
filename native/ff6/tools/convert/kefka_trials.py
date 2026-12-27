"""kefka_trials.py: the three battles in which Kefka tries his new magic on prisoners, and Kefka as a fighter.

The first are two Returners, the second the captain of Narshe's guards, the third the Yeti. The captain can fall to the
poison once it takes hold. The others hold out at one hit point for the finishing spell
(src/battle/damage_results.c), and what is said in the battle tells which spell it is. Nothing is won but the battle.

They take the places of monsters, battles and texts that the original has room for and never uses, and those of
kefka_monsters.py.
"""
import struct

from . import bonus_words as words, kefka_monsters as monsters
from .battle_script import SCRIPT_END, STEP_BYTES

MONSTER = struct.Struct('<3I4H20B')
PICTURE = struct.Struct('<IH34x')
NAME_LETTERS = 10

RETURNER, CAPTAIN, YETI = 55, 64, monsters.YETI  # damage_results.c knows them by these numbers
WITH_RETURNERS, WITH_CAPTAIN, WITH_YETI = 563, 564, 565
FIRST_TEXT = 160
OWN_COLOURS = {RETURNER: 657, YETI: 659, CAPTAIN: 661}       # sets that no picture has

FIRE, BOLT, POISON, BIO, CURE = 0, 2, 3, 8, 0x2D
ELEMENT_BOLT, ELEMENT_POISON = 0x04, 0x08
STATE_POISON, STATE_WOUND = 0x04, 0x80
NOTHING, EMPTY = 0xFF, 0x1FF

# ---- Kefka ----

KEFKA_FIGURES, KEFKA_LEVEL = 0x28, 12           # the first is CHARACTER_KEFKA (src/battle/battle_flow.h)
FIGHT, ITEM, MAGIC = 0, 1, 2
FLAIL, LEATHER_HAT, LEATHER_ARMOR = 0x44, 0x69, 0x84
KEFKA_STARTS = bytes((
    45, 16, FIGHT, MAGIC, NOTHING, ITEM,        # hit and magic points, commands
    27, 32, 25, 40, 10, 42, 30, 6, 9,           # vigor, speed, stamina, magic; attack, defences, evasions
    FLAIL, NOTHING, LEATHER_HAT, LEATHER_ARMOR, NOTHING, NOTHING, 0, 0, 0))
POTION, TINCTURE = 0xE9, 0xEB
HIS_FIGHT, FIGHTS_NAME = 'Stab', 31      # NAME_KEFKAS_FIGHT (src/data/btlgfx_targets_tables.h)
HIS_COMMANDS = 'Laugh', 'Statues', 'Draw', ''    # NAME_LAUGH and on

# ---- the monsters' scripts ----

BATTLE, SPECIAL = 0xEE, 0xEF
ITSELF = 0x36


def one_of(*attacks):
    return (0xF0, *attacks)


def message(number):
    return (0xF3, FIRST_TEXT + number, 0)


def once(bit):
    """The rest of a part is carried out one time in the battle."""
    return (0xFC, 0x15, 0, bit), (0xF9, 1, 0, bit)


def struck_by_command(command):
    return (0xFC, 0x01, command, command)


def struck_by(attack):
    return (0xFC, 0x02, attack, attack)


def nearly_down(steps):
    """No more than so many times 128 hit points."""
    return (0xFC, 0x06, ITSELF, steps)


def not_yet(bit):
    return (0xFC, 0x15, 0, bit)


PAUSE, PART_END, END = (0xFD,), (0xFE,), (0xFF,)


def says(number, *conditions):
    asked, noted = once(number)
    return (asked, *conditions, noted, message(number), PART_END)


# What is said, a line at a time.
TEXTS = (
    ('RETURNER: You\'ll pay for this,', 'Kefka!'),
    ('KEFKA: Hitting? How COMMON!', 'I came down here to use Bolt!'),
    ('KEFKA: Still on your feet?', 'Then have another Bolt!'),
    ('RETURNER: Aaargh!', 'M…magic!?'),
    ('CAPTAIN: Draw your sword!', 'KEFKA: I prefer Poison!'),
    ('KEFKA: No, no! I want to', 'see what Poison does!'),
    ('KEFKA: He can hardly stand!', 'Now for the Poison!'),
    ('CAPTAIN: My sword…', 'I can\'t feel my fingers!'),
)
YETIS_TEXTS = (
    ('KEFKA: Phew! What a stench!', 'Down, you flea-bitten rug!'),
    ('KEFKA: Poison not good enough?', 'Then have a dose of Bio!'),
    ('KEFKA: Still alive? How RUDE!', 'Bio will put a stop to that!'),
    ('KEFKA: Paws off my cape!', 'It\'s worth more than YOU are!'),
)


def it_says(number, *conditions, counter=()):
    asked, noted = once(number)
    return (asked, *conditions, noted, message(len(TEXTS) + number), *counter, PART_END)


SCRIPTS = {                             # for its turns, and for when it was struck
    RETURNER: ((*says(0), one_of(BATTLE, BATTLE, SPECIAL), PAUSE, (BATTLE,), END),
               (*says(3, struck_by(BOLT)), *says(2, not_yet(3), nearly_down(1)),
                *says(1, not_yet(3), struck_by_command(FIGHT)), END)),
    CAPTAIN: ((*says(4), one_of(BATTLE, BATTLE, SPECIAL), PAUSE, one_of(BATTLE, SPECIAL, SPECIAL), END),
              (*says(7, struck_by(POISON)), *says(6, not_yet(7), nearly_down(1)),
               *says(5, not_yet(7), struck_by_command(FIGHT)), END)),
    # The beast breaks out. Its first nonlethal dose of Bio provokes one
    # immediate counterattack. A finishing blow must never invite a counter.
    YETI: (
        (*it_says(0), (BATTLE,), PAUSE, one_of(BATTLE, SPECIAL, SPECIAL), PAUSE, (BATTLE,), PAUSE, (SPECIAL,), END),
        ((0xFC, 0x12, 0, 0), PART_END,
         *it_says(3, struck_by(BIO), counter=((SPECIAL,),)),
         *it_says(2, not_yet(3), nearly_down(2)), *it_says(1, struck_by(POISON)), END)),
}


def monster(like, guards, hp, level, speed, attack, defence, magic_defence, weak, special):
    """A record: the weapon a blow looks like, and the rest, are another monster's."""
    record = list(MONSTER.unpack(like))
    record[0:7] = guards, 0, 0, hp, 0, 0, 0
    record[7:16] = level, speed, attack, 100, 0, 0, defence, magic_defence, 0
    record[16:19] = 0, 0, weak
    record[20] = special
    record[24] = 0x08 | 0x10 | 0x20 | 0x80      # no running, scanning, sketching, controlling
    return MONSTER.pack(*record)


GUARD, NARSHES_MARSHAL, UMARO = 0, 100, 272
ONE_AND_A_HALF_BLOWS, TWO_BLOWS = 0x20, 0x21    # how hard the special attack is
MONSTERS = {                            # what it is like, its name and its figures
    RETURNER: (GUARD, 'Returner', dict(
        hp=260, level=8, speed=22, attack=9, special=ONE_AND_A_HALF_BLOWS, defence=100, magic_defence=130,
        weak=ELEMENT_BOLT, guards=STATE_WOUND)),
    CAPTAIN: (NARSHES_MARSHAL, 'Captain', dict(
        hp=940, level=10, speed=24, attack=15, special=ONE_AND_A_HALF_BLOWS, defence=120, magic_defence=135,
        weak=ELEMENT_POISON, guards=STATE_WOUND)),
    YETI: (UMARO, 'Yeti', dict(
        hp=1120, level=11, speed=26, attack=16, special=TWO_BLOWS, defence=120, magic_defence=135,
        weak=0, guards=STATE_WOUND | STATE_POISON)),
}

# ---- the battles ----

COMMON_SONG, STRONG_SONG = 0, 1
SONG_GOES_ON = None                     # what plays on the map is not interrupted
BATTLES = {                             # who is in it, how they stand, and the song
    WITH_RETURNERS: ((RETURNER, RETURNER), (1, 3, 0, 0x18, 0x48, 0x58, 0x60), COMMON_SONG),
    WITH_CAPTAIN: ((CAPTAIN,), (0, 1, 0, 0x30, 0x40), COMMON_SONG),
    WITH_YETI: ((YETI,), (0, 1, 0, 0x30, 0x40), STRONG_SONG),
}


# The colours of their own, by number, of the sixteen a picture has. All the others are those of the monster it is like:
# only the Returners' leather, the captain's white cloak and the Yeti's fur differ, not metal, skin or outlines.
OTHER_COLOURS = {
    RETURNER: {2: (27, 24, 20), 15: (22, 18, 14), 4: (15, 12, 10), 5: (11, 9, 8), 11: (9, 7, 6), 8: (7, 5, 5),
               13: (5, 4, 3)},
    CAPTAIN: {2: (31, 31, 31), 15: (30, 30, 31), 4: (26, 26, 28), 5: (21, 21, 24), 11: (17, 17, 21), 8: (13, 13, 17),
              13: (9, 9, 13)},
    YETI: {2: (27, 25, 22), 3: (22, 20, 17), 4: (18, 16, 14), 5: (15, 13, 11), 6: (12, 10, 9), 7: (10, 8, 7),
            8: (8, 6, 6), 9: (6, 5, 4), 10: (4, 3, 3)},
}


def recoloured(colours, others):
    out = list(colours)
    for number, (red, green, blue) in others.items():
        out[number] = red | green << 5 | blue << 10
    return out


def put_monster(pack, number, like):
    """All that a monster has beside its record is another's."""
    for name in ('monster_attack_looks', 'monster_foot_offsets', 'enemy_attack_names'):
        size, _ = pack.shape(name)
        pack.put(name, number, pack.data(name)[like * size:(like + 1) * size])
    for name in ('monster_loot', 'sketch_attacks', 'control_attacks'):
        size, _ = pack.shape(name)
        pack.put(name, number, bytes((BATTLE if name == 'sketch_attacks' else NOTHING,)) * size)
    pack.put('monster_name_kinds', number, struct.pack('<H', number))

    size, _ = pack.shape('enemy_pictures')
    picture = bytearray(pack.data('enemy_pictures')[like * size:(like + 1) * size])
    if number in OWN_COLOURS:
        first = struct.unpack_from('<H', picture, 4)[0]
        colours = struct.unpack_from('<16H', pack.data('enemy_palette_colours'), first * 16)
        colours = recoloured(colours, OTHER_COLOURS[number])
        pack.put('enemy_palette_colours', OWN_COLOURS[number], struct.pack('<16H', *colours))
        struct.pack_into('<H', picture, 4, OWN_COLOURS[number])
    pack.put('enemy_pictures', monsters.picture_of(number), picture)


def put_script(pack, number, scripts):
    starts = []
    for script in scripts:
        starts.append(pack.shape('script_steps')[1])
        steps = b''.join(bytes(step).ljust(STEP_BYTES, b'\0') for step in script)
        if steps[-STEP_BYTES] != SCRIPT_END:
            raise ValueError('a script without an end')
        pack.add('script_steps', steps)
    pack.put('monster_scripts', number, struct.pack('<2H', *starts))


def put_battle(pack, number, monsters, places, song, party=None):
    present = (1 << len(monsters)) - 1
    who = (*monsters, *(EMPTY,) * (6 - len(monsters)))
    pack.put('formation_records', number, struct.pack('<6H2B', *who, present, 0))
    pack.put('battle_formations', number, bytes(places).ljust(pack.shape('battle_formations')[0], b'\0'))
    # face to face; no tune of a win; nobody runs; not noted; without a word at the start
    record = (1, 0, 1, 1, 1, party is not None, party or 0, 1, 1, 1, song is SONG_GOES_ON, song or 0)
    pack.put('battle_records', number, bytes(record))


def said(lines):
    if any(len(line) > words.SAID_LETTERS + 2 for line in lines):
        raise ValueError('a line is too long: ' + ' / '.join(lines))
    return words.NEW_LINE.join(words.menu_codes(line, 'us') + words.READ for line in lines) + b'\0'


def build(packs):
    for pack in packs:
        size, _ = pack.shape('monster_records')
        for number, (like, _, figures) in MONSTERS.items():
            pack.put('monster_records', number,
                     monster(pack.data('monster_records')[like * size:(like + 1) * size], **figures))
            put_monster(pack, number, like)
            put_script(pack, number, SCRIPTS[number])
        for number, battle in BATTLES.items():
            put_battle(pack, number, *battle)
        pack.put('character_starts', KEFKA_FIGURES, KEFKA_STARTS)
        # In Japanese it stays what everybody's is called.
        size, _ = pack.shape('command_names')
        pack.put('command_names', FIGHTS_NAME, pack.data('command_names')[FIGHT * size:(FIGHT + 1) * size])
    english = packs[0]
    letters, _ = english.shape('command_names')
    english.put('command_names', FIGHTS_NAME, words.menu_codes(HIS_FIGHT, 'us').ljust(letters, b'\xff'))
    for pack in packs:
        size, _ = pack.shape('command_names')
        pack.add('command_names', b''.join(words.menu_codes(name, 'us').ljust(size, b'\xff')[:size]
                                           for name in HIS_COMMANDS))
    for number, (_, name, _) in MONSTERS.items():
        letters = words.menu_codes(name, 'us', words.NAME_BLANK)
        english.put('monster_names', number, letters.ljust(NAME_LETTERS, b'\xff'))
    texts = english.blocks_of('enemy_texts')
    own = [said(lines) for lines in TEXTS + YETIS_TEXTS]
    texts[FIRST_TEXT:FIRST_TEXT + len(own)] = own
    english.change_blocks('enemy_texts', texts)
