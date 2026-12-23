"""bonus.py: the bonus content of the game's Game Boy Advance version: the Dragon's Den and the Soul Shrine, four
espers, three spells, fifteen weapons and other gear, and the monsters, scripts, animations and music that belong to
them.

It is read from that version's own two cartridges, the American and the Japanese one (advance.py), and goes behind what
the other parts have made: nothing of the original's is replaced but for the few places it leads to the new things from.
Without those cartridges every section gets the same length with empty entries, and bonus_places says that there is
nothing. The numbers of what is new are in src/data/bonus_tables.h; they are that version's.

The game is one in both languages: what was the same in both before stays so. What is there for each gets the new things
for each: pictures behind its own, and each version's own words (bonus_words.py).
"""
import struct

from . import (advance, after_the_end, battle_rules, battle_script, bonus_animations as animations,
               bonus_music as music, bonus_words as words, btlgfx_acts, btlgfx_enemies, btlgfx_party,
               field_map, menu_items, menu_shops, world_ground)
from .bonus_scripts import CALL, RETURN, Scripts

BLANK = 0xFF
DOTS = 64                               # bytes of a decoded tile

# how many there are of everything with the new ones
MAPS, LAYOUTS, TITLES = 432, 389, 75
MESSAGES, NEW_MESSAGES = 3084, 178
ITEMS, ATTACKS, SPELLS, ESPERS = 271, 267, 57, 31
MONSTERS, BATTLES, COLOURS = 423, 645, 845
SCRIPT_ROOM = 0x4000                    # behind the original's
RARE_ITEMS, RARE_LETTERS = 22, 14
RIVALS = 262

# ---- the field ----

OLD_MAPS, OLD_LAYOUTS, OLD_TITLES = 415, 350, 73
LAYOUT_PLACES, LAYOUT_DATA, PROPERTIES = 0x7FF3FC, 0x548446, 0x6E1880
CHANGED_MAPS = 222, 227, 228, 229, 230          # rooms the original has without a use, or with less in them
TITLE_TEXTS = 5547
LONG_EXITS, CHEST_STARTS, CHESTS = 0x5FD5D2, 0x62B2BC, 0x62B61C
# Lists of what is there besides the original's: entries with the number of their map.
ENTRANCES, ENTRANCE_COUNT = 0x3123A, 73
OBJECTS, OBJECT_BYTES = 0x30DEE, 11
TRIGGERS, TRIGGER_COUNT = 0x303AC, 328
# the original's maps that something of it is for: whom one meets there, scripts on entering, squares with scripts
OBJECT_MAPS = 74, 169, 198, 199, 228, 229, 230, 284, 413
ENTRANCE_MAPS = 11, 74, 169, 198, 199, 222, 228, 229, 230, 284, 413
TRIGGER_SQUARES = {(169, 4, 35), (169, 4, 36), (169, 4, 37), (169, 4, 38), (222, 8, 8), (227, 15, 8), (228, 14, 15),
                   (229, 12, 6), (229, 7, 7), (229, 8, 7), (230, 10, 14)}
SPECIAL_KIND = 13                       # in an object's record behind the script: then that is something else
# In this one the script first sets a figure in the way of a smaller screen; here that is left out.
SCRIPT_SKIPS = {0x468F7: 0x468FC}
NEW_ITEM = 4                            # the kind of a chest with one of the new items: contents 0 to 14
ENCOUNTER_GROUPS, MAP_GROUPS, MAP_RATES, EVENT_BATTLES = 0x711190, 0x712870, 0x5F581A, 0x7FF88E
NEW_GROUPS, NEW_EVENT_BATTLES = range(0xF0, 0xFB), range(0xA0, 0xD9)

# the ones that the original's own scripts lead to
CRUSADER_TOLD, AUCTION = 0x2EA66, 0x31C07
CRUSADER_FOUND, CRUSADER_COMMANDS = 0x22042, bytes((0xF4, 0x8D, 0x86, 0x45))    # the esper is given there
AUCTION_JUMP, AUCTION_BEFORE = 0x14ECC, bytes((0xC0, 0xA4, 0x80, 0xB0, 0x55, 0x01))


