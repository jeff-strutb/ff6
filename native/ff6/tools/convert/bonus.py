"""bonus.py: the bonus content of the game's Game Boy Advance version: the Dragon's Den and the Soul Shrine, four
espers, three spells, fifteen weapons and other gear, and the monsters, scripts, animations and music that belong to them.

It is read from the US cartridge with the patch that brings it there (bonus_patch.py) and goes behind what the other
parts have made: nothing of the original's is replaced but for the few places it leads to the new things from. Without the
patch every section gets the same length with empty entries, and bonus_places says that there is nothing. The numbers of what
is new are in src/data/bonus_tables.h.

The game is one in both languages: what was the same in both before stays so. What is there for each gets the new things
for each: pictures behind its own, and words in Japanese from bonus_japanese.py, for the patch has them in English
alone.
"""
import struct

from . import (after_the_end, battle_rules, battle_script, bonus_japanese as japanese_words, btlgfx_acts,
               btlgfx_anim_player as anim, btlgfx_enemies, btlgfx_party, btlgfx_windows, field_events, field_map,
               menu_items, menu_shops, sound, world_ground)
from .bonus_patch import bonus_cartridge
from .bonus_scripts import AFTER_THE_END, CHANGED, FIELD, MESSAGES, OWN_MESSAGES, OWN_SCRIPTS, RIDE, STRETCHES, WALK
from .bonus_scripts import Scripts, moved
from .btlgfx_anim_player import TileLists
from .pictures import tiles

BLANK = 0xFF
DOTS = 64                               # bytes of a decoded tile
TILE_16, TILE_4 = 32, 16                # and of one in the cartridge

# how many there are of everything with the new ones
MAPS, LAYOUTS, TITLES, GRAPHICS, OVERLAYS = 431, 389, 75, 83, 46
PALETTES = 58
NEW_MESSAGES = 176
ITEMS, ATTACKS, SPELLS, ESPERS = 271, 267, 57, 31
MONSTERS, BATTLES, COLOURS = 455, 645, 846
FRAMES, ANIMATIONS, RECORDS, WEAPONS = 3025, 676, 417, 106
SCRIPT_BYTES = 0x10000
SONGS, SAMPLES = 86, 73
OLD_SONGS, BATTLE_SONGS = 85, 9
RARE_ITEMS, RARE_LETTERS = 22, 14
RIVALS = 262
SUMMON_TILES, SUMMON_COLOURS = 19, 12

# ---- the field ----

OLD_MAPS, OLD_PALETTES, OLD_GRAPHICS = 415, 48, 82
CHANGED_GRAPHICS = 81                   # a set that the new maps have other tiles in: with us a set of its own
PROPERTIES, LAYOUT_PLACES, LAYOUT_DATA, PALETTE_DATA = 0xF22996, 0xF0076A, 0xD9D1B0, 0xF2C480
LONG_EXITS, CHEST_STARTS, CHESTS, OBJECTS, TRIGGERS = 0xF22000, 0xF26125, 0xF26485, 0xFA0000, 0xF20000
IN_RECORD_GRAPHICS, IN_RECORD_PALETTE = 25, 34      # places in a MapProperties
OVERLAY_PICTURE, COLOUR_SET = 0xCB, 27              # unused before
NEW_ITEM = 4                            # the kind of a chest with one of the new items: contents 0 to 14
CHEST_ITEMS = {0x0D: 14, 0x0B: 13}      # the patch has a chest's own number here; every other is the rod
CHEST_ROD = 12

# scripts that the game starts by itself: the two landings of the airship and the desert after the cactus
SHRINE_LANDING, DEN_LANDING, AFTER_CACTUS = 0x270714, 0x27071B, 0x270403


def messages(more):
    """The new messages, from two tables."""
    out = []
    for number in range(OWN_MESSAGES, OWN_MESSAGES + NEW_MESSAGES):
        first, bank, table = (0xF20, 0xF00000, 0xF00000) if number < 0xF4C else (0xF4C, 0xF20000, 0xF26A9D)
        out.append(field_events.message(more, bank + more.u16(table + 2 * (number - first))[0]))
    return out


def chest(record):
    if record[3] & 0x04:
        x, y, low, high, contents = record
        return x, y, (low | high << 8) & 0x1FF, NEW_ITEM, CHEST_ITEMS.get(contents, CHEST_ROD)
    return field_map.chest(record)


