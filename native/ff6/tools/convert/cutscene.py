"""cutscene.py: the cutscenes' art, colours, sprite pictures, lists and credits (src/data/cutscene_tables.h).

The cutscene program lies packed in the cartridge. Its own tables are found in it unpacked, by the places they have
where it runs, from PROGRAM on.
"""
import struct

from convert.pictures import cells, tiles

PROGRAM = 0x5000
TILE, CELL = 64, 6              # bytes of a struct Tile and of a Cell
SCREEN = 32 * 32                # cells
LINES = 224

# (US, Japanese) places in the program, in the order of enum CutscenePalette
PALETTES = (
    (0x7465, 0x73F1), (0x7445, 0x73D1),                                     # black, white
    (0x7B43, 0x7B05), (0x7B63, 0x7B25), (0x7B83, 0x7B45), (0x7BA3, 0x7B65), (0x7BC3, 0x7B85),       # the title
    (0x7C23, 0x7BE5), (0x7BE3, 0x7BA5), (0x7C03, 0x7BC5),                   # clouds
    (0x5659, 0x560D), (0x5679, 0x562D), (0x5699, 0x564D), (0x56B9, 0x566D), (0x56D9, 0x568D),       # lightning
    (0x7C43, 0x7C05), (0x6498, 0x6443),                                     # flicker
    (0x6470, 0x641B), (0x6490, 0x643B), (0x6410, 0x63BB), (0x6430, 0x63DB), (0x6450, 0x63FB), (0x6400, 0x63AB),
    (0x6CD2, 0x6C5E),                                                       # the shrinking picture
    (0x717D, 0x7109), (0x71BD, 0x7149), (0x71DD, 0x7169), (0x719D, 0x7129),                         # the split
    (0x5135, 0x7AE5),                                                       # one for each version
)

HOLD, AGAIN = 0xFE, 0xFF        # frames of a list's last entry


class Program:
    """The unpacked program, read by the places it runs at."""

    def __init__(self, rom):
        self.data = rom.unpack(0xC2686C)
        self.ver = rom.ver

    def bytes(self, us, jp, size):
        at = self.ver(us, jp) - PROGRAM
        return self.data[at:at + size]

    def u8(self, place):
        return self.data[place - PROGRAM]

    def u16(self, place):
        return self.u8(place) | self.u8(place + 1) << 8

    def u16s(self, us, jp, count):
        return list(struct.unpack('<%dH' % count, self.bytes(us, jp, count * 2)))

    def entries(self, place, size=3):
        """A list that is played: a value of size - 1 bytes and its frames, up to the entry that ends it."""
        out = []
        while True:
            value = self.u16(place) if size == 3 else self.u8(place)
            frames = self.u8(place + size - 1)
            out.append((value, frames))
            place += size
            if frames >= HOLD:
                return out


