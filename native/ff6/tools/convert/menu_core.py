"""menu_core.py: what all menus use, and how the menus' pictures, texts and tables for the hand are taken from the cartridge.

For the other parts of the menu and the ending (from convert.menu_core import ...):

    sprite_lists(rom, pack, 'menu_gear_pictures', [place, ...])     a MenuPictures: lists of frames by number
    texts(rom, pack, 'menu_gear_texts', [place, ...])               a MenuTexts; a list item may be text(place, ...)
    pointers(rom, place, count)                                     the places a table of 16-bit pointers names
    pack.records('x_boxes', BOX, boxes(rom, [place, ...]))          MenuBox
    pack.records('x_hand_layouts', HAND_LAYOUT, hand_layouts(rom, [place, ...]))    HandLayout
    pack.raw('x_hand_places', rom.bytes(place, 2 * count), 2)       HandPlace
    pack.records('x_places', MAP_PLACE, map_places(rom.u16(place, count)))          MenuPlace
    pack.records('x_lines', LINE_RUN, line_runs(rom, place))        LineRun, with the 0 at its end

The first two make several sections that begin with the name, and are bound by menu_pictures_bind and menu_texts_bind (menu.h).
All places are 0xBBAAAA. `stacked`: the screen has the layer's map 32 wide and 64 high (menu.h, "what is in the picture").
"""
from collections import namedtuple

from convert.pictures import tiles

LAYER_1, LAYER_2, LAYER_3 = range(3)

# ---- places in the layers' maps ----

MAPS_START, LAYER_BYTES, SCREEN_BYTES, ROW_BYTES = 0x3849, 0x2000, 0x800, 0x40
MAP_PLACE = '3B'                # MenuPlace


def map_place(address, stacked=False):
    """Layer, column and row of a cell, from its place in the original's work RAM."""
    offset = address - MAPS_START
    if not 0 <= offset < 3 * LAYER_BYTES or offset & 1:
        raise ValueError('not a cell of a map: %04X' % address)
    layer, offset = divmod(offset, LAYER_BYTES)
    screen, offset = divmod(offset, SCREEN_BYTES)
    row, column = divmod(offset, ROW_BYTES)
    if stacked:
        if screen > 1:
            raise ValueError('not in the two screens of the map: %04X' % address)
        screen *= 2             # the second lies below the first
    return layer, column // 2 + (screen & 1) * 32, row + (screen >> 1) * 32


def map_places(words, stacked=False):
    return [map_place(word, stacked) for word in words]


def pointers(rom, place, count):
    """A table of 16-bit pointers into the bank it lies in."""
    return [place & 0xFF0000 | word for word in rom.u16(place, count)]


# ---- texts ----

Text = namedtuple('Text', 'place tall stacked at size')


def text(place, tall=False, stacked=False, at=None, size=None):
    """A text for texts(). tall: two tiles a letter in the Japanese version. at: its cell's address, when the cartridge does not
    have it in front of the letters. size: so many letters, when no 0 ends them."""
    return Text(place, tall, stacked, at, size)


def texts(rom, pack, name, items, tall=False, stacked=False):
    """Texts with their places: PlacedText and the letters, each text ended by a 0. An item is a place, and then tall and stacked
    are the ones given here, or what text() gives."""
    rows, letters = [], bytearray()
    for item in items:
        if not isinstance(item, Text):
            item = text(item, tall, stacked)
        place, at = item.place, item.at
        if at is None:
            at = rom.u16(place)[0]
            place += 2
        rows.append((len(letters), *map_place(at, item.stacked), int(item.tall and rom.jp)))
        size = item.size
        if size is None:
            size = 0
            while rom.u8(place + size)[0]:
                size += 1
        letters += rom.bytes(place, size) + b'\0'
    pack.records(name, 'I4B', rows)
    pack.raw(name + '_letters', letters)


# ---- windows, the hand, lines ----

BOX = '4B'                      # MenuBox
HAND_LAYOUT = '6B'              # HandLayout
LINE_RUN = 'Bxh'                # LineRun


def boxes(rom, places):
    """Windows: a cell of layer 2, and the width and height inside the frame."""
    rows = []
    for place in places:
        layer, x, y = map_place(rom.u16(place)[0])
        if layer != LAYER_2:
            raise ValueError('a window that is not on layer 2: %06X' % place)
        rows.append((x, y, *rom.u8(place + 2, 2)))
    return rows


def hand_layouts(rom, places):
    rows = []
    for place in places:
        stops, column, row, columns, down = rom.u8(place, 5)
        rows.append((stops >> 7, stops & 1, column, row, columns, down))
    return rows


def line_runs(rom, place, size=2):
    """A table of line counts and values, `size` bytes each: a count with bit 7 has that many lines with values of their own."""
    rows = []
    while True:
        count = rom.u8(place)[0]
        place += 1
        if count == 0:
            return rows + [(0, 0)]
        for lines in [1] * (count & 0x7F) if count > 0x80 else [count]:
            rows.append((lines, (rom.s16(place) if size == 2 else rom.u8(place))[0]))
            place += size


