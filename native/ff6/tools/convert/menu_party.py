"""menu_party.py: the main menu, the settings, the parties and the last battle's order (src/data/menu_party_tables.h)."""
from convert.menu_core import (BOX, HAND_LAYOUT, LINE_RUN, boxes, hand_layouts, line_runs, map_places, mask_lines,
                               pointers, sprite_lists, text, texts)

BANK = 0xC30000


def main_texts(at):
    """In the order of PARTY_TEXT_ in data/menu_party_tables.h, as those of the functions below."""
    return (at(0x3723, 0x37EB, 3) + at(0x3817, 0x38D6, tall=True) + at(0x380B, 0x38CC)
            + at(0x3729, 0x37F1, 4) + at(0x3759, 0x3821, 2, tall=True) + at(0x37FD, 0x38BF, tall=True)
            + at(0x375D, 0x3825, 4, tall=True) + at(0x3765, 0x382D, 5, tall=True))


def settings_texts(at, jp):
    first = (at(0x49A1, 0x4E8F, tall=True) + at(0x4993, 0x4E81, 7, tall=True) + at(0x4903, 0x4DF5, 2)
             + at(0x4907, 0x4DF9, 2)
             + at(0x49F1, 0x4ECE, tall=True) + at(0x4918, 0x4E07)
             + at(0x496E, 0x4E5C) + at(0x497C, 0x4E6A)
             + at(0x49FA, 0x4ED6, tall=True) + at(0x492D, 0x4E1A)
             + at(0x4935, 0x4E22) + at(0x493A, 0x4E27)
             + at(0x4940, 0x4E2C) + at(0x4949, 0x4E33)
             + at(0x4A03, 0x4EDE, tall=True) + at(0x4950, 0x4E3A)
             + at(0x4959, 0x4E40) + at(0x4A0B, 0x4EE4, tall=True)
             + at(0x4A13, 0x4EED, tall=True) + at(0x4963, 0x4E56))
    second = (at(0x4A1C, 0x4EF4, 3, tall=True, stacked=True) + at(0x4A22, 0x4EFA, 3, stacked=True)
              + at(0x4A28, 0x4F00, 6, stacked=True)
              + at(0x4AA5, 0x4F7A, stacked=True) + at(0x4A93, 0x4F68, stacked=True)
              + at(0x4AC9, 0x4F9D, stacked=True) + at(0x419D, 0x427E, stacked=True)
              + at(0x4AB3, 0x4F88, stacked=True) + at(0x4ABA, 0x4F8F, tall=True, stacked=True))
    pads = at(0x4AFB, 0x4FBA)
    for us, japanese in zip(range(0x4B08, 0x4B50, 9), range(0x4FC9, 0x5021, 11)):
        pads += at(us, japanese)
    buttons = []
    if jp:
        buttons = (at(0, 0x4E48) + at(0, 0x4E4F) + at(0, 0x5021, 8, tall=True) + at(0, 0x5031, 7)
                   + at(0, 0x503F, 7 * 6, tall=True))
    return first + second + pads, buttons


def group_texts(at):
    return (at(0x7AAE, 0x823D, tall=True) + at(0x7A95, 0x8229, tall=True) + at(0x7AB7, 0x8244, tall=True)
            + at(0x7ACE, 0x8258, tall=True) + at(0x79C9, 0x815D, 3) + at(0x79DE, 0x8172) + at(0x79E2, 0x8176)
            + at(0xAC84, 0xB5F4, 3, tall=True))


def build_texts(rom, pack):
    def at(us, jp, count=None, **how):
        """One text, or the `count` texts of a table of pointers."""
        place = BANK | rom.ver(us, jp)
        return [text(one, **how) for one in ([place] if count is None else pointers(rom, place, count))]

    settings, buttons = settings_texts(at, rom.jp)
    texts(rom, pack, 'party_texts', main_texts(at) + settings + group_texts(at) + buttons)