def script_rows(us):
    """What starts scripts: entrance scripts by map, and lists of (map, row) for objects and triggers."""
    entrances = {}
    for n in range(ENTRANCE_COUNT):
        number, place = struct.unpack('<HI', us.bytes(ENTRANCES + 6 * n, 6))
        if number >= OLD_MAPS or number in ENTRANCE_MAPS:
            entrances[number] = SCRIPT_SKIPS.get(place, place)
    objects = []
    for at in range(OBJECTS, ENTRANCES, OBJECT_BYTES):
        number = us.u16(at + 9)[0]
        if number >= OLD_MAPS or number in OBJECT_MAPS:
            objects.append((number, field_map.map_object(us.bytes(at, 9))))
    triggers = []
    for n in range(TRIGGER_COUNT):
        number, x, y, place = struct.unpack('<HBBI', us.bytes(TRIGGERS + 8 * n, 8))
        if number >= OLD_MAPS or (number, x, y) in TRIGGER_SQUARES:
            triggers.append((number, (place, x, y)))
    return entrances, objects, triggers


def lengthened(pack, starts_name, name, form, more):
    """Lists by map with more behind what each has: pairs of a map and a row."""
    element = struct.Struct('<' + form)
    before = pack.data(name)
    starts = struct.unpack('<%dH' % (len(pack.data(starts_name)) // 2), pack.data(starts_name))
    lists = [[before[at * element.size:(at + 1) * element.size] for at in range(start, end)]
             for start, end in zip(starts, starts[1:])]
    lists = lists[:MAPS] + [[] for _ in range(MAPS - len(lists))]
    for number, row in more:
        lists[number].append(element.pack(*row))
    kept = [0]
    for one in lists:
        kept.append(kept[-1] + len(one))
    pack.change(starts_name, struct.pack('<%dH' % len(kept), *kept))
    pack.change(name, b''.join(row for one in lists for row in one))


def by_map(starts, rows, maps):
    return [(n, row) for n in maps for row in rows[starts[n]:starts[n + 1]]]


def chest(record):
    if record[3] & 0x04:
        x, y, low, high, contents = record
        return x, y, (low | high << 8) & 0x1FF, NEW_ITEM, contents
    return field_map.chest(record)


def place_bytes(place):
    return place.to_bytes(3, 'little')


def call(place):
    return bytes((CALL,)) + place_bytes(place)


def scripts(pack, us):
    """The new scripts, and what starts them."""
    entrances, objects, triggers = script_rows(us)
    found = Scripts(us, pack.blocks_of('dialog_messages'), len(pack.data('event_script')))
    for place in entrances.values():
        found.follow(place)
    for _, (place, *rest) in objects:
        if place and not rest[SPECIAL_KIND]:
            found.follow(place)
    for _, (place, *_) in triggers:
        found.follow(place)
    found.follow(CRUSADER_TOLD)
    found.follow(AUCTION)
    pack.add('event_script', found.finish())

    def own(commands):
        """A short script of our own; its place."""
        at = len(pack.data('event_script'))
        pack.add('event_script', commands + bytes((RETURN,)))
        return at

    old = struct.unpack('<%dI' % OLD_MAPS, pack.data('map_entrance_scripts')[:4 * OLD_MAPS])
    entered = list(old) + [0] * (MAPS - OLD_MAPS)
    for number, place in sorted(entrances.items()):
        place = found.moved(place)
        entered[number] = own(call(place) + call(entered[number])) if entered[number] else place
    pack.change('map_entrance_scripts', struct.pack('<%dI' % MAPS, *entered))
    lengthened(pack, 'map_object_starts', 'map_objects', field_map.OBJECT, [
        (number, (found.moved(row[0]) if row[0] and not row[1 + SPECIAL_KIND] else row[0], *row[1:]))
        for number, row in objects])
    lengthened(pack, 'map_trigger_starts', 'map_triggers', world_ground.TRIGGER, [
        (number, (found.moved(place), x, y)) for number, (place, x, y) in triggers])

    def changed(at, before, after):
        if not pack.data('event_script').startswith(before, at):
            raise ValueError('the script at %05X is not what it was' % at)
        pack.put('event_script', at, after)

    changed(CRUSADER_FOUND, CRUSADER_COMMANDS, call(own(CRUSADER_COMMANDS + call(found.moved(CRUSADER_TOLD)))))
    changed(AUCTION_JUMP, AUCTION_BEFORE, AUCTION_BEFORE[:3] + place_bytes(found.moved(AUCTION)))


def maps(rom, pack, us):
    masks = rom.u8(field_map.SIZE_MASKS, 4)
    new = range(OLD_MAPS, MAPS)
    pack.change_blocks('map_layouts', pack.blocks_of('map_layouts') + field_map.unpacked(
        us, LAYOUT_DATA, us.u24(LAYOUT_PLACES, LAYOUTS)[OLD_LAYOUTS:]))
    records = {n: bytes(field_map.properties(us.bytes(PROPERTIES + n * 33, 33), masks)) for n in (*CHANGED_MAPS, *new)}
    for n in CHANGED_MAPS:
        pack.put('map_property_records', n, records[n])
    for n in new:
        pack.add('map_property_records', records[n])

    exits = field_map.long_exit_rows(us, LONG_EXITS, MAPS)
    lengthened(pack, 'long_exit_starts', 'long_exits', field_map.LONG_EXIT, by_map(*exits, (229, 230, *new)))
    starts = field_map.runs(us.u16(CHEST_STARTS, MAPS), 0, 5)
    chests = [chest(us.u8(CHESTS + n * 5, 5)) for n in range(starts[-1])]
    lengthened(pack, 'chest_starts', 'chests', field_map.CHEST, by_map(starts, chests, new[:-1]))   # none in the last

    # whom one meets
    pack.put('encounter_groups', NEW_GROUPS[0], us.bytes(ENCOUNTER_GROUPS, 8 * len(NEW_GROUPS)))
    groups, rates = us.u8(MAP_GROUPS, MAPS), us.u8(MAP_RATES, MAPS // 4)
    pack.put('map_encounters', OLD_MAPS, bytes(
        value for n in new for value in (groups[n], rates[n >> 2] >> 2 * (n & 3) & 3)))
    pack.put('event_battle_groups', NEW_EVENT_BATTLES[0], us.bytes(EVENT_BATTLES, 4 * len(NEW_EVENT_BATTLES)))


# ---- the monsters ----

OLD_MONSTERS, OLD_BATTLES, OLD_COLOURS = 384, 576, 768
MONSTER_RECORDS, MONSTER_LOOT, CONTROL_ATTACKS, SKETCH_ATTACKS = 0x73798A, 0x71BB9C, 0x726B86, 0x5F78EE
ATTACK_LOOKS, FOOT_OFFSETS = 0x71C238, 0x5FC120
MONSTER_SCRIPTS, MONSTER_SCRIPT_DATA = 0x727FD8, 0x728326
STEP_LENGTHS = 0xC21DAF                 # the original's
# Pictures: records of three numbers, then the colours, eight to a row. The new monsters' are so many behind their
# numbers; between them and the others are those that the espers show themselves with.
PICTURES, PICTURE_BYTES, PICTURES_FURTHER = 0x6E7004, 6, 36
PICTURE_ART, SHAPES, PICTURE_COLOURS, NEW_COLOURS = 0x58FF64, 0x6EAA90, 0x6E7AD0, 687
SHAPE_LARGE, FEW_COLOURS = 1, 2         # marks of a picture
BATTLE_RECORDS, FORMATIONS = 0x61B928, 0x61C33C
BATTLE_GILGAMESH, OLD_BATTLE_SONGS = 0x27E, 8
SAID = range(141, 160)                  # what they say


def picture(us, number):
    """A picture taken apart: its tiles, its row of colours there, its size and its rows."""
    first, marks, shape = us.u16(PICTURES + number * PICTURE_BYTES, 3)
    large = marks & SHAPE_LARGE
    side = 16 if large else 8
    drawn = us.u16(SHAPES + shape, side) if large else us.u8(SHAPES + shape, side)
    rows = [sum((row >> side - 1 - column & 1) << column for column in range(side)) for row in drawn]
    rows += [0] * (btlgfx_enemies.SIDE - side)
    count = sum(bin(row).count('1') for row in rows)
    used = 0
    for row in rows:
        used |= row
    height = rows.index(0) if 0 in rows else btlgfx_enemies.SIDE
    return advance.dots(us.bytes(PICTURE_ART + first * 16, count * 32)), marks >> 4, used.bit_length(), height, rows


def picture_colours(us, row):
    return us.bytes(PICTURE_COLOURS + 16 * row, 32)


def monster_pictures(pack, us):
    """Behind the espers' ones."""
    records, art, places = b'', b'', {}
    before = len(pack.data('enemy_picture_tiles')) // DOTS
    for n in range(OLD_MONSTERS, MONSTERS):
        own, colours, width, height, rows = picture(us, n + PICTURES_FURTHER)
        if own not in places:
            places[own] = before + len(art) // DOTS
            art += own
        records += struct.pack('<' + btlgfx_enemies.ENEMY_PICTURE, places[own], colours - NEW_COLOURS + OLD_COLOURS,
                               width, height, *rows)
    pack.add('enemy_pictures', records)
    pack.add('enemy_picture_tiles', art)


def monster_scripts(rom, pack, us):
    """Each new monster's two scripts, behind the others."""
    lengths = rom.u8(STEP_LENGTHS, 16)
    first = len(pack.data('script_steps')) // battle_script.STEP_BYTES
    steps = bytearray()

    def walk(place):
        while True:
            step = us.bytes(place, battle_script.STEP_BYTES)
            steps.extend(step)
            order = step[0] - battle_script.FIRST_ORDER
            place += lengths[order if order >= 0 else battle_script.ATTACK_ORDER]
            if step[0] == battle_script.SCRIPT_END:
                return place

    starts = []
    for place in us.u16(MONSTER_SCRIPTS + 2 * OLD_MONSTERS, MONSTERS - OLD_MONSTERS):
        starts.append(first + len(steps) // battle_script.STEP_BYTES)
        behind = walk(MONSTER_SCRIPT_DATA + place)
        if us.u8(behind)[0] == battle_script.SCRIPT_END:
            starts.append(battle_script.NO_SCRIPT_STEP)
        else:
            starts.append(first + len(steps) // battle_script.STEP_BYTES)
            walk(behind)
    pack.add('script_steps', steps)
    pack.add('monster_scripts', struct.pack('<%dH' % len(starts), *starts))


def monsters(rom, pack, us):
    def add(name, place, size, make=bytes):
        pack.add(name, b''.join(make(us.bytes(place + n * size, size)) for n in range(OLD_MONSTERS, MONSTERS)))

    record = struct.Struct('<3I4H20B')
    add('monster_records', MONSTER_RECORDS, 32, lambda data: record.pack(*battle_script.monster(data)))
    add('monster_loot', MONSTER_LOOT, 4)
    add('control_attacks', CONTROL_ATTACKS, 4)
    add('sketch_attacks', SKETCH_ATTACKS, 2)
    add('monster_attack_looks', ATTACK_LOOKS, 1)
    behind(pack, 'monster_foot_offsets', OLD_MONSTERS, us.bytes(FOOT_OFFSETS + OLD_MONSTERS, MONSTERS - OLD_MONSTERS))
    monster_scripts(rom, pack, us)
    monster_pictures(pack, us)
    pack.add('enemy_palette_colours', us.bytes(PICTURE_COLOURS + 16 * NEW_COLOURS, 16 * (COLOURS - OLD_COLOURS)))

    for n in range(OLD_BATTLES, BATTLES):
        battle = bytearray(battle_script.battle(us.bytes(BATTLE_RECORDS + n * 4, 4)))
        if n == BATTLE_GILGAMESH:
            battle[-1] = OLD_BATTLE_SONGS
        pack.add('battle_records', battle)
        data = us.bytes(FORMATIONS + n * 15, 15)
        pack.add('formation_records', struct.pack('<6H2B', *battle_script.formation(data)))
        pack.add('battle_formations', bytes(btlgfx_party.formation(data)))
    pack.add('battle_songs', bytes([music.OLD_SONGS]))          # he has a song of his own


def behind(pack, name, first, data):
    """Entries from a number on, whatever empty ones there were."""
    element, _ = pack.shape(name)
    pack.change(name, pack.data(name)[:first * element] + data)


# ---- things, spells, espers ----

ITEM_RECORDS, ITEM_LOOKS, ATTACK_RECORDS, SUMMON_RECORDS = 0x62CC64, 0x629CAA, 0x62BC34, 0x62CBAE
ESPER_RECORDS, ESPER_ORDER, ESPER, MATCHES = 0x62A480, 0x62CC40, 11, 0x62A618
OLD_ITEMS, OLD_SPELLS, OLD_ESPERS, SUMMONS = 256, 54, 27, 8
NO_EFFECT, EFFECT_NEEDLES, EFFECT_VALOR = 0, 0x1A, 88   # of AttackEffect in src/battle/battle_rules.h
EFFECTS = {0xFF: NO_EFFECT, 0x1A: EFFECT_NEEDLES, 0x59: EFFECT_NEEDLES, 0x5A: EFFECT_NEEDLES, 0x5B: EFFECT_VALOR}


def things(rom, pack, us):
    evasion = rom.s16(0xC21105, menu_items.EVASION_STEPS)
    one = struct.Struct('<4BH2BH2B8B6b13BxIH2x')
    new = range(OLD_ITEMS, ITEMS)
    pack.add('item_records', b''.join(
        one.pack(*menu_items.item(us.u8(ITEM_RECORDS + n * 30, 30), evasion)) for n in new))
    pack.add('item_looks', bytes(value for n in new for value in btlgfx_acts.item_look(us.u8(ITEM_LOOKS + 1 + n)[0])))

    places = [ATTACK_RECORDS + n * battle_rules.ATTACK for n in range(OLD_SPELLS, SPELLS)]
    places += [SUMMON_RECORDS + n * battle_rules.ATTACK for n in range(SUMMONS)]
    for place in places:
        record = bytearray(us.bytes(place, battle_rules.ATTACK))
        record[battle_rules.EFFECT] = EFFECTS[record[battle_rules.EFFECT]]
        pack.add('attack_records', struct.pack('<10B2xI', *battle_rules.attack(record)))
    pack.add('esper_records', us.bytes(ESPER_RECORDS + OLD_ESPERS * ESPER, (ESPERS - OLD_ESPERS) * ESPER))
    pack.change('esper_list_order', bytes(place - 1 for place in us.u8(ESPER_ORDER, ESPERS)))

    # the colosseum: whom a new thing brings and what is won, with bits that make either a number from 256 on
    rows = b''
    for n in new:
        rival, prize, secret = struct.unpack('<HBB', us.bytes(MATCHES + 4 * n, 4))
        rows += struct.pack('<2HB3x', rival & 0xFF | (rival >> 12 & 1) << 8, prize | (rival >> 8 & 1) << 8, secret != 0)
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


# ---- the words ----

# in the dialogue's store: where each kind begins, counted from its first
SPELL_NAMES, ACT_NAMES, MONSTER_NAMES, MONSTER_ATTACKS, ENEMY_TEXTS = 5101, 5392, 5670, 3262, 3685
ONLY_LETTERS = 3251                     # a message that shows letters, which nobody says
# and in the menus'
MENU_ITEM_NAMES, ITEM_TEXTS, CROWN_NAME, CROWN_TEXT = 378, 1529, 1480, 1891
MENU_SPELL_NAMES, ESPER_NAMES, SPELL_TEXTS, ESPER_TEXTS = 2648, 2651, 2655, 2658
ESPER_ACTS = 0, 1, 2, 3                 # of the acts, what each esper's is called
JAPANESE_ACT_LETTERS = 9                # the longest new names; the others have eight


def all_words(pack, rom):
    """What is new to read, in one language."""
    version = rom.version

    def names(name, numbers, first=None, make=words.name, store='dialogue'):
        element, _ = pack.shape(name)
        texts = (make(rom.text(store, n), version, element) for n in numbers)
        behind(pack, name, pack.shape(name)[1] if first is None else first, b''.join(texts))

    def blocks(name, texts):
        pack.change_blocks(name, pack.blocks_of(name) + texts)

    widths = pack.data('letter_widths') if version == 'us' else None
    blocks('dialog_messages', [
        b'\0' if n == ONLY_LETTERS else words.dialogue(rom.text('dialogue', n), version, widths)
        for n in range(MESSAGES, MESSAGES + NEW_MESSAGES)])
    blocks('map_titles', [words.dialogue(rom.text('dialogue', TITLE_TEXTS + n), version, widths)
                          for n in range(TITLES - OLD_TITLES)])

    if version == 'jp':
        for name in ('attack_names', 'enemy_attack_names'):
            element, _ = pack.shape(name)
            old = pack.data(name)
            pack.widen(name, JAPANESE_ACT_LETTERS, b''.join(
                old[at:at + element].ljust(JAPANESE_ACT_LETTERS, bytes([BLANK])) for at in range(0, len(old), element)))
    names('attack_names', [*range(SPELL_NAMES + OLD_SPELLS, SPELL_NAMES + SPELLS),
                           *range(ACT_NAMES, ACT_NAMES + SUMMONS)])
    names('summon_act_names', [ACT_NAMES + n for n in ESPER_ACTS])
    names('esper_names', range(ESPER_NAMES, ESPER_NAMES + ESPERS - OLD_ESPERS), store='menus')
    names('monster_names', range(MONSTER_NAMES + OLD_MONSTERS, MONSTER_NAMES + MONSTERS), OLD_MONSTERS)
    names('enemy_attack_names', range(MONSTER_ATTACKS + OLD_MONSTERS, MONSTER_ATTACKS + MONSTERS), OLD_MONSTERS)
    for name, make, first, count in (
            ('item_names', words.item_name, MENU_ITEM_NAMES + OLD_ITEMS, ITEMS - OLD_ITEMS),
            ('spell_names', words.spell_name, MENU_SPELL_NAMES, SPELLS - OLD_SPELLS)):
        letters = pack.shape(name)[0] - 1       # but for the little picture
        pack.add(name, b''.join(make(rom, first + n, letters) for n in range(count)))
    pack.put('rare_item_names', RARE_ITEMS - 1, words.name(rom.text('menus', CROWN_NAME), version,
                                                           pack.shape('rare_item_names')[0]))

    def explained(first, count):
        return [words.menu_text(rom.text('menus', first + n), version) for n in range(count)]

    blocks('item_texts', explained(ITEM_TEXTS + OLD_ITEMS, ITEMS - OLD_ITEMS))
    blocks('spell_texts', explained(SPELL_TEXTS, SPELLS - OLD_SPELLS))
    blocks('esper_texts', explained(ESPER_TEXTS, ESPERS - OLD_ESPERS))
    texts = pack.blocks_of('rare_item_texts')
    texts[RARE_ITEMS - 1:RARE_ITEMS] = explained(CROWN_TEXT, 1)
    pack.change_blocks('rare_item_texts', texts)
    pack.change_blocks('enemy_texts', [
        words.said(rom.text('dialogue', ENEMY_TEXTS + n), version) if n in SAID else text
        for n, text in enumerate(pack.blocks_of('enemy_texts'))])


def name_kinds(pack):
    """The first monster of each name."""
    names, first = pack.data('monster_names'), {}
    letters, count = pack.shape('monster_names')
    pack.change('monster_name_kinds', struct.pack('<%dH' % count, *(
        first.setdefault(names[n * letters:(n + 1) * letters], n) for n in range(count))))


# ---- all of it ----

# Sections with room for what is new, by how many entries they have then: where nothing is new, empty ones are added.
# The Japanese version's rare items were more from the start.
ROOM = {
    'map_property_records': MAPS, 'map_entrance_scripts': MAPS,
    'monster_records': MONSTERS, 'monster_loot': MONSTERS, 'control_attacks': MONSTERS, 'sketch_attacks': MONSTERS,
    'monster_attack_looks': MONSTERS, 'monster_foot_offsets': MONSTERS, 'enemy_attack_names': MONSTERS,
    'monster_scripts': MONSTERS, 'monster_names': MONSTERS, 'monster_name_kinds': MONSTERS,
    'enemy_pictures': btlgfx_enemies.PICTURES + MONSTERS - OLD_MONSTERS, 'enemy_palette_colours': COLOURS,
    'battle_records': BATTLES, 'formation_records': BATTLES, 'battle_formations': BATTLES,
    'battle_songs': OLD_BATTLE_SONGS + 1,
    'item_records': ITEMS, 'item_names': ITEMS, 'item_looks': ITEMS,
    'attack_records': ATTACKS, 'attack_names': ATTACKS - 81, 'summon_act_names': ESPERS, 'spell_names': SPELLS,
    'esper_records': ESPERS, 'esper_names': ESPERS, 'esper_list_order': ESPERS, 'colosseum_matches': ITEMS,
    'arena_places': RIVALS, 'rival_pictures': RIVALS, **animations.ROOM, **music.ROOM,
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
    pack.add('anim_frame_starts', pack.data('anim_frame_starts')[-4:] * (animations.FRAMES + 1 - there))


def build(roms, english, japanese):
    """What is new, if it can be had, and room for it in any case, in the packs of both versions."""
    same = [name for name in english.names & japanese.names
            if english.shape(name) == japanese.shape(name) and english.data(name) == japanese.data(name)]
    names = english.data('rare_item_names')     # a blank more for the longest name
    english.widen('rare_item_names', RARE_LETTERS, b''.join(
        names[at:at + 13] + bytes([BLANK]) for at in range(0, len(names), 13)))
    english.add('rare_item_names', bytes([BLANK]) * RARE_LETTERS * (RARE_ITEMS - 20))
    english.change_blocks('rare_item_texts', english.blocks_of('rare_item_texts') + [b'\0'] * (RARE_ITEMS - 20))
    animations.empty(english)
    more = advance.both()
    room = len(english.data('event_script')) + SCRIPT_ROOM
    questions = MESSAGES + NEW_MESSAGES - 3
    if more:
        us, _ = more
        for pack, rom in zip((english, japanese), more):
            all_words(pack, rom)
    after_the_end_at = after_the_end.add_scripts(english, questions, more is not None)
    if more:
        scripts(english, us)
        maps(roms[0], english, us)
        monsters(roms[0], english, us)
        name_kinds(english)
        rivals = things(roms[0], english, us)
        rival_pictures(roms[0], english, rivals)
        backs = [picture(us, number) for number in animations.BACKS]
        animations.build(english, us, [(one, picture_colours(us, one[1])) for one in backs])
        music.build(english, us)
        monster_pictures(japanese, us)
        rival_pictures(roms[1], japanese, rivals)
        animations.pictures(japanese, us)
    for pack in (english, japanese):
        make_room(pack)
    if len(english.data('event_script')) > room:
        raise ValueError('the scripts are longer than their room')
    english.add('event_script', bytes((RETURN,)) * (room - len(english.data('event_script'))))
    if not more:
        after_the_end.add_questions(english, 'us', questions)
        after_the_end.add_questions(japanese, 'jp', questions)
    for name in same:
        japanese.change(name, english.data(name))
    english.numbers('bonus_places', 'u32', [int(more is not None), after_the_end_at])
    return more is not None
