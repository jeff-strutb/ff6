"""ending_scenes.py: the ending's scenes and THE END (src/data/ending_scenes_tables.h)."""
import struct

from convert.menu_core import sprite_lists
from convert.pictures import cells, tiles

TILE, CELL = 64, 6              # bytes of a tile, a byte a dot, and of a map cell
ROW = 32                        # cells of a row of a flat scene's map
GROUND_TILES = 256
BLOCK, HALF_WIDTH, HALF_HEIGHT = 32, 128, 64
HOLD, AGAIN = 0xFE, 0xFF        # in place of a frame's length: they end a list
PIECES, PIECE_WIDTH, PIECE_HEIGHT = 6, 14, 6


def art(data, first, size, count, planes=4):
    """`size` bytes of an unpacked block as `count` tiles, the last filled up with empty dots."""
    whole = count * planes * 8
    part = data[first:first + size]
    if len(part) > whole:
        raise ValueError('%d bytes are more than %d tiles' % (len(part), count))
    return tiles(part + bytes(whole - len(part)), planes)


# ---- the turned ground ----

def ground_art(data, first, count, palettes):
    """The ground's tiles with 256 colours: a dot that is not see-through gets its tile's sixteen."""
    out = bytearray(art(data, first, count * 32, GROUND_TILES))
    for tile in range(count):
        for dot in range(tile * TILE, (tile + 1) * TILE):
            if out[dot]:
                out[dot] |= palettes[tile] << 4
    return bytes(out)


def ground_map(data, first, layout):
    """Half a ground: eight blocks of 32 by 32 tiles, each taken from its place in the numbers and put at its place."""
    out = bytearray(HALF_WIDTH * HALF_HEIGHT)
    for source, place in zip(layout[0::2], layout[1::2]):
        at = place // 2         # the map's numbers were every other byte
        for row in range(BLOCK):
            begin = first + source + row * BLOCK
            line = data[begin:begin + BLOCK]
            if len(line) != BLOCK:
                raise ValueError('a block of the ground is cut short')
            out[at + row * HALF_WIDTH:at + row * HALF_WIDTH + BLOCK] = line
    if len(out) != HALF_WIDTH * HALF_HEIGHT:
        raise ValueError('a block lies outside of the ground')
    return bytes(out)


def ground(rom, pack, data):
    smaller, larger = 119, 199                                  # tiles
    pack.raw('ending_ground_art',
             ground_art(data, 0x2D3A, smaller, rom.u8(rom.ver(0xCFF969, 0xCFF919), smaller))
             + ground_art(data, 0x541A, larger, rom.u8(rom.ver(0xCFF9E1, 0xCFF991), larger)),
             GROUND_TILES * TILE)
    alike, one_other, four, two_rows = (rom.u16(place, 16) for place in rom.ver(
        (0xCFFAA9, 0xCFFAC9, 0xCFFAE9, 0xCFFB09), (0xCFFA59, 0xCFFA79, 0xCFFA99, 0xCFFAB9)))
    # by EndingGround
    maps = ((0x3C1A, two_rows), (0x3C1A, alike), (0x441A, four), (0x1D3A, four), (0x6CFA, one_other), (0x6CFA, alike))
    pack.raw('ending_ground_maps', b''.join(ground_map(data, first, layout) for first, layout in maps),
             HALF_WIDTH * HALF_HEIGHT)
    pack.numbers('ending_sines', 's16', rom.s16(0xC2FC6D, 256))


# ---- sprites ----

def letters(rom, pack):
    """The letters of the names and credits, of 4 colours. The last few of the 144 are not in the block: they are empty."""
    data = rom.unpack(rom.ver(0xC4BA00, 0xCEB500))
    pack.raw('ending_letter_art', art(data, 0, len(data), 144, 2), TILE)
    pack.raw('credit_spread_art', b''.join(art(data, number * 16, 16, 1, 2) + bytes(TILE)
                                           for number in rom.u8(rom.ver(0xC29854, 0xC2984C), 64)), TILE)
    small = bytearray(tiles(rom.bytes(rom.ver(0xC487C0, 0xC481C0), 32 * 16), 2))
    if not rom.jp:
        for number, place in ((26, 0xC48C10), (27, 0xC48FB0)):
            small[number * TILE:(number + 1) * TILE] = tiles(rom.bytes(place, 16), 2)
    pack.raw('ending_small_art', small, TILE)


def figures(rom, pack):
    """What is sent of each packed set; some end in the middle of a tile."""
    for name, place, size, count, planes in (
            ('ending_common_figures', rom.ver(0xC4F6FB, 0xCEF1FB), 0xDF0, 112, 4),
            ('ending_second_figures', 0xD99D4B, 0x800, 64, 4),
            ('ending_gau_figures', 0xD9A4E5, 0xC0, 12, 2),
            ('ending_shadow_figures', rom.ver(0xC4F477, 0xCEEF77), 0x380, 28, 4)):
        pack.raw(name, art(rom.unpack(place), 0, size, count, planes), TILE)