def words(data, add=0):
    return [word + add & 0xFFFF for word in struct.unpack('<%dH' % (len(data) // 2), data)]


def padded(data, size):
    return data + bytes(-len(data) % size)


def title(rom, pack, shared):
    ver = rom.ver
    fill = [ver(0x0777, 0x0787)]            # one dark tile
    logo = words(shared[ver(0x8BE0, 0x8B60):][:ver(0x200, 0x140)], ver(0x0777, 0x0780))
    beside = fill * (8 * 32) + logo
    beside += fill * (SCREEN - len(beside))
    screens = [words(shared[0x1BC0:0x23C0]), beside, words(shared[0x2BC0:0x33C0]), fill * SCREEN]
    rows = []
    for left, right in (screens[0:2], screens[2:4]):
        for row in range(0, SCREEN, 32):
            rows += left[row:row + 32] + right[row:row + 32]
    pack.raw('title_picture_map', cells(rows), 64 * CELL)
    pack.raw('title_next_rows', cells(words(shared[0x23C0:0x23C0 + 31 * 64])), 32 * CELL)

    art = bytearray(1024 * 32)
    art[:0x2000] = rom.bytes(0xDFDB00 + rom.u24(0xDFDA00 + 75 * 3)[0], 0x2000)
    art[0x2000:0x6200] = shared[0x33C0:0x75C0]
    at, size = ver(0x377, 0x380) * 32, ver(0x1110, 0x0C00)
    art[at:at + size] = shared[ver(0x8DE0, 0x8CE0):][:size]
    pack.raw('title_picture_tiles', tiles(bytes(art), 4), TILE)

    size = ver(0x200, 0x1C0)
    pack.raw('title_near_cells', cells(words(shared[0x7930:][:size], 0x1400)), 32 * CELL)
    pack.raw('title_near_art', tiles(shared[ver(0x7B30, 0x7AF0):][:0x6B0], 2), TILE)
    pack.raw('title_far_cells', cells(words(shared[ver(0x81E0, 0x81A0):][:size])), 32 * CELL)
    pack.raw('title_far_art', tiles(shared[ver(0x83E0, 0x8360):][:0x800], 4), TILE)
    art = shared[ver(0x9EF0, 0x98E0):][:ver(0x0FB8, 0x1160)]
    pack.raw('title_sprite_art', tiles(padded(art, 32), 4), TILE)
    if rom.jp:
        pack.raw('title_revealed_cells', cells(words(shared[0x8CA0:0x8CE0], 0x0780)), CELL)


def march(rom, pack, program, shared):
    def map_tiles(number, skipped):
        return rom.bytes(0xDFDB00 + rom.u24(0xDFDA00 + number * 3)[0] + skipped, 0x800)

    # the ground: every tile has a group of 16 colours, and a dot of colour 0 stays see-through
    art = map_tiles(34, 0) + map_tiles(31, 0x800) + map_tiles(32, 0) + shared[0x0940:0x0D40]
    dots = bytearray(tiles(art + bytes(256 * 32 - len(art)), 4))
    groups = program.bytes(0x64B8, 0x6463, 256)
    for i, dot in enumerate(dots):
        if dot:
            dots[i] = dot | (groups[i // TILE] & 3) << 4
    pack.raw('march_ground_art', dots, TILE)

    # its map: eight pieces of 32 by 32, four across and two down, and all of that twice, one above the other
    pieces = program.u16s(0x62FB, 0x62A6, 16)
    half = [0] * (128 * 64)
    for source, target in zip(pieces[0::2], pieces[1::2]):
        for row in range(32):
            at = target // 2 + row * 128
            half[at:at + 32] = shared[0x0BC0 + source + row * 32:][:32]
    pack.raw('march_ground_cells', b''.join(struct.pack('<H4x', tile) for tile in half + half), 128 * CELL)

    # the sky: its first 17 rows are one tile, and no row past the 27th comes into view. Its tiles start at 0x200
    sky = [0x3E87] * (17 * 32) + words(shared[0x23C0 + 17 * 64:0x23C0 + 27 * 64], 0x2000)
    pack.raw('march_sky_cells', cells(word - 0x200 for word in sky), 32 * CELL)
    pack.raw('march_sky_art', tiles(shared[0x53C0:0x75C0], 4), TILE)
    pack.raw('march_sprite_art', tiles(shared[0x0000:0x0940], 4), TILE)
    pack.raw('credits_art', tiles(shared[0x75C0:0x7930], 2), TILE)

    # what is taken away from each line: runs of lines with a shade, the same for red, green and blue
    runs, shades, at = program.bytes(0x5C23, 0x5BD7, 64), [], 0
    while runs[at]:
        value = runs[at + 1]
        level = value & 31
        shades += [(level if value & 0x20 else 0) | (level if value & 0x40 else 0) << 5
                   | (level if value & 0x80 else 0) << 10] * runs[at]
        at += 2
    shades += shades[-1:] * (LINES - len(shades))
    pack.numbers('march_shades', 'u16', shades[:LINES])

    places = program.bytes(0x5B45, 0x5AF9, 24)
    pack.raw('walker_pieces', b''.join(places[n * 4 + 2:n * 4 + 4] for n in range(6)), 2)


def credits(rom, pack, program):
    """The pages: letters with their column and row. Gives the number of each page by its place."""
    shifts = program.bytes(0x5F07, 0x5EB2, 32)
    pages, letters, numbers = [], [], {}
    for place, _ in program.entries(rom.ver(0x5D47, 0x5CFB)):
        if place in numbers:
            continue
        numbers[place] = len(pages)
        row = (program.u16(place) - 0x4400) // 2
        attributes, shift = program.u8(place + 2), program.u8(place + 3)
        first, cell, at = len(letters), row, place + 4
        while program.u8(at):
            tile = program.u8(at)
            if tile >= HOLD:
                row += 64 if tile == HOLD else 32
                cell = row
            else:
                tile |= (attributes & 3) << 8
                letters.append((cell % 32, cell // 32 + 2, tile if tile < 55 else 0,        # past the letters: empty
                                attributes >> 2 & 7, attributes >> 5 & 1, attributes >> 6 & 1, attributes >> 7))
                cell += 1
            at += 1
        pages.append((first, len(letters) - first) + tuple(shifts[shift * 4:shift * 4 + 4]))
    pack.records('credits_pages', 'HH4B', pages)
    pack.records('credits_letters_placed', 'BBH4B', letters)
    return numbers


def lists(rom, pack, program, pages):
    ver = rom.ver
    palettes = {ver(*places): n for n, places in enumerate(PALETTES)}
    pictures, pieces, numbers = [], [], {}
    starts, out = [], []

    def picture(place, first_tile):
        """The number of the picture made of sprites at a place."""
        if place not in numbers:
            numbers[place] = len(pictures)
            count = program.u8(place)
            pictures.append((len(pieces), count))
            for n in range(count):
                x, y, tile, look = (program.u8(place + 1 + n * 4 + i) for i in range(4))
                pieces.append(((tile | (look & 1) << 8) - first_tile, x & 0x7F, y, look >> 1 & 7, look >> 4 & 3,
                               x >> 7, look >> 6 & 1, look >> 7))
        return numbers[place]

    def add(entries, number):
        starts.append(len(out))
        for value, frames in entries:
            # the entry that sends a list back to its start shows nothing
            out.append((0 if frames == AGAIN else number(value), frames))

    def add_pictures(place, first_tile):
        add(program.entries(place), lambda value: picture(value, first_tile))

    # the order of enum CutsceneList
    add(program.entries(ver(0x563E, 0x55F2)), palettes.__getitem__)
    for place in program.u16s(0x5746, 0x56FA, 4)[1:]:
        add_pictures(place, 0x100)
    add_pictures(ver(0x7A5C, 0x79F6), 0x100)
    add_pictures(ver(0x7A5F, 0x79F9), 0x100)
    for place in program.u16s(0x5B45, 0x5AF9, 12)[0::2]:
        add_pictures(place, 0x40)
    for place in program.u16s(0x5F6E, 0x5F19, 8):
        add_pictures(place, 0x40)
    add(program.entries(ver(0x6027, 0x5FD2), 2), int)
    add(program.entries(ver(0x5D47, 0x5CFB)), pages.__getitem__)
    for places in ((0x707A, 0x7006), (0x70A6, 0x7032), (0x70DA, 0x7066), (0x70F6, 0x7082), (0x7119, 0x70A5)):
        add_pictures(ver(*places), 0)

    pack.numbers('cutscene_list_starts', 'u16', starts)
    pack.records('cutscene_list_entries', 'HBx', out)
    pack.records('scene_pictures', 'HH', pictures)
    pack.records('scene_picture_pieces', 'HBBBB3Bx', pieces)


def build(rom, pack):
    program = Program(rom)
    shared = rom.unpack(0xD8F000)

    title(rom, pack, shared)
    march(rom, pack, program, shared)

    data = rom.unpack(0xD94E96)
    pack.raw('shrink_art', tiles(data[:0x7C0], 4), TILE)
    pack.raw('shrink_cells', b''.join(struct.pack('<H4x', tile) for tile in data[0x7C0:0x7C0 + 320]), 32 * CELL)

    data = rom.unpack(0xECE900)
    pack.raw('split_art', tiles(data[:0x0FE0], 4), TILE)
    pack.raw('split_cells', cells(words(data[0x0FE0:0x16E0])), 32 * CELL)
    pack.raw('split_sprite_art', tiles(data[0x16E0:0x24C0], 4), TILE)

    pack.raw('cutscene_palettes', b''.join(program.bytes(us, jp, 32) for us, jp in PALETTES), 32)
    lists(rom, pack, program, credits(rom, pack, program))
    pack.raw('crack_places', program.bytes(0x6EE9, 0x6E75, 20), 2)
    pack.raw('burst_places', program.bytes(0x6F7B, 0x6F07, 8), 2)
