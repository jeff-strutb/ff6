"""kefka_slots.py: the numbers that each of Kefka's chapters has for its maps, monsters, battles and texts.

The chapters of the first four modules have those they were written with. Behind these every chapter has a run of its own,
so that one can grow without moving another's. What a chapter does not use is empty.
"""
import struct
from collections import namedtuple

from . import kefka_monsters

Slot = namedtuple('Slot', 'maps monsters battles people texts scenes colours flags orders')
FACTORY = Slot(range(446, 454), range(440, 446), range(661, 669),
    range(30, 38), range(256, 296), range(36, 40), range(845, 865),
    (*range(0xEC, 0xF0), *range(0x3A1, 0x3AA), *range(0x3AB, 0x3B3)), range(0x00, 0x10))
GATE = Slot(range(454, 458), range(506, 510), range(669, 675),
    range(38, 42), range(296, 336), range(40, 44), range(865, 885),
    (*range(0xF1, 0xF7), *range(0x3B3, 0x3BB)), range(0x10, 0x20))
STATUES = Slot(range(458, 466), range(446, 456), range(675, 691),
    range(42, 50), range(336, 376), range(44, 48), range(885, 905),
    (*range(0xF7, 0xFD), *range(0x1E6, 0x1EE), *range(0x3BB, 0x3CB)), range(0x20, 0x30))
WORLD_FALLS = Slot(range(466, 476), range(456, 468), range(691, 707),
    range(50, 58), range(376, 416), range(48, 52), range(905, 925),
    (*range(0x43A, 0x44B), *range(0x44C, 0x456), *range(0x3CB, 0x3DB)), range(0x30, 0x40))
JUDGMENT = Slot(range(476, 486), range(468, 486), range(707, 723),
    range(58, 70), range(416, 456), range(52, 56), range(925, 945),
    (*range(0x49E, 0x4AD), *range(0x4B1, 0x4C1), *range(0x3DB, 0x3E0)), range(0x40, 0x50))
FIGARO = Slot(range(486, 496), range(486, 496), range(723, 735),
    range(70, 78), range(456, 496), range(56, 60), range(945, 965),
    (*range(0x4C1, 0x4D1), *range(0x4D2, 0x4E0), *range(0x571, 0x581)), range(0x50, 0x60))
NARSHE = Slot(range(496, 510), range(496, 506), range(735, 751),
    range(78, 90), range(496, 536), range(60, 64), range(965, 985),
    (*range(0x4E1, 0x4EE), *range(0x4EF, 0x4FB), *range(0x581, 0x59D)), range(0x60, 0x70))

# flags: event flags that no script of the original's names. orders: what the command 0xFF asks for
# (src/field/kefka_events.h).

# MAPS, BATTLES and BATTLE_FORMATIONS, PARTY_BATTLES, ENEMY_TEXTS, BATTLE_SCENES and ENEMY_COLOUR_SETS in src/data
FIRST_MAP, MAPS = 446, 510
FIRST_BATTLE, BATTLES = 661, 751
FIRST_PEOPLE, PEOPLE = 30, 90
FIRST_TEXT, TEXTS = 256, 536
FIRST_SCENE, SCENES = 36, 64
FIRST_COLOURS, COLOURS = 845, 985    # sets of 8, two in a row to a picture

# A map of a chapter's own. original: whose record, picture and layout it begins with. opens: the label of its entrance
# script, or a number. people and squares: as in kefka_chapter.py; people may also be a function of the pack and of the
# struct of a map object, which gives whole objects, or one among them may be such a function for itself. build: None, or a
# function of the pack and the record that gives the record. title: None, or the number of the name that is shown.
Map = namedtuple('Map', 'number original opens people squares build title', defaults=((), (), None, None))


def longer(pack, name, first, end, one):
    size, count = pack.shape(name)
    if count != first:
        raise ValueError('%s has %d elements and not %d' % (name, count, first))
    pack.add(name, one.ljust(size, b'\0') * (end - first))


def build(pack):
    """Behind the battles of the first chapters and before those of the others."""
    for name in ('formation_records', 'battle_records', 'battle_formations'):
        longer(pack, name, FIRST_BATTLE, BATTLES, b'')
    longer(pack, 'party_battles', FIRST_PEOPLE, PEOPLE, b'')
    nothing = pack.shape('scene_steps')[1]
    pack.add('scene_steps', bytes(pack.shape('scene_steps')[0]))
    longer(pack, 'battle_scenes', FIRST_SCENE, SCENES, struct.pack('<H', nothing))
    longer(pack, 'enemy_palette_colours', FIRST_COLOURS, COLOURS, b'')
    texts = pack.blocks_of('enemy_texts')
    pack.change_blocks('enemy_texts', texts + [b'\0'] * (TEXTS - len(texts)))


def put_texts(pack, slot, texts):
    """What is said in a chapter's battles, each made by kefka_trials.said."""
    if len(texts) > len(slot.texts):
        raise ValueError('too many texts')
    all_texts = pack.blocks_of('enemy_texts')
    all_texts[slot.texts[0]:slot.texts[0] + len(texts)] = texts
    pack.change_blocks('enemy_texts', all_texts)


def order(slot, n, value=0):
    """The command 0xFF, for Writer.do."""
    return 0xFF, slot.orders[n], struct.pack('<H', value)


def text(slot, n):
    """The order of a monster's script that says one of them."""
    return (0xF3, *struct.pack('<H', slot.texts[n]))


assert all(slot.monsters[-1] < kefka_monsters.KINDS for slot in (FACTORY, GATE, STATUES, WORLD_FALLS, JUDGMENT, FIGARO, NARSHE))
