"""menu_items.py: the items and espers (src/data/menu_items_tables.h), and what the bag's and the skills' screens show
(src/data/menu_items_screens.h)."""
from convert.menu_core import (BOX, HAND_LAYOUT, LINE_RUN, MAP_PLACE, boxes, hand_layouts, line_runs, map_places,
                               pointers, text, texts)
from convert.pictures import cells

ITEMS = 256
ITEM = 30                   # bytes of a record
EVASION_STEPS = 11
ESPERS = 27
ESPER = 11


def added(nibble):
    """A bonus of a nibble: 0 to 7 as it stands, from 8 on that less 8, taken away."""
    return 8 - nibble if nibble & 8 else nibble


def pair(at, record):
    return record[at] | record[at + 1] << 8


def item(record, evasion):
    kind, spell, effect = record[0], record[18], record[27]
    return (kind & 7, kind >> 4 & 1, kind >> 5 & 1, kind >> 6 & 1, pair(1, record), record[3], record[4],
            pair(6, record), record[5], record[8], record[9], record[10], record[11], record[12], record[13],
            record[14], record[15], record[20],
            added(record[16] & 15), added(record[16] >> 4), added(record[17] & 15), added(record[17] >> 4),
            evasion[record[26] & 15], evasion[record[26] >> 4],
            spell & 0x3F, spell >> 6 & 1, spell >> 7,
            record[19], record[19], record[21], record[21], record[22], record[23], record[24], record[25],
            effect, 0xFF if effect & 0x80 else effect, pair(21, record) | pair(23, record) << 16, pair(28, record))


def build(rom, pack):
    evasion = rom.s16(rom.ver(0xC21105, 0xC210FD), EVASION_STEPS)
    records = rom.u8(0xD85000, ITEMS * ITEM)
    pack.records('item_records', '4BH2BH2B8B6b13BxIH2x',
                 [item(records[at:at + ITEM], evasion) for at in range(0, ITEMS * ITEM, ITEM)])
    espers = rom.u8(rom.ver(0xD86E00, 0xE6F567), ESPERS * ESPER)
    pack.records('esper_records', '11B', [espers[at:at + ESPER] for at in range(0, ESPERS * ESPER, ESPER)])

    build_explanations(rom, pack)
    build_lists(rom, pack)
    build_texts(rom, pack)
    build_screens(rom, pack)


# ---- what explains a thing ----

def explanation(rom, place):
    """The letters of one text and its 0. A code from 0x1C to 0x1F has a letter behind it, which may be 0."""
    size = 0
    while True:
        code = rom.u8(place + size)[0]
        size += 2 if 0x1C <= code <= 0x1F else 1
        if code == 0:
            return rom.bytes(place, size)


def build_explanations(rom, pack):
    for name, count, offsets, letters in (
            ('item_texts', ITEMS, rom.ver(0xED7AA0, 0xD86E00), 0xED6400),
            ('rare_item_texts', rom.ver(20, 30), 0xCEFB60, rom.ver(0xCEFCB0, 0xCEFC90)),
            ('spell_texts', 54, rom.ver(0xD8CF80, 0xE6F690), 0xD8C9A0),
            ('lore_texts', 24, rom.ver(0xED7A70, 0xCFFF3E), rom.ver(0xED77A0, 0xEDFE00)),
            ('swordtech_texts', 8, 0xCFFFAE, 0xCFFD00),
            ('blitz_texts', 8, 0xCFFF9E, 0xCFFC00),
            ('esper_texts', ESPERS, 0xCFFE40, rom.ver(0xCF3940, 0xD8CDA0)),
            ('esper_bonus_texts', 17, rom.ver(0xEDFFD0, 0xCFFF6E), rom.ver(0xEDFE00, 0xD0F600))):
        pack.blocks(name, [explanation(rom, letters + offset) for offset in rom.u16(offsets, count)])


# ---- lists and names ----

BLITZES, BLITZ, BLITZ_SIGNS = 8, 12, 10     # a blitz's record: its presses, and two bytes that are not shown


def build_lists(rom, pack):
    pack.numbers('arrange_kinds', 'u8', rom.u8(rom.ver(0xC326F5, 0xC32768), 17))
    pack.numbers('skill_kind_commands', 'u8', rom.u8(rom.ver(0xC34D78, 0xC35438), 7))
    pack.raw('magic_orders', rom.bytes(rom.ver(0xC34F49, 0xC35618), 24), 4)
    pack.numbers('esper_list_order', 'u8', [place - 1 for place in rom.u8(0xD1F9B5, ESPERS)])

    signs = rom.u16(rom.ver(0xC35C1C, 0xC36274), 15)
    presses = rom.u8(0xC47A40, BLITZES * BLITZ)
    pack.raw('blitz_signs', cells([signs[press] for at in range(0, BLITZES * BLITZ, BLITZ)
                                   for press in presses[at:at + BLITZ_SIGNS]]), 6 * BLITZ_SIGNS)

    letters = rom.ver(13, 8)
    pack.raw('rare_item_names', rom.bytes(0xCEFBA0, letters * rom.ver(20, 30)), letters)
    letters = rom.ver(9, 8)
    pack.raw('esper_bonus_names', rom.bytes(0xCFFEAE, letters * 17), letters)


# ---- texts ----