# ---- sprites' pictures ----

HOLD, AGAIN = 0xFE, 0xFF        # in place of a frame's length: they end a list


def piece(across, down, tile, look):
    """MenuPiece from the cartridge's four bytes."""
    return (tile | (look & 1) << 8, across & 0x7F, down, look >> 1 & 7, look >> 4 & 3,
            across >> 7, look >> 6 & 1, look >> 7)


def sprite_lists(rom, pack, name, lists, frames=None):
    """MenuPictures: lists of frames, each a picture in the list's own bank and its length.

    An item is a list's place, or (picture, length) for a list of one frame whose picture is given as bytes in the cartridge's
    form: a count and four bytes a piece. frames: by a list's place, how many frames it has when neither mark ends it."""
    starts, list_rows, picture_rows, piece_rows, numbers = [], [], [], [], {}

    def add(raw):
        picture_rows.append((len(piece_rows), raw[0]))
        piece_rows.extend(piece(*raw[at:at + 4]) for at in range(1, raw[0] * 4 + 1, 4))
        return len(picture_rows) - 1

    def picture(place):
        if place not in numbers:
            numbers[place] = add(rom.bytes(place, 1 + 4 * rom.u8(place)[0]))
        return numbers[place]

    for item in lists:
        starts.append(len(list_rows))
        if isinstance(item, tuple):
            list_rows.append((add(item[0]), item[1]))
            continue
        place, most = item, (frames or {}).get(item)
        while True:
            low, high, length = rom.u8(place, 3)
            # Where a list begins anew nothing is drawn: the picture there is not looked at.
            shown = 0 if length == AGAIN else picture(place & 0xFF0000 | high << 8 | low)
            list_rows.append((shown, length))
            place += 3
            if most is not None:
                most -= 1
                if most == 0:
                    break
            elif length in (HOLD, AGAIN):
                break
    pack.numbers(name + '_lists', 'u16', starts)
    pack.records(name + '_frames', 'HBx', list_rows)
    pack.records(name + '_pictures', '2H', picture_rows)
    pack.records(name + '_pieces', 'H7Bx', piece_rows)


# ---- this part's own tables ----

TILE_BYTES = 32
PORTRAIT_ART, PORTRAIT_TILES, PORTRAIT_LOOKS = 19, 25, 27
OBJECT_TILES = 0xD50000         # field_objects' object_tiles
FIGURES, FIRST_FIGURE = 22, 0x2000      # and the sprites' tiles in video memory
FIGURE_SET_TILES = 0xB5         # from one character's pictures to the next
NO_TILE = 0xFFFF
SHADINGS = 3


def object_tile(place):
    tile, rest = divmod(place - OBJECT_TILES, TILE_BYTES)
    if rest:
        raise ValueError('not a tile of the people: %06X' % place)
    return tile


def build_portraits(rom, pack):
    art = rom.bytes(0xED1D00, PORTRAIT_ART * PORTRAIT_TILES * TILE_BYTES)
    pack.raw('portraits', tiles(art, 4), PORTRAIT_TILES * 64)
    pack.raw('portrait_palettes', rom.bytes(0xED5860, PORTRAIT_ART * 32), 32)
    numbers = rom.u8(rom.ver(0xC36F00, 0xC37694), PORTRAIT_LOOKS)
    offsets = rom.u16(rom.ver(0xC36F1B, 0xC376AF), PORTRAIT_LOOKS)
    if [number * PORTRAIT_TILES * TILE_BYTES for number in numbers] != offsets:
        raise ValueError("a portrait with another one's colours")
    pack.numbers('portrait_of_looks', 'u8', numbers)


