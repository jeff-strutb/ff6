"""kefka_monsters.py: numbers of their own, behind all the others, for the enemies of Kefka's chapters.

A number that no formation has is not free for that: the original's guests go by the scripts of some of them (Kefka at
Narshe by 367 and at the Sealed Gate by 372, Shadow in the Colosseum by 382).
"""
import struct

FIRST, KINDS = 423, 510                 # KINDS is MONSTER_KINDS (src/data/battle_script_tables.h)
(YETI, SOLDIER, ARMORED, AT_THE_GATE, FENRIR, TERRATO, PALIDOR, STARLET, ALEXANDR, BAHAMUT,
 KEFKAS_SHADOW) = range(FIRST, FIRST + 11)
LOCKE, EDGAR, SABIN, LEO, SHADOW, PURSUER = range(FIRST + 11, FIRST + 17)       # no monsters: scripts, and names in the list
FIRST_WITH_PICTURE_APART, PICTURE_OF_THAT = 384, 416        # picture_of_monster (src/data/btlgfx_enemies_tables.h)
SECTIONS = ('monster_records', 'monster_loot', 'monster_scripts', 'control_attacks', 'sketch_attacks',
            'monster_attack_looks', 'monster_foot_offsets', 'enemy_attack_names', 'monster_names')


def picture_of(monster):
    if monster < FIRST_WITH_PICTURE_APART:
        return monster
    return monster - FIRST_WITH_PICTURE_APART + PICTURE_OF_THAT


def lengthen(pack, name, first, end):
    size, count = pack.shape(name)
    if count != first:
        raise ValueError('%s has %d elements and not %d' % (name, count, first))
    pack.add(name, pack.data(name)[:size] * (end - first))


def build(packs):
    for pack in packs:
        for name in SECTIONS:
            lengthen(pack, name, FIRST, KINDS)
        lengthen(pack, 'monster_name_kinds', FIRST, KINDS)
        pack.put('monster_name_kinds', FIRST, struct.pack('<%dH' % (KINDS - FIRST), *range(FIRST, KINDS)))
        lengthen(pack, 'enemy_pictures', picture_of(FIRST), picture_of(KINDS))
