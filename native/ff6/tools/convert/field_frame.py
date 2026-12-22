"""field_frame.py: the tables of the field's main loop and screen (src/data/field_frame_tables.h)."""
from convert.pictures import cells, tiles

STRENGTH = 0x1F         # the strength in a byte of fixed colour; in these tables always of all three parts, a grey


def in_rows(values, length):
    return [values[at:at + length] for at in range(0, len(values), length)]


def signed(byte):
    return byte - 0x100 if byte & 0x80 else byte


def window_use(nibble):
    """How one layer uses the two windows: the cartridge has the inverting bit below the enabling one."""
    return (nibble >> 1 & 1) | (nibble & 1) << 1 | (nibble >> 3 & 1) << 2 | (nibble >> 2 & 1) << 3


def by_step(values, steps):
    """Lines of the dialogue window by step of its opening, 1 band to 9, 72 lines each; `steps` lists the ones that
    `values` has, one after the other."""
    rows = [[0] * 72 for _ in range(5)]
    at = 0
    for step in steps:
        lines = (2 * step + 1) * 8
        rows[step][:lines] = values[at:at + lines]
        at += lines
    if at != len(values):
        raise ValueError('lines of the dialogue window left over')
    return rows


def encounters(rom, pack):
    pack.records('encounter_groups', '4H', in_rows(rom.u16(0xCF4800, 256 * 4), 4))

    backgrounds = rom.u8(rom.ver(0xC0C27F, 0xC0C1B1), 16)
    rate_classes = rom.u8(rom.ver(0xC0C28F, 0xC0C1C1), 8)
    group_classes = rom.u8(rom.ver(0xC0C297, 0xC0C1C9), 8)
    pack.records('world_grounds', '4B',
                 [(backgrounds[n], backgrounds[8 + n], rate_classes[n], group_classes[n]) for n in range(8)])

    squares = []
    for groups, rates in zip(in_rows(rom.u8(0xCF5400, 2 * 64 * 4), 4), rom.u8(0xCF5800, 2 * 64)):
        squares += list(groups) + [rates >> 2 * ground & 3 for ground in range(4)]
    pack.raw('world_encounter_squares', bytes(squares), 64 * 8)

    groups = rom.u8(0xCF5600, 512)
    rates = rom.u8(0xCF5880, 128)
    pack.records('map_encounters', '2B', [(groups[n], rates[n >> 2] >> 2 * (n & 3) & 3) for n in range(512)])

    pack.records('world_encounter_rates', '4H', in_rows(rom.u16(rom.ver(0xC0C29F, 0xC0C1D1), 16), 4))
    pack.records('map_encounter_rates', '4H', in_rows(rom.u16(rom.ver(0xC0C2BF, 0xC0C1F1), 16), 4))


def new_game(rom, pack):
    word = rom.u16(0xC00004, 1)[0]
    x, y = rom.u8(0xC00006, 2)
    pack.records('first_map', 'HBBBx', [(word & 0x1FF, word >> 8 & 0xFE, x, y)])
    pack.numbers('starting_rages', 'u8', rom.u8(0xC47AA0, 32))
    pack.numbers('starting_lores', 'u8', rom.u8(0xE6F564, 3))
    pack.raw('starting_technique_names', rom.bytes(rom.ver(0xCF3C40, 0xD1F9D0), 48), 6)
    pack.numbers('starting_window_colours', 'u16', rom.u16(0xED1C02, 7))


def effects(rom, pack):
    # a row: layers 1 and 2, layers 3 and 4, sprites and the colour window, half a byte each; the fourth byte is unused
    pack.records('light_windows', '6B', [
        [window_use(row[layer // 2] >> 4 * (layer & 1) & 0xF) for layer in range(6)]
        for row in in_rows(rom.u8(0xC0067D, 16), 4)])
    pack.records('map_screens', '5B', [(math & 0x3F, math >> 7, math >> 6 & 1, main, sub)
                                       for math, main, sub in in_rows(rom.u8(0xC0FE00, 21 * 3), 3)])

    pack.numbers('mosaic_flash', 'u8', [(value >> 4) + 1 for value in rom.u8(0xC00E82, 30)])
    pack.numbers('shake_masks', 'u8', rom.u8(0xC00F45, 4))
    speeds = rom.u8(0xC01143, 4)
    if not all(value & 0x80 for value in speeds):
        raise ValueError('a tint that does not grow')
    pack.numbers('tint_speeds', 'u8', [value & 0x7F for value in speeds])
    pack.numbers('wave_sway', 's16', rom.s16(0xC04567, 32))
    pack.numbers('layer3_wave_sway', 's16', rom.s16(0xC045E7, 16))
    pack.numbers('sine_table', 's8', rom.s8(0xC2FE6D, 256))


def window(rom, pack):
    # 28 tiles of 32 bytes for each of the eight designs, one after the other
    pack.raw('window_graphics', tiles(rom.bytes(0xED0000, 8 * 28 * 32), 4), 28 * 64)
    # every cell of the frame has palette 7 and priority, and its tile counts from 512 on
    pack.raw('window_frame_cells', cells([tile | 0x3E00 for tile in rom.u8(0xC03701, 9 * 32)]), 32 * 6)
    pack.numbers('dialog_line_cells', 'u8', rom.u8(0xC036C1, 64))

    shades = [value & STRENGTH for value in rom.u8(0xC03CD7, 200)]
    pack.records('window_shades', '72B', by_step(shades, (4, 3, 2, 1, 0)))
    pack.records('window_squeeze', '72b', by_step(rom.s8(0xC04236, 128), (3, 2, 1, 0)))     # the full window has none
    pack.numbers('window_text_scroll', 's8', [signed(word & 0xFF) for word in rom.u16(0xC04116, 72)])
    pack.numbers('title_text_scroll', 's8', [signed(word & 0xFF) for word in rom.u16(0xC041F2, 32)])
    pack.numbers('soft_edge_shades', 'u8', [value & STRENGTH for value in rom.u8(0xC03CC7, 16)])


def timer(rom, pack):
    font = tiles(rom.bytes(rom.ver(0xC48B00, 0xC484F0), 10 * 16) + rom.bytes(rom.ver(0xC48BD0, 0xC48CB0), 16), 2)
    # the timer has the letters' colours 2 and 3 the other way round
    pack.raw('timer_digits', bytes((0, 1, 3, 2)[dot] for dot in font), 64)


def build(rom, pack):
    encounters(rom, pack)
    new_game(rom, pack)
    effects(rom, pack)
    window(rom, pack)
    timer(rom, pack)