def maps(pack, more, scripts):
    base = scripts.base

    def script(place, kind=FIELD):
        if place >= OWN_SCRIPTS:
            scripts.follow(place, kind)
        return moved(place, base)

    old = more.u24(0xD9CD90, 350)
    places = more.u24(LAYOUT_PLACES, LAYOUTS)
    if places[:350] != old:
        raise ValueError('the maps are not where they were')
    pack.change_blocks('map_layouts', pack.blocks_of('map_layouts')
                       + field_map.unpacked(more, LAYOUT_DATA, places[350:]))
    pack.change_blocks('map_titles', pack.blocks_of('map_titles') + field_map.titles(more, range(73, TITLES)))

    # palettes of the new maps that are not the original's come behind those
    numbers = {}

    def palette(number):
        if number not in numbers:
            data = more.bytes(PALETTE_DATA + number * 256, 256)
            if number < OLD_PALETTES and data == pack.data('map_palettes')[number * 256:(number + 1) * 256]:
                numbers[number] = number
            else:
                numbers[number] = len(pack.data('map_palettes')) // 256
                pack.add('map_palettes', data)
        return numbers[number]

    masks = more.u8(0xC0177A, 4)
    old_masks = [15, 31, 63, 127]
    if masks != old_masks:
        raise ValueError('the masks of the maps sizes are others')
    changed = [n for n in range(OLD_MAPS)
               if more.bytes(PROPERTIES + n * 33, 33) != more.bytes(field_map.PROPERTIES + n * 33, 33)]
    if changed != [227, 228, 229, 230]:
        raise ValueError('the patch changes other maps')
    for n in changed + list(range(OLD_MAPS, MAPS)):
        record = bytearray(field_map.properties(more.bytes(PROPERTIES + n * 33, 33), masks))
        for at in range(IN_RECORD_GRAPHICS, IN_RECORD_GRAPHICS + 4):
            if record[at] == CHANGED_GRAPHICS:
                record[at] = OLD_GRAPHICS
        record[IN_RECORD_PALETTE] = palette(record[IN_RECORD_PALETTE])
        if n < OLD_MAPS:
            pack.put('map_property_records', n, record)
        else:
            pack.add('map_property_records', record)
    map_graphics(pack, more)

    entered = more.u24(field_map.ENTRANCE_SCRIPTS, MAPS)
    pack.change('map_entrance_scripts', struct.pack('<%dI' % MAPS, *(
        0 if more.u8(field_map.EVENT_SCRIPTS + place)[0] == field_map.SCRIPT_END else script(place)
        for place in entered)))

    starts, rows = field_map.long_exit_rows(more, LONG_EXITS, MAPS)
    lengthened(pack, 'long_exit_starts', 'long_exits', field_map.LONG_EXIT, starts, rows)
    starts = field_map.runs(more.u16(CHEST_STARTS, MAPS + 1), 0, 5)
    lengthened(pack, 'chest_starts', 'chests', field_map.CHEST, starts,
               [chest(more.u8(CHESTS + n * 5, 5)) for n in range(starts[-1])])
    starts, rows = field_map.object_rows(more, OBJECTS, MAPS)
    # one that is a vehicle's part has no script there
    lengthened(pack, 'map_object_starts', 'map_objects', field_map.OBJECT, starts,
               [(script(row[0]) if not row[14] else row[0], *row[1:]) for row in rows])
    starts, rows = world_ground.trigger_rows(more, TRIGGERS, MAPS)
    lengthened(pack, 'map_trigger_starts', 'map_triggers', world_ground.TRIGGER, starts,
               [(script(row[0]), *row[1:]) for row in rows])

    pack.add('map_overlays', b''.join(map(field_map.map_overlay, field_map.unpacked(
        more, 0xC0F500, more.u16(0xC0F4A0 + 2 * 44, 2), 272))))
    pack.put('overlay_pictures', OVERLAY_PICTURE, field_map.overlay_picture(more, OVERLAY_PICTURE))
    pack.put('object_colour_sets', COLOUR_SET, more.bytes(0xE68000 + 32 * COLOUR_SET, 32))


def map_graphics(pack, more):
    offset = more.u24(0xDFDA00 + 3 * CHANGED_GRAPHICS)[0]
    pack.add('map_graphics', tiles(more.bytes(0xDFDB00 + offset, 0x2000), 4))