# ---- lists that are not of pictures ----

def frame_lists(rom, pack, name, lists, value_of):
    """MenuFrame lists: a word made into the frame's number by value_of, and how long it stays."""
    starts, rows = [], []
    for place in lists:
        starts.append(len(rows))
        while True:
            word, length = rom.u16(place)[0], rom.u8(place + 2)[0]
            rows.append((value_of(place & 0xFF0000 | word, word), length))
            place += 3
            if length in (HOLD, AGAIN):
                break
    pack.numbers(name + '_lists', 'u16', starts)
    pack.records(name + '_frames', 'HBx', rows)


def moves(rom, pack):
    """The camera's moves, in the order of MOVES_: the pad's word as it is, its numbers are the game's too."""
    frame_lists(rom, pack, 'ending_moves',
                rom.ver((0xC28A70, 0xC28AD9, 0xC28AFA, 0xC28B36, 0xC28B39, 0xC28B3C, 0xC28B42),
                        (0xC28A60, 0xC28AC9, 0xC28AEA, 0xC28B26, 0xC28B29, 0xC28B2C, 0xC28B32)),
                lambda place, word: word)


# ---- the flat scenes ----

def flat_scenes(rom, pack):
    data = rom.unpack(rom.ver(0xC4C008, 0xCEBB08))

    def cells_at(first, count):
        return cells(struct.unpack('<%dH' % count, data[first:first + 2 * count]))

    pack.raw('ending_flat_art', tiles(data[:453 * 32], 4), TILE)
    for name, first, rows in (('ending_flat_cells', 0x38A0, 30), ('ending_part_cells', 0x4020, 17),
                              ('ending_behind_cells', 0x4448, 30)):
        pack.raw(name, cells_at(first, rows * ROW), ROW * CELL)

    # The part that moves: three rows of two pieces, behind the maps.
    first, across, down = 0x4BC8, PIECE_WIDTH * 2, PIECE_HEIGHT * ROW * 2
    sources = [first + down * (n // 2) + across * (n % 2) for n in range(PIECES)]
    pack.raw('ending_pieces', b''.join(cells_at(source + row * ROW * 2, PIECE_WIDTH)
                                       for source in sources for row in range(PIECE_HEIGHT)),
             PIECE_WIDTH * PIECE_HEIGHT * CELL)

    def piece(place, word):
        """An entry names width and height, where the piece lies (from 0x4000 of the block on) and where it goes."""
        width, height, source, to = rom.u16(place, 4)
        if (width, height, to) != (PIECE_WIDTH * 2, PIECE_HEIGHT, 0x3AD9):
            raise ValueError('a piece of another size or place: %06X' % place)
        return sources.index(0x4000 + source)

    # by PIECES_
    frame_lists(rom, pack, 'ending_map_lists',
                rom.ver((0xC28B72, 0xC28B63, 0xC28B45, 0xC28B54), (0xC28B62, 0xC28B53, 0xC28B35, 0xC28B44)), piece)


def colours(rom, pack):
    """By ENDING_SET_. All but the last lie eight bytes further on in the American version."""
    places = [0xC2953C, 0xC2955C, 0xC2959C] + [0xC295BC + 32 * n for n in range(6)] + [
        0xC2967C, 0xC2969C, 0xC296DC, 0xC296FC, 0xC29754, 0xC2974C, 0xC29774]
    words = [word for place in places for word in rom.u16(rom.ver(place, place - 8), 16)]
    words += rom.u16(rom.ver(0xC310D4, 0xC3113F), 16)
    pack.raw('ending_colours', struct.pack('<%dH' % len(words), *words), 32)


def the_end(rom, pack):
    pack.raw('the_end_art', tiles(rom.bytes(0xE96300, 0xD00) + rom.bytes(0xC9FE00, 0x100), 4), TILE)
    pack.numbers('the_end_colours', 'u16', rom.u16(0xC9FF00, 128))


def build(rom, pack):
    data = rom.unpack(0xD9568F)         # sprites, ground tiles and ground maps, one behind the other
    ground(rom, pack, data)
    pack.raw('ending_sprite_art', art(data, 0, 0x17BA, 190), TILE)
    pack.raw('ending_extra_art', art(data, 0x17BA, 0x580, 44), TILE)
    letters(rom, pack)
    figures(rom, pack)
    # by SCENE_
    sprite_lists(rom, pack, 'ending_scene_pictures',
                 rom.ver((0xC28CDC, 0xC28CF0, 0xCFF809, 0xCFF7FD, 0xC28BB1, 0xC28BEC, 0xC28C25, 0xC28C60),
                         (0xC28CCC, 0xC28CE0, 0xCFF7B9, 0xCFF7AD, 0xC28BA1, 0xC28BDC, 0xC28C15, 0xC28C50)))
    moves(rom, pack)
    flat_scenes(rom, pack)
    colours(rom, pack)
    the_end(rom, pack)
