"""menu_gear.py: words, windows, places of the hand and lines of the screens for equipment, relics and the status
(src/data/menu_gear_tables.h). The orders are those of the numbers there."""
from convert.menu_core import (BOX, HAND_LAYOUT, LINE_RUN, MAP_PLACE, boxes, hand_layouts, line_runs, map_places, pointers,
                               sprite_lists, text, texts)

LEVELS, FALLEN_LETTERS = 98, 8
COMMAND_CHANGES, FIRST_CHANGE = 5, 0x40         # the bit of the first, then downwards
TITLES, TITLE_LETTERS = 45, 7
LETTER_ROWS = 16
LAYER_3_MAP = 0x7849


def build_hands(rom, pack):
    """The layouts, and the places each one has behind it."""
    ver = rom.ver
    hands = [(ver(0xC32F85, 0xC33020), 7), (ver(0xC33042, 0xC330DD), 4), (ver(0xC38E5F, 0xC395D4), 4),
             (ver(0xC38E7B, 0xC395F0), 4), (ver(0xC38EA6, 0xC3961B), 9), (ver(0xC38ECC, 0xC39641), 2),
             (ver(0xC38EE4, 0xC39659), 2), (ver(0xC36412, 0xC36A5B), 16)]
    if rom.jp:
        hands += [(0xC3C08E, 6), (0xC3C0AE, 56)]
    pack.records('menu_gear_hand_layouts', HAND_LAYOUT, hand_layouts(rom, [place for place, _ in hands]))
    pack.raw('menu_gear_hand_places', b''.join(rom.bytes(place + 5, count * 2) for place, count in hands), 2)


def build_boxes(rom, pack):
    gear = rom.ver(0xC3947F, 0xC39C6E)
    places = [gear + 4 * n for n in range(6)]
    places.append(rom.ver(0xC3902E, 0xC397D7))
    places += [rom.ver(0xC35F81, 0xC365D7), rom.ver(0xC35F79, 0xC365CF), rom.ver(0xC35F7D, 0xC365D3)]
    commands = rom.ver(0xC35F85, 0xC365DB)
    places += [commands, commands + 4]
    if rom.jp:
        places += [0xC3C238, 0xC3C23C, 0xC3C240]
    pack.records('menu_gear_boxes', BOX, boxes(rom, places))


def build_texts(rom, pack):
    ver = rom.ver

    def of(table, count, tall=False, stacked=False):
        return [text(place, tall, stacked) for place in pointers(rom, table, count)]

    # equipment and relics: layer 3's map is 32 wide there, and 64 high
    items = [text(ver(*places), True, True) for places in (
        (0xC3A2BA, 0xC3AAC8), (0xC3A2C3, 0xC3AACE),
        (0xC3A309, 0xC3AB0E), (0xC3A311, 0xC3AB14), (0xC3A2EA, 0xC3AAF1),
        (0xC3A40F, 0xC3AC33),
        (0xC3A3EB, 0xC3AC03), (0xC3A3F3, 0xC3AC0E), (0xC3A3FD, 0xC3AC1B), (0xC3A405, 0xC3AC26))]
    items += of(ver(0xC3A2A6, 0xC3AAB4), 4, True, True)
    items += of(ver(0xC3A2AE, 0xC3AABC), 2, True, True)
    items += of(ver(0xC3A2B2, 0xC3AAC0), 2, True, True)
    items += of(ver(0xC3A2B6, 0xC3AAC4), 2, True, True)
    items += of(ver(0xC3A34D, 0xC3AB44), 14, False, True)
    items += of(ver(0xC3A369, 0xC3AB60), 4, True, True)
    # the status screen
    items += of(ver(0xC3645B, 0xC36A9E), 4)
    items += of(ver(0xC36455, 0xC36A98), 3)
    items += of(ver(0xC36437, 0xC36A80), ver(15, 12))
    items += of(ver(0xC36463, 0xC36AA6), 6, True)
    # the members' panels
    items += of(ver(0xC33741, 0xC33809), 12)
    items += of(ver(0xC33731, 0xC337F9), 8)
    if rom.jp:
        items += [text(place, True, True) for place in (0xC3ABD6, 0xC3ABDF, 0xC3ABE8, 0xC3ABF1, 0xC3ABFA)]
        items += of(0xC3A9F8, 24, True, True)
        items += [text(0xC3C251, True), text(0xC3C244)]
    texts(rom, pack, 'menu_gear_texts', items)
    pack.numbers('text_fallen', 'u8', rom.u8(ver(0xC3371B, 0xC337E3), FALLEN_LETTERS) + [0])


def build_places(rom, pack):
    vitals = [rom.ver(*places) for places in ((0xC3332D, 0xC333C8), (0xC33379, 0xC33414), (0xC333C5, 0xC33460),
                                              (0xC33411, 0xC334AC), (0xC36096, 0xC366EC))]
    pack.records('menu_gear_vitals', '15B', [sum(map_places(rom.u16(place, 5)), ()) for place in vitals])
    worn = rom.u8(rom.ver(0xC38FD5, 0xC3977E), 12)
    pack.records('menu_worn_places', '2B', zip(worn[:6], worn[6:]))


def build_sword_names(rom, pack):
    """The Japanese version's screen for naming a sword technique."""
    pack.raw('character_titles', rom.bytes(0xCF3B40, TITLES * TITLE_LETTERS), TITLE_LETTERS)
    words = rom.u16(0xC3C18A, 2 * LETTER_ROWS)
    rows = []
    for offset, cell in zip(words[0::2], words[1::2]):
        _, x, y = map_places([LAYER_3_MAP + offset])[0]
        rows.append((cell & 0x3FF, x, y, cell >> 10 & 7))
    pack.records('sword_letter_rows', 'H3Bx', rows)
    pack.numbers('sword_gauge_pieces', 'u8', rom.u8(0xC3C231, 7))
    pack.records('sword_letters_down_lines', LINE_RUN, line_runs(rom, 0xC3BDF3))
    pack.records('sword_letters_across_lines', LINE_RUN, line_runs(rom, 0xC3BDE6))


def build(rom, pack):
    ver = rom.ver
    pack.numbers('level_experience', 'u16', rom.u16(0xED8220, LEVELS))
    pack.numbers('items_not_chosen', 'u8', rom.u8(0xED82E4, 10))
    changes = rom.u8(ver(0xC36198, 0xC367EE), 2 * COMMAND_CHANGES)
    pack.records('relic_command_changes', '3B',
                 [(FIRST_CHANGE >> n, changes[n], changes[n + COMMAND_CHANGES]) for n in range(COMMAND_CHANGES)])

    build_hands(rom, pack)
    build_boxes(rom, pack)
    build_texts(rom, pack)
    build_places(rom, pack)

    pack.records('menu_gear_spacing_lines', LINE_RUN, line_runs(rom, ver(0xC395D8, 0xC39DC7)))
    pack.records('menu_gear_across_lines', LINE_RUN, line_runs(rom, ver(0xC39564, 0xC39D53)))
    pack.records('menu_gear_list_lines', LINE_RUN, line_runs(rom, ver(0xC39571, 0xC39D60)))

    pictures = pointers(rom, ver(0xD8EC25, 0xD8ECAF), 7)
    if rom.jp:
        pictures += [0xC3C34E] + pointers(rom, 0xC3C39F, 2)
    sprite_lists(rom, pack, 'menu_gear_pictures', pictures)

    if rom.jp:
        build_sword_names(rom, pack)