def build_texts(rom, pack):
    """By ItemsText of data/menu_items_screens.h."""
    def here(us, jp, tall=False):
        return [text(rom.ver(us, jp), tall)]

    def listed(us, jp, count, tall=False):
        return [text(place, tall) for place in pointers(rom, rom.ver(us, jp), count)]

    items = (here(0xC38D16, 0xC394A0, True) + listed(0xC38D10, 0xC3949A, 3, True) + here(0xC38E4A, 0xC395BF)
             + listed(0xC38D45, 0xC394CC, 14) + listed(0xC38D61, 0xC394E8, 4, True)
             + listed(0xC38D69, 0xC394F0, 4, True)
             + here(0xC38E1D, 0xC3958A, True)
             + here(0xC38E30, 0xC3959D) + here(0xC38E38, 0xC395A9) + here(0xC38E26, 0xC39591)
             + here(0xC38D71, 0xC394F8) + here(0xC38E41, 0xC395B5, True)
             + ([text(0xC35EE2, True)] if rom.jp else [0xC35889, 0xC3588E]) + here(0xC32948, 0xC329BB, True))
    for us, jp in ((0xC35C48, 0xC362A0), (0xC35C51, 0xC362A8), (0xC35C59, 0xC362AE), (0xC35C63, 0xC362B7),
                   (0xC35C6B, 0xC362C0), (0xC35C72, 0xC362C9), (0xC35C79, 0xC362D0)):
        items += here(us, jp, True)
    items += (listed(0xC35C81, 0xC362D6, 3) + here(0xC35CD1, 0xC36333) + here(0xC35CD5, 0xC36337)
              + ([0xC362DC, 0xC362E5] if rom.jp else [0xC35C87])
              + here(0xC35CB8, 0xC3631B, True) + here(0xC35CB0, 0xC36312, True) + here(0xC35C9F, 0xC36300, True)
              + here(0xC35CA7, 0xC36309, True) + here(0xC35C91, 0xC362EE, True) + here(0xC35C98, 0xC362F7, True)
              + here(0xC35CEA, 0xC3634C, True) + here(0xC35CE2, 0xC36343, True))
    texts(rom, pack, 'menu_items_texts', items)

    def ended(place):
        size = 0
        while rom.u8(place + size)[0]:
            size += 1
        return rom.bytes(place, size + 1)

    pack.raw('item_users_words', ended(rom.ver(0xC38D34, 0xC394BD)))
    pack.raw('esper_worn_words', ended(rom.ver(0xC35CD9, 0xC3633B)))
    pack.raw('esper_bonus_words', rom.bytes(rom.ver(0xC35CF7, 0xC36357), rom.ver(14, 11)) + b'\0')


# ---- the hand, windows, lines ----

def build_screens(rom, pack):
    """The hands by ItemsHand, the windows by ItemsBox."""
    hands = [rom.ver(*place) for place in (
        (0xC37D2B, 0xC384B2), (0xC37D53, 0xC384EE), (0xC37D98, 0xC38547), (0xC34B6F, 0xC35232), (0xC34BA9, 0xC3526C),
        (0xC34BDF, 0xC352B8), (0xC34C03, 0xC352DC), (0xC34C27, 0xC352DC), (0xC34C5B, 0xC35314), (0xC3598C, 0xC35FE1))]
    rows, places = [], b''
    for place, layout in zip(hands, hand_layouts(rom, hands)):
        rows.append((*layout, len(places) // 2))
        places += rom.bytes(place + 5, layout[4] * layout[5] * 2)
    pack.records('menu_items_hands', HAND_LAYOUT + 'H', rows)
    pack.raw('menu_items_hand_places', places, 2)

    windows = [rom.ver(*place) for place in (
        (0xC37E23, 0xC385D2), (0xC37E27, 0xC385D6), (0xC37E17, 0xC385C6), (0xC37E13, 0xC385C2), (0xC37E1B, 0xC385CA),
        (0xC37E1F, 0xC385CE),
        (0xC38A3B, 0xC391C5), (0xC38A3F, 0xC391C9), (0xC38A43, 0xC391CD),
        (0xC3583F, 0xC35E9E), (0xC35843, 0xC35EA2), (0xC35847, 0xC35EA6),
        (0xC34DA4, 0xC3546A), (0xC34DA0, 0xC35466), (0xC34DA8, 0xC3546E), (0xC34D9C, 0xC35462), (0xC34D98, 0xC3545E),
        (0xC34DB0, 0xC35476), (0xC34DAC, 0xC35472), (0xC34DB8, 0xC3547E), (0xC34DB4, 0xC3547A))]
    pack.records('menu_items_boxes', BOX, boxes(rom, windows))

    pack.records('item_user_places', MAP_PLACE, map_places(rom.u16(rom.ver(0xC38653, 0xC38DDD), 14)))
    figures = map_places(rom.u16(rom.ver(0xC34F12, 0xC355E1), 5))
    pack.records('skills_vitals', '15B', [[number for place in figures for number in place]])

    for name, place in (('item_across_lines', rom.ver(0xC37EDA, 0xC38689)),
                        ('item_list_lines', rom.ver(0xC37EE7, 0xC38696)),
                        ('item_letter_lines', rom.ver(0xC37F57, 0xC38706)),
                        ('skill_across_lines', rom.ver(0xC34E72, 0xC35538)),
                        ('skill_list_lines', rom.ver(0xC34E7F, 0xC35545)),
                        ('skill_letter_lines', rom.ver(0xC34E26, 0xC354EC))):
        pack.records(name, LINE_RUN, line_runs(rom, place))
    pack.raw('list_slides', rom.bytes(rom.ver(0xC3815F, 0xC388E0), 36), 12)