def lengthened(pack, starts_name, name, form, starts, rows):
    """Lists by map with more in them: what was there must still be there, in the same order."""
    element = struct.Struct('<' + form)
    before = pack.data(name)
    old_starts = struct.unpack('<%dH' % (len(pack.data(starts_name)) // 2), pack.data(starts_name))
    packed = [element.pack(*row) for row in rows]
    out, kept = [], [0]
    for n in range(len(starts) - 1):
        own = packed[starts[n]:starts[n + 1]]
        old = []
        if n + 1 < len(old_starts):
            old = [before[at * element.size:(at + 1) * element.size] for at in range(old_starts[n], old_starts[n + 1])]
        # what we have changed ourselves (left_out.py) stays as it is with us
        out += old + own[len(old):]
        kept.append(len(out))
    pack.change(starts_name, struct.pack('<%dH' % len(kept), *kept))
    pack.change(name, b''.join(out))


def field(pack, more):
    own = messages(more)
    pack.change_blocks('dialog_messages', pack.blocks_of('dialog_messages') + own)
    scripts = Scripts(more, pack.blocks_of('dialog_messages'), len(pack.data('event_script')))
    maps(pack, more, scripts)
    for at, answers in CHANGED:
        pack.put('event_script', at, scripts.changed(at, answers))
    for place, kind in ((AFTER_THE_END, FIELD), (SHRINE_LANDING, RIDE), (DEN_LANDING, RIDE), (AFTER_CACTUS, WALK)):
        scripts.follow(place, kind)
    pack.add('event_script', scripts.out)

    # whom one meets
    pack.put('encounter_groups', 0xF0, more.bytes(0xCF4800 + 8 * 0xF0, 8 * 11))
    groups, rates = more.u8(0xCF5600, 512), more.u8(0xCF5880, 128)
    pack.put('map_encounters', OLD_MAPS, bytes(
        value for n in range(OLD_MAPS, MAPS) for value in (groups[n], rates[n >> 2] >> 2 * (n & 3) & 3)))
    pack.put('event_battle_groups', 0xEA, more.bytes(0xCF5000 + 4 * 0xEA, 4 * (0x100 - 0xEA)))
    return [1] + [moved(place, scripts.base) for place in (AFTER_THE_END, SHRINE_LANDING, DEN_LANDING, AFTER_CACTUS)]


# ---- the monsters ----

FIRST_MONSTER = 0x1A0
# Three monsters have numbers in the patch whose scripts the original gives to members who fight on the other side.
# Here they come last.
RENUMBERED = {0x16F: 452, 0x174: 453, 0x17C: 454}
NAMES, PICTURES, COLOUR_DATA = 0xF84BEC, 0xF86F3C, 0xF87B98
RENUMBERED_COLOURS = 657                # the six rows of colours those three have, 840 to 845 here
PICTURES_APART = {0x7F00: 0xF04893, 0x7F20: 0xF48F5C, 0x7F40: 0xF49FDC, 0x7F60: 0xF4AD9C, 0x7F80: 0xF4B13C,
                  0x7FA0: 0xF4CB7C}
BATTLE_GILGAMESH, OLD_BATTLE_SONGS = 0x242, 8
OLD_MONSTERS, OLD_BATTLES, OLD_COLOURS, SHARED_COLOURS = 384, 576, 768, 840


def monster_scripts(pack, more, there):
    """Each new monster's two scripts, behind the others; those without one share a step that ends at once."""
    lengths = more.u8(0xC21DAF, 16)
    steps = bytearray([battle_script.SCRIPT_END] * battle_script.STEP_BYTES)
    first = len(pack.data('script_steps')) // battle_script.STEP_BYTES

    def walk(place):
        while True:
            step = more.bytes(place, battle_script.STEP_BYTES)
            steps.extend(step)
            order = step[0] - battle_script.FIRST_ORDER
            place += lengths[order if order >= 0 else battle_script.ATTACK_ORDER]
            if step[0] == battle_script.SCRIPT_END:
                return place

    starts = []
    for number in there:
        if number is None:
            starts += [first, battle_script.NO_SCRIPT_STEP]
            continue
        starts.append(first + len(steps) // battle_script.STEP_BYTES)
        behind = walk(0xF90000 + more.u16(0xF87810 + 2 * number)[0])
        if more.u8(behind)[0] == battle_script.SCRIPT_END:
            starts.append(battle_script.NO_SCRIPT_STEP)
        else:
            starts.append(first + len(steps) // battle_script.STEP_BYTES)
            walk(behind)
    pack.add('script_steps', steps)
    pack.add('monster_scripts', struct.pack('<%dH' % len(starts), *starts))


def monsters_there():
    """By our numbers, from the first the original has no record of on: the patch's number, or None."""
    back = {ours: theirs for theirs, ours in RENUMBERED.items()}
    return [None if n < FIRST_MONSTER else back.get(n, n) for n in range(OLD_MONSTERS, MONSTERS)]


def monster_pictures(pack, more, named):
    records, art, places = [], [], {}
    for n in named:
        own, colours, width, height, rows = btlgfx_enemies.picture(more, n, PICTURES, PICTURES_APART)
        if n in RENUMBERED:
            colours += SHARED_COLOURS - RENUMBERED_COLOURS
        if own not in places:
            places[own] = (len(pack.data('enemy_picture_tiles')) + sum(map(len, art))) // DOTS
            art.append(own)
        records.append((places[own], colours, width, height, *rows))
    pack.add('enemy_pictures', b''.join(struct.pack('<' + btlgfx_enemies.ENEMY_PICTURE, *row) for row in records))
    pack.add('enemy_picture_tiles', b''.join(art))


def monsters(pack, more):
    there = monsters_there()

    def add(name, place, size, make=bytes):
        empty = pack.data(name)[:1] and bytes(len(make(bytes(size))))
        pack.add(name, b''.join(empty if n is None else make(more.bytes(place + n * size, size)) for n in there))

    record = struct.Struct('<3I4H20B')
    add('monster_records', 0xF80000, 32, lambda data: record.pack(*battle_script.monster(data)))
    add('monster_loot', 0xF844DC, 4)
    add('control_attacks', 0xF83A44, 4)
    add('sketch_attacks', 0xF84154, 2)
    add('monster_attack_looks', 0xF83880, 1)
    add('monster_foot_offsets', 0xF6B861, 1)
    add('enemy_attack_names', 0xF85D94, 10)
    monster_scripts(pack, more, there)

    named = [n for n in there if n is not None]
    pack.add('monster_names', b''.join(more.bytes(NAMES + n * 10, 10) for n in named))
    names = pack.data('monster_names')
    first = {}
    pack.change('monster_name_kinds', struct.pack('<%dH' % MONSTERS, *(
        first.setdefault(names[n * 10:(n + 1) * 10], n) for n in range(MONSTERS))))

    monster_pictures(pack, more, named)
    pack.add('enemy_palette_colours',
             more.bytes(COLOUR_DATA + 16 * OLD_COLOURS, 16 * (SHARED_COLOURS - OLD_COLOURS))
             + more.bytes(COLOUR_DATA + 16 * RENUMBERED_COLOURS, 16 * (COLOURS - SHARED_COLOURS)))

    # the battles
    for n in range(OLD_BATTLES, BATTLES):
        record = bytearray(battle_script.battle(more.bytes(0xF018B4 + n * 4, 4)))
        if n == BATTLE_GILGAMESH:
            record[-1] = OLD_BATTLE_SONGS
        pack.add('battle_records', record)
        data = more.bytes(0xF022C8 + n * 15, 15)
        who = battle_script.formation(data)
        pack.add('formation_records', struct.pack('<6H2B', *(RENUMBERED.get(m, m) for m in who[:6]), *who[6:]))
        pack.add('battle_formations', bytes(btlgfx_party.formation(data)))

    pack.add('battle_songs', bytes([OLD_SONGS]))        # he has a song of his own

    # what they say
    said = pack.blocks_of('enemy_texts')
    listed = [0xFB0000 | at for at in more.u16(0xFB0000, len(said))]
    pack.change_blocks('enemy_texts', [
        old if 141 > n or n > 254 else btlgfx_windows.text(more, listed[n], listed) for n, old in enumerate(said)])


# ---- things, spells, espers ----

ITEM_RECORDS, ITEM_NAMES, ITEM_TEXTS = 0xF60269 + 256 * 30, 0xF60080, 0xC3F7F9
ITEM_LOOKS, LOOKS = 0xF6B848, 13        # from the last weapon to the first; what is worn has none
ATTACK_RECORDS = (0xF018A6, 0xF01898, 0xF0188A, 0xF01828, 0xF0186E, 0xF0186E, 0xF0187C,
                  0xF01836, 0xF01844, 0xF01852, 0xF01860)
VALOR, NEEDLES, MORE_NEEDLES = 1, 4, 5  # of those; the needles have one record
EFFECT_VALOR = 88                       # of AttackEffect in src/battle/battle_rules.h
ACT_NAMES = 0xF05D08 + 27 * 10          # of the summoned ones' acts, ten letters each
ATTACK_NAMES = (7, 8, 10, 0, 1, 2, 9, 3, 4, 5, 6)
ESPER_ACTS = (0, 1, 9, 3)
SPELL_NAMES, SPELL_TEXTS = 0xF05A81 + 54 * 7, 0xD8CE51
SPELL_NUMBERS = {0x52: 54, 0x53: 55, 0x54: 56}      # what an esper teaches: the patch's numbers and ours
CROWN = 0xF4E24D


def explanations(rom, place, count):
    """Texts one after the other."""
    out = []
    for _ in range(count):
        out.append(menu_items.explanation(rom, place))
        place += len(out[-1])
    return out


def things(pack, more):
    count = ITEMS - 256
    evasion = more.s16(0xC21105, menu_items.EVASION_STEPS)
    one = struct.Struct('<4BH2BH2B8B6b13BxIH2x')
    pack.add('item_records', b''.join(
        one.pack(*menu_items.item(more.u8(ITEM_RECORDS + n * 30, 30), evasion)) for n in range(count)))
    pack.add('item_names', more.bytes(ITEM_NAMES, count * 13))
    pack.change_blocks('item_texts', pack.blocks_of('item_texts') + explanations(more, ITEM_TEXTS, count))
    looks = more.u8(ITEM_LOOKS, LOOKS)[::-1] + [0] * (count - LOOKS)
    pack.add('item_looks', bytes(value for look in looks for value in btlgfx_acts.item_look(look)))
    pack.put('rare_item_names', RARE_ITEMS - 1, more.bytes(CROWN, RARE_LETTERS))
    pack.change_blocks('rare_item_texts', pack.blocks_of('rare_item_texts')[:-1] + [
        menu_items.explanation(more, 0xCEFCB0 + more.u16(0xCEFB60 + 2 * (RARE_ITEMS - 1))[0])])

    attacks = [bytearray(more.bytes(place, battle_rules.ATTACK)) for place in ATTACK_RECORDS]
    attacks[VALOR][battle_rules.EFFECT] = EFFECT_VALOR      # the patch knows it by its number
    pack.add('attack_records', b''.join(struct.pack('<10B2xI', *battle_rules.attack(data)) for data in attacks))
    names = [more.bytes(ACT_NAMES + n * 10, 10) for n in range(11)]
    pack.add('attack_names', b''.join(names[n] for n in ATTACK_NAMES))
    pack.add('summon_act_names', b''.join(names[n] for n in ESPER_ACTS))
    pack.add('spell_names', more.bytes(SPELL_NAMES, 3 * 7))
    flood, gravija, valor = explanations(more, SPELL_TEXTS, 3)
    pack.change_blocks('spell_texts', pack.blocks_of('spell_texts') + [flood, valor, gravija])

    records = b''
    for n in range(27, ESPERS):
        record = more.u8(0xD86E00 + n * menu_items.ESPER, menu_items.ESPER)
        for at in range(1, 10, 2):
            record[at] = SPELL_NUMBERS.get(record[at], record[at])
        records += bytes(record)
    pack.add('esper_records', records)
    pack.add('esper_names', more.bytes(0xF05C10 + 27 * 8, 4 * 8))
    pack.change('esper_list_order', bytes(place - 1 for place in more.u8(0xD1F9B5, ESPERS)))
    pack.change_blocks('esper_texts', pack.blocks_of('esper_texts') + [
        menu_items.explanation(more, 0xCF3940 + offset) for offset in more.u16(0xCFFE40 + 2 * 27, 4)])


# the colosseum: whom a new thing brings and what is won, by the patch's numbers for new things, 0xFE first
MATCHES = 0xFFA000
FAR_RIVAL = 3                           # the one whose monster is numbered from 256 on
POOR_BET = 0x9E, 0xDA                   # in the patch's program


def matches(pack, more):
    """Gives back who are rivals in them."""
    rows = b''
    for n in range(ITEMS - 256):
        rival, prize = more.u8(MATCHES + n)[0], more.u8(MATCHES + 16 + n)[0]
        if n == 0:                      # the Excalipoor, which Gilgamesh wants: another is named, and no prize
            rival, prize = POOR_BET
        elif prize >= 0xF0:
            prize = 256 + 0xFE - prize
        rows += struct.pack('<2HB3x', rival + (256 if n == FAR_RIVAL else 0), prize, n == 0)
    pack.add('colosseum_matches', rows)

    pack.add('arena_places', bytes(2 * (RIVALS - 256)))
    return [struct.unpack_from('<H', rows, at)[0] for at in range(0, len(rows), 8)]


def rival_pictures(rom, pack, numbers):
    """The pictures of all rivals but the far one's lie by number already; some are rivals only now."""
    empty = bytes(pack.shape('rival_pictures')[0])
    pictures = bytearray(pack.data('rival_tiles'))
    form = struct.Struct('<I2B32H2x')
    pack.add('rival_pictures', empty * (RIVALS - 256))
    for number in numbers:
        if pack.data('rival_pictures')[number * len(empty):(number + 1) * len(empty)] == empty:
            pack.put('rival_pictures', number, form.pack(*menu_shops.rival(rom, number, pictures)))
    pack.change('rival_tiles', pictures)


# ---- the animations ----

NEW_ANIMATIONS, NEW_FRAMES = 650, 2948  # the first new ones
FRAME_PLACES, FRAME_PARTS = 0xF0B2F4, 0xF30000
NEW_RECORDS = (0x1634, 0x5BE9, 0x5BDB, 0x1642, 0x1650, 0x165E, 0x5BCD, 0x5BF7, 0x5C05, 0x5C13, 0x5C21)
WEAPON_RECORDS = 0xF6B796
SWINGS = ((0x1E, 0xDB38, (0x78, 0x7C)), (0x5E, 0xDB5E, (0x7A,)))        # pictures, a script, the weapons that have it
LOST_SCRIPTS = (0xD000, 0xD200)         # what lies there is no script

# pictures that a summoned one brings whole, in the order of SummonTiles: where, how many tiles, of how many colours
WHOLE_PICTURES = (
    (0xF510F1, 128, 16), (0xF520F1, 128, 16), (0xF530F1, 128, 16), (0xF540F1, 128, 16), (0xF50046, 128, 16),
    (0xF466CD, 128, 16), (0xF570F1, 128, 16), (0xF550F1, 128, 16), (0xF560F1, 128, 16),
    (0xF582B2, 160, 16), (0xF596B2, 160, 16),
    (0xF0A05C, 192, 16), (0xF40544, 192, 16), (0xF41D44, 192, 16), (0xF43603, 192, 16), (0xF44E03, 192, 16),
    (0xF476ED, 192, 16),
    (0xF0B85C, 128, 4), (0xF0C08C, 128, 4))
# in the order of SummonColours; the last three are four colours each
COLOUR_PLACES = (0xF0C05C, 0xF43544, 0xF43564, 0xF46603, 0xF46623, 0xF48EED, 0xF476CD, 0xF51046, 0xF580F1,
                 0xF0C07C, 0xF0C084, 0xF0C88C)
FOUR_COLOURS = 9


def animation_pictures(pack, more):
    """The new pictures: lists of tiles behind the others. Gives back their AnimPictures."""
    lists = TileLists(more)
    first_tile = len(pack.data('anim_tiles')) // DOTS
    first_use = len(pack.data('anim_tile_list')) // 4
    four_coloured = {0x28C, 0x28F, 0x29D, 0x2A1}
    starts = more.u16(0xF40000, NEW_ANIMATIONS + 24)
    rows = []
    for n in range(NEW_ANIMATIONS, NEW_ANIMATIONS + 24):
        head, low, first, width, height = struct.unpack('<BBH2B', more.bytes(anim.HEADERS + n * 6, 6))
        number = low | (head >> 6 & 1) << 8
        rows.append((first_use + lists.start(number, head >> 7),
                     first_use + lists.start(number, True) if n in four_coloured else 0,
                     starts[n], first, head & 0x3F, width, height))
    pack.add('anim_tile_list', b''.join(struct.pack('<H2B', first_tile + tile, *turned)
                                        for tile, *turned in lists.uses))
    pack.add('anim_tiles', b''.join(lists.art))
    return rows


def animations(pack, more):
    scripts = bytearray(more.bytes(anim.SCRIPTS, SCRIPT_BYTES))
    scripts[LOST_SCRIPTS[0]:LOST_SCRIPTS[1]] = bytes(LOST_SCRIPTS[1] - LOST_SCRIPTS[0])
    old = pack.data('anim_scripts')
    for at, byte in enumerate(old):
        if byte != scripts[at] and byte not in (0, BLANK):
            raise ValueError('the patch changes a script of the original at %04X' % at)
    pack.change('anim_scripts', scripts)

    rows = animation_pictures(pack, more)
    pictures = struct.Struct('<2I2H3Bx')
    pack.add('anim_pictures', b''.join(pictures.pack(*row) for row in rows))
    all_pictures = pack.data('anim_pictures')
    for number, script, _ in SWINGS:
        row = list(pictures.unpack(all_pictures[number * 16:(number + 1) * 16]))
        row[2] = script
        pack.add('anim_pictures', pictures.pack(*row))

    places = more.u16(FRAME_PLACES + 2 * NEW_FRAMES, FRAMES - NEW_FRAMES + 1)
    part_starts, parts = [], []
    before = len(pack.data('anim_frame_parts')) // 5
    for place, end in zip(places, places[1:]):
        parts += anim.frame_parts(more, place, end, FRAME_PARTS)
        part_starts.append(before + len(parts))
    pack.add('anim_frame_starts', struct.pack('<%dI' % len(part_starts), *part_starts))
    pack.add('anim_frame_parts', b''.join(struct.pack('<5B', *part) for part in parts))

    pack.add('animation_records', b''.join(
        struct.pack('<4H11Bx', *anim.animation_record(more.bytes(0xD07FB2 + place, 14))) for place in NEW_RECORDS))

    # the weapons, from the last to the first
    swing_of = {weapon: NEW_ANIMATIONS + 24 + n for n, (_, _, weapons) in enumerate(SWINGS) for weapon in weapons}
    for weapon in range(0x7C, 0x6F, -1):
        row = list(anim.weapon_animation(more.bytes(WEAPON_RECORDS + (weapon - 0x70) * 8, 8), False))
        for at in (1, 2):
            for n, (number, _, _) in enumerate(SWINGS):
                if row[at] == number and swing_of.get(weapon) == NEW_ANIMATIONS + 24 + n:
                    row[at] = NEW_ANIMATIONS + 24 + n
        pack.add('weapon_animations', struct.pack('<' + anim.WEAPON, *row))

    pack.change_blocks('summon_tiles', [tiles(more.bytes(place, count * (32 if colours == 16 else 16)),
                                              4 if colours == 16 else 2) for place, count, colours in WHOLE_PICTURES])
    pack.change('summon_colours', b''.join(more.bytes(place, 32) if n < FOUR_COLOURS else
                                           more.bytes(place, 8).ljust(32, b'\0')
                                           for n, place in enumerate(COLOUR_PLACES)))


# ---- the music ----

OLD_SAMPLES = 63
# The patch lets the sound program run faster while its song plays: by its clock, which counts to 36 for a step, not 39.
SONG_STEPS, STEPS = 13, 12
SAMPLES_AT = sound.Places(songs=0xF624D4, lists=0xF625D6, samples=0xF6324C, loops=0xF63096, tunings=0xF63128,
                          envelopes=0xF631BA)


def music(pack, more):
    program = sound.block_with_length(more, sound.PROGRAM)
    tracks = sound.Tracks(program[sound.NOTE_LENGTHS_AT - sound.PROGRAM_AT:][:sound.LENGTHS])
    before = len(pack.data('sound_events')) // 12
    tracks.rows = [None] * before
    song = sound.song(more, OLD_SONGS, tracks, SAMPLES_AT)
    for n in range(before, len(tracks.rows)):
        target, kind, value, *rest = tracks.rows[n]
        if sound.KINDS[kind] == 'TEMPO':
            tracks.rows[n] = (target, kind, (value * SONG_STEPS + STEPS // 2) // STEPS, *rest)
    pack.add('sound_events', b''.join(struct.pack('<' + sound.EVENT, *row) for row in tracks.rows[before:]))
    pack.add('sound_songs', struct.pack('<' + sound.SONG, *song))

    made = sound.Instruments()
    first = len(pack.data('sound_sample_values')) // 2
    for n in range(OLD_SAMPLES, SAMPLES):
        sound.song_sample(more, n, made, SAMPLES_AT)
    pack.add('sound_instruments', b''.join(
        struct.pack('<' + sound.INSTRUMENT, first + start, *row) for start, *row in made.rows))
    pack.add('sound_sample_values', struct.pack('<%dh' % len(made.values), *made.values))


# ---- all of it ----

# Sections with room for what is new, by how many entries they have then: where nothing is new, empty ones are added.
# The Japanese version's rare items were more from the start.
ROOM = {
    'map_property_records': MAPS, 'map_entrance_scripts': MAPS, 'map_palettes': PALETTES, 'map_graphics': GRAPHICS,
    'map_overlays': OVERLAYS, 'event_script': field_events.SCRIPTS_SIZE + 4 + sum(size for _, size in STRETCHES),
    'monster_records': MONSTERS, 'monster_loot': MONSTERS, 'control_attacks': MONSTERS, 'sketch_attacks': MONSTERS,
    'monster_attack_looks': MONSTERS, 'monster_foot_offsets': MONSTERS, 'enemy_attack_names': MONSTERS,
    'monster_scripts': MONSTERS, 'monster_names': MONSTERS, 'monster_name_kinds': MONSTERS,
    'enemy_pictures': MONSTERS, 'enemy_palette_colours': COLOURS,
    'battle_records': BATTLES, 'formation_records': BATTLES, 'battle_formations': BATTLES, 'battle_songs': BATTLE_SONGS,
    'item_records': ITEMS, 'item_names': ITEMS, 'item_looks': ITEMS,
    'attack_records': ATTACKS, 'attack_names': ATTACKS - 81, 'summon_act_names': ESPERS, 'spell_names': SPELLS,
    'esper_records': ESPERS, 'esper_names': ESPERS, 'esper_list_order': ESPERS, 'colosseum_matches': ITEMS,
    'arena_places': RIVALS, 'rival_pictures': RIVALS, 'anim_scripts': SCRIPT_BYTES, 'animation_records': RECORDS,
    'weapon_animations': WEAPONS, 'anim_pictures': NEW_ANIMATIONS + 26, 'sound_songs': SONGS,
    'sound_instruments': 8 + SAMPLES,
}
ROOM_BLOCKS = {
    'map_layouts': LAYOUTS, 'map_titles': TITLES, 'dialog_messages': MESSAGES + NEW_MESSAGES, 'item_texts': ITEMS,
    'spell_texts': SPELLS, 'esper_texts': ESPERS,
}
RUNS = {'tile_exit_starts': MAPS, 'long_exit_starts': MAPS, 'chest_starts': MAPS, 'map_object_starts': MAPS,
        'map_trigger_starts': MAPS}


def make_room(pack):
    """Empty entries up to the full number, and lists by map that go on with nothing in them."""
    for name, count in ROOM.items():
        element, there = pack.shape(name)
        pack.add(name, bytes(element * (count - there)))
    for name, count in ROOM_BLOCKS.items():
        blocks = pack.blocks_of(name)
        pack.change_blocks(name, blocks + [b'\0'] * (count - len(blocks)))
    for name, count in RUNS.items():
        _, there = pack.shape(name)
        pack.add(name, pack.data(name)[-2:] * (count + 1 - there))
    _, there = pack.shape('anim_frame_starts')
    pack.add('anim_frame_starts', pack.data('anim_frame_starts')[-4:] * (FRAMES + 1 - there))


def in_japanese(rom, pack, more, rivals):
    """What the Japanese sections have of their own: the pictures behind theirs, and the words."""
    words = japanese_words
    map_graphics(pack, more)
    monster_pictures(pack, more, [n for n in monsters_there() if n is not None])
    rival_pictures(rom, pack, rivals)
    animation_pictures(pack, more)

    def names(name, texts, letters, kinds=()):
        """Behind those there are; `kinds` are the little pictures in front."""
        kinds = [bytes([kind]) for kind in kinds] or [b''] * len(texts)
        element, _ = pack.shape(name)
        pack.add(name, b''.join((kind + words.name(text, letters)).ljust(element, words.BLANK)
                                for kind, text in zip(kinds, texts, strict=True)))

    def blocks(name, texts):
        pack.change_blocks(name, pack.blocks_of(name) + [words.text(text) for text in texts])

    names('esper_names', words.ESPER_NAMES, 8)
    names('summon_act_names', words.ESPER_ACTS, 9)
    names('spell_names', words.SPELL_NAMES, 4,
          [words.SPELL_KINDS[kind] for kind in more.bytes(SPELL_NAMES, 3 * 7)[::7]])
    names('attack_names', words.ATTACK_NAMES, 8)
    names('item_names', words.ITEM_NAMES, 8,
          [kind + words.KIND for kind in more.bytes(ITEM_NAMES, (ITEMS - 256) * 13)[::13]])
    names('monster_names', words.MONSTER_NAMES, 8)
    element, there = pack.shape('enemy_attack_names')
    pack.add('enemy_attack_names', bytes(element * (MONSTERS - len(words.MONSTER_ATTACKS) - there)))
    names('enemy_attack_names', words.MONSTER_ATTACKS, 8)
    crown, about_it = words.CROWN
    pack.put('rare_item_names', RARE_ITEMS - 1, words.name(crown, 8))

    blocks('map_titles', words.MAP_TITLES)
    blocks('dialog_messages', words.MESSAGES)
    blocks('item_texts', words.ITEM_TEXTS)
    blocks('spell_texts', words.SPELL_TEXTS)
    blocks('esper_texts', words.ESPER_TEXTS)
    texts = pack.blocks_of('rare_item_texts')
    texts[RARE_ITEMS - 1] = words.text(about_it)
    pack.change_blocks('rare_item_texts', texts)
    texts = pack.blocks_of('enemy_texts')
    texts[words.FIRST_SAID:words.FIRST_SAID + len(words.SAID)] = [words.said(text) for text in words.SAID]
    pack.change_blocks('enemy_texts', texts)


def build(roms, english, japanese):
    """What is new, if it can be had, and room for it in any case, in the packs of both versions."""
    same = [name for name in english.names & japanese.names
            if english.shape(name) == japanese.shape(name) and english.data(name) == japanese.data(name)]
    names = english.data('rare_item_names')     # a blank more for the longest name
    english.widen('rare_item_names', RARE_LETTERS, b''.join(
        names[at:at + 13] + bytes([BLANK]) for at in range(0, len(names), 13)))
    english.add('rare_item_names', bytes([BLANK]) * RARE_LETTERS * (RARE_ITEMS - 20))
    english.change_blocks('rare_item_texts', english.blocks_of('rare_item_texts') + [b'\0'] * (RARE_ITEMS - 20))
    english.blocks('summon_tiles', [b''] * SUMMON_TILES)
    english.raw('summon_colours', bytes(32 * SUMMON_COLOURS), 32)
    more = bonus_cartridge(roms[0])
    places = [0] * 5
    if more:
        places = field(english, more)
        monsters(english, more)
        things(english, more)
        rivals = matches(english, more)
        rival_pictures(roms[0], english, rivals)
        animations(english, more)
        music(english, more)
        in_japanese(roms[1], japanese, more, rivals)
    scripts = len(english.data('event_script'))
    for pack in (english, japanese):
        make_room(pack)
    questions = MESSAGES + NEW_MESSAGES - 2
    if not more:
        places[1] = after_the_end.add_scripts(english, scripts, questions)
        after_the_end.add_questions(english, 'us', questions)
    after_the_end.add_questions(japanese, 'jp', questions)
    for name in same:
        japanese.change(name, english.data(name))
    english.numbers('bonus_places', 'u32', places)
    return more is not None