def build_magic_orders(rom, pack):
    """The three kinds of magic: their names, and how each order has them, from the top."""
    letters = rom.ver(10, 4)
    names = rom.bytes(rom.ver(0xC34AD3, 0xC34FA7), 3 * letters)
    pack.raw('magic_kind_names', b''.join(names[n * letters:(n + 1) * letters] + b'\0' for n in range(3)), letters + 1)
    orders = rom.u8(rom.ver(0xC340D2, 0xC341B3), 24)
    pack.raw('config_magic_orders', bytes(orders[4 * n + line] // letters for n in range(6) for line in range(3)), 3)


def by_column(rom, place, columns):
    """Pairs of an old column and the new one, as the new ones by the old."""
    pairs = rom.u8(place, 2 * columns)
    new = dict(zip(pairs[0::2], pairs[1::2]))
    return [new[column] for column in range(columns)]


def places(rom, across, down, count):
    return list(zip(rom.u8(across, count), rom.u8(down, count)))


def build(rom, pack):
    build_texts(rom, pack)
    build_magic_orders(rom, pack)
    pack.numbers('config_bar_colours', 'u16', rom.u16(0xD8E880, 16))
    # the first colour of each design's palette of 16 is not used
    pack.records('window_first_colours', '7H', [rom.u16(0xED1C02 + 32 * design, 7) for design in range(8)])
    sprite_lists(rom, pack, 'party_pictures', pointers(rom, rom.ver(0xC339C7, 0xC33A9B), 2))

    # the order of PARTY_BOX_
    windows = [rom.ver(0xC331BB, 0xC33256) + 4 * n for n in range(7)]
    windows += [rom.ver(0xC339E2, 0xC33AB6) + 4 * n for n in range(2)] + [rom.ver(0xC348F3, 0xC34A28)]
    windows += [rom.ver(0xC37598, 0xC37D2C) + 4 * n for n in range(8)] + [rom.ver(0xC3AB49, 0xC3B4B9)]
    if rom.jp:
        windows += [0xC34A7C, 0xC34A80]
    pack.records('party_boxes', BOX, boxes(rom, windows))

    # the order of PARTY_HANDS_: a layout, and behind it its places
    hands = [(rom.ver(0xC374BE, 0xC37C52), 16), (rom.ver(0xC374E3, 0xC37C77), 4), (rom.ver(0xC374F0, 0xC37C84), 8),
             (rom.ver(0xC37505, 0xC37C99), 12), (rom.ver(0xC3AC63, 0xC3B5D3), 14)]
    pack.records('party_hand_layouts', HAND_LAYOUT, hand_layouts(rom, [place for place, _ in hands]))
    pack.raw('party_hand_places', b''.join(rom.bytes(place + 5, count * 2) for place, count in hands), 2)

    pack.records('main_menu_lines', LINE_RUN, line_runs(rom, rom.ver(0xC336C2, 0xC3378A)))
    pack.records('group_vitals_lines', LINE_RUN, line_runs(rom, rom.ver(0xC375E4, 0xC37D78)))
    pack.records('config_mask_lines', '3B', mask_lines(rom, rom.ver(0xC33A7A, 0xC33B4E)))
    pack.records('pads_mask_lines', '3B', mask_lines(rom, rom.ver(0xC348C7, 0xC349FC)))
    if rom.jp:
        pack.records('buttons_lines', LINE_RUN, line_runs(rom, 0xC34AA3))

    pack.numbers('group_columns_down', 'u8', by_column(rom, rom.ver(0xC37466, 0xC37BFA), 8))
    pack.numbers('group_columns_up', 'u8', by_column(rom, rom.ver(0xC37476, 0xC37C0A), 6))
    pack.records('group_pool_figures', '2B', places(rom, rom.ver(0xC376CA, 0xC37E5E), rom.ver(0xC376DA, 0xC37E6E), 16))
    pack.records('group_figures', '2B', places(rom, rom.ver(0xC378E3, 0xC38077), rom.ver(0xC378E7, 0xC3807B), 4))
    vitals = map_places(rom.u16(rom.ver(0xC379E6, 0xC3817A), 5))
    pack.records('group_vitals_places', '15B', [[number for place in vitals for number in place]])