def build_figures(rom, pack):
    """Where the pictures of the 22 standing figures and those of a shop come from, as tiles of object_tiles."""
    rows = rom.u16(rom.ver(0xCFF8DF, 0xCFF88F), 3)
    places = rom.u16(rom.ver(0xCFF8E5, 0xCFF895), FIGURES)
    sources = rom.u16(rom.ver(0xCFF911, 0xCFF8C1), FIGURES * 2)     # the bank first
    figures = []
    for n in range(FIGURES):
        source = (sources[2 * n] & 0xFF) << 16 | sources[2 * n + 1]
        figures.append([(places[n] - FIRST_FIGURE) // 16] + [object_tile(source + row) for row in rows])
    pack.records('menu_figures', '4H', figures)

    order = rom.u8(rom.ver(0xC36E07, 0xC3759B), 32)
    offsets = rom.u16(rom.ver(0xC36E27, 0xC375BB), max(order) + 1)
    pack.numbers('menu_shop_figures', 'u16',
                 [NO_TILE if offsets[place] == NO_TILE
                  else object_tile(OBJECT_TILES + offsets[place]) + figure * FIGURE_SET_TILES
                  for figure in range(0, 16, 2) for place in order])


def build_shading(rom, pack):
    """Lines and a value, by arrangement: whether layer 2 is taken from (else added to), and how much."""
    for name, table, value_of in (('menu_shading_sums', 0xD4CA71, lambda value: value >> 7),
                                  ('menu_shading_greys', 0xD4CA7C, lambda value: value & 0x1F)):
        pack.blocks(name, [bytes(byte for lines, value in line_runs(rom, place, 1) for byte in (lines, value_of(value)))
                           for place in pointers(rom, table, SHADINGS)])


def haze(rom, place):
    """The ending's haze: lines, how thick, and whether these lines have the scene's own colour mathematics instead."""
    rows = []
    while rom.u8(place)[0]:
        lines, region, layers, colour = rom.u8(place, 4)
        rows.append((lines, colour & 0x1F, int(region & 2 != 0 and layers & 0x80 != 0)))
        place += 5
    return rows + [(0, 0, 0)]


def mask_lines(rom, place):
    rows = []
    while rom.u8(place)[0]:
        rows.append(rom.u8(place, 3))
        place += 3
    return rows + [(0, 0, 0)]


def build_hands(rom, pack):
    """By the HANDS_ numbers of data/menu_core_tables.h: a layout, and behind it its places."""
    hands = [(rom.ver(0xC3370E, 0xC337D6), 4), (rom.ver(0xC33867, 0xC33936), rom.ver(9, 10)),
             (rom.ver(0xC3388D, 0xC3395E), 6), (rom.ver(0xC345C5, 0xC346A6), 5),
             (rom.ver(0xC3464A, 0xC3472B), 16), (rom.ver(0xC348E6, 0xC34A1B), 4)]
    if rom.jp:
        hands.append((0xC34AE3, 7))
    pack.records('menu_core_hand_layouts', HAND_LAYOUT, hand_layouts(rom, [place for place, _ in hands]))
    pack.raw('menu_core_hand_places', b''.join(rom.bytes(place + 5, count * 2) for place, count in hands), 2)


def build(rom, pack):
    build_portraits(rom, pack)
    build_figures(rom, pack)
    build_shading(rom, pack)
    build_hands(rom, pack)

    pack.raw('menu_letter_tiles', tiles(rom.bytes(0xC47FC0, 4096), 2), 64)
    plain = rom.u16(rom.ver(0xC36B9C, 0xC37330), 16)
    pack.raw('menu_plain_tiles', tiles(b''.join(word.to_bytes(2, 'little') * 8 for word in plain), 4), 64)
    pack.raw('menu_sprite_tiles', tiles(rom.bytes(0xED5AC0, 5120), 4), 64)
    pack.numbers('menu_frame_tiles', 'u8', [tile - 0x180 for tile in rom.u16(rom.ver(0xC3044E, 0xC304D1), 28)])

    pack.numbers('menu_text_colours', 'u16', rom.u16(0xD8E800, 80))
    pack.numbers('menu_second_sprite_colours', 'u16', rom.u16(0xD8E8A0, 16))
    pack.numbers('menu_last_sprite_colours', 'u16', rom.u16(0xD8E8B8, 4))
    pack.numbers('menu_hand_colours', 'u16', rom.u16(0xD8E8C0, 4))
    pack.numbers('owned_word', 'u8', rom.u8(rom.ver(0xD8E90E, 0xD8E990), rom.ver(9, 17)))

    # hand, hand blinking, arrows, portraits, page mark: the order of PICTURES_ in menu/menu_core.h
    sprite_lists(rom, pack, 'menu_core_pictures',
                 [rom.ver(0xC3088D, 0xC30912), rom.ver(0xC30896, 0xC3091B)]
                 + pointers(rom, rom.ver(0xC309DB, 0xC30A46), 4)
                 + pointers(rom, rom.ver(0xC30AE9, 0xC30B54), 4)
                 + pointers(rom, rom.ver(0xD8EC6B, 0xD8ECF5), 2))

    pack.records('menu_status_lines', LINE_RUN, line_runs(rom, rom.ver(0xC3622A, 0xC36873)))
    pack.records('menu_mask_lines', '3B', mask_lines(rom, rom.ver(0xC369FB, 0xC3718F)))
    pack.records('ending_haze_lines', '3B', haze(rom, 0xD4CC98))

    if rom.jp:
        words = rom.u16(0xC3AE3A, 48)
        rows = []
        for end, begin, cell in zip(words[0::3], words[1::3], words[2::3]):
            _, x, y = map_place(0x8049 + begin)
            rows.append((cell & 0x3FF, x, y, (end - begin) // 2, cell >> 10 & 7))
        pack.records('small_technique_tile_rows', 'H4B', rows)
