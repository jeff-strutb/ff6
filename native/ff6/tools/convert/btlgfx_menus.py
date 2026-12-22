"""btlgfx_menus.py: the names, row texts, reels and places of the battle's menus (src/data/btlgfx_menus_tables.h)."""
from .pictures import cells, tiles

ROW_CODES = 24                  # room for the longest row
CODES_END, FIRST_LETTER = 0, 0x20
CODE_COLOURS = 4                # its operand says how the letters after it look


def palette(look):
    """The palette in the byte that says how a cell looks."""
    return look >> 2 & 7


def row_text(rom, place):
    """A row's letters and codes up to its end, colours as palettes. Every code in these rows has one operand."""
    out = []
    while True:
        code = rom.u8(place, 1)[0]
        place += 1
        out.append(code)
        if code == CODES_END:
            return out + [0] * (ROW_CODES - len(out))
        if code < FIRST_LETTER:
            operand = rom.u8(place, 1)[0]
            place += 1
            out.append(palette(operand) if code == CODE_COLOURS else operand)


def names(rom, pack, name, place, count, letters):
    pack.raw(name, rom.bytes(place, count * letters), letters)


def build(rom, pack):
    names(rom, pack, 'esper_names', rom.ver(0xE6F6E1, 0xED750E), 27, 8)
    names(rom, pack, 'dance_names', rom.ver(0xE6FF9D, 0xED7C51), 8, rom.ver(12, 8))
    names(rom, pack, 'monster_names', rom.ver(0xCFC050, 0xCFC800), 416, rom.ver(10, 8))

    # The Japanese rows of three spells, of two lores and of two items lie elsewhere than the rows they stand for.
    for name, us, jp in (('spell_row_text', 0xC2E036, 0xC2DFD8), ('lore_row_text', 0xC2E045, 0xC2DFED),
                         ('magitek_row_text', 0xC2E04D, 0xC2DFFB), ('dance_row_text', 0xC2E05A, 0xC2E008),
                         ('rage_row_text', 0xC2E067, 0xC2E015), ('item_row_text', 0xC2E074, 0xC2E022),
                         ('item_pair_row_text', 0xC14BA9, 0xC2E022), ('esper_row_text', 0xC2E083, 0xC2E035)):
        pack.numbers(name, 'u8', row_text(rom, rom.ver(us, jp)))

    pack.raw('menu_step_lists', rom.bytes(rom.ver(0xC2E348, 0xC2E30A), 19 * 4), 4)

    for name, us, jp in (('control_hand_places', 0xC17A33, 0xC179D7), ('command_hand_places', 0xC17A3B, 0xC179D7),
                         ('cross_hand_places', 0xC17A43, 0xC179DF)):
        pack.raw(name, rom.bytes(rom.ver(us, jp), 8), 2)
    for name, us, jp, count in (
            ('spell_hand_columns', 0xC1827D, 0xC18219, 3), ('hand_menu_columns', 0xC18280, 0xC1821C, 2),
            ('tools_hand_columns', 0xC18282, 0xC1821C, 2), ('item_menu_columns', 0xC18284, 0xC1821C, 2),
            ('rage_hand_columns', 0xC18286, 0xC1821E, 2), ('dance_hand_columns', 0xC18284, 0xC1821E, 2),
            ('lore_hand_columns', 0xC18288, 0xC18220, 2), ('list_hand_rows', 0xC1828A, 0xC18222, 4),
            ('magitek_targeting', 0xC19101, 0xC190B7, 8), ('magitek_attacks_full', 0xC19109, 0xC190BF, 8),
            ('magitek_attacks_short', 0xC19111, 0xC190C7, 8), ('slot_luck_masks', 0xC17EDE, 0xC17E7A, 6)):
        pack.numbers(name, 'u8', rom.u8(rom.ver(us, jp), count))

    pack.raw('slot_reels', bytes(rom.u16(0xC2A800, 3 * 16)), 16)
    pack.raw('slot_picture_cells', cells(rom.u16(rom.ver(0xC14958, 0xC14913), 6)), 6)
    count = 7 * rom.ver(3, 2)
    label_tiles = rom.u8(rom.ver(0xC14A34, 0xC149E1), count)
    looks = rom.u8(rom.ver(0xC14A49, 0xC149EF), count)
    pack.raw('label_cells', cells([tile | look << 8 for tile, look in zip(label_tiles, looks)]), 7 * 6)

    pack.raw('gauge_tiles', rom.bytes(rom.ver(0xC168A9, 0xC168C4), 32 * 4), 4)
    pack.numbers('tech_figure_colors', 'u8', [palette(look) for look in rom.u8(0xC2A860, 15)])
    pack.raw('small_letters', tiles(rom.bytes(0xC47FC0, 256 * 16), 2), 64)
