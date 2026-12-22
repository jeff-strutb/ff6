"""world_rides.py: tables of the world map's scripts, scenes and underwater rides (src/data/world_rides_tables.h)."""
import struct

from convert.pictures import cells, tiles

TILE = 64           # bytes of a struct Tile
CELL = 6            # bytes of a Cell
HALF = 32           # rows in a line of the trench's tables

PICTURES = 29       # of the tunnel ride
SIZES = (16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3)
MIRRORED = 12       # the first ones, whose mirror images take the place of the last ones


def words(data):
    return list(struct.unpack('<%dH' % (len(data) // 2), data))


def unpack_at(rom, pointer):
    """What the pointer at a place leads to, unpacked."""
    return rom.unpack(rom.u24(pointer)[0])


def ground(data):
    """A world's ground: the four tiles of each of 256 squares, then 256 tiles of two dots a byte, the lower half first,
    then the tiles' groups of sixteen colours, two tiles a byte. Gives the squares, and the tiles with whole colours."""
    squares, dots, groups = data[:0x400], data[0x400:0x2400], data[0x2400:0x2480]
    out = bytearray()
    for tile in range(256):
        group = (groups[tile // 2] >> (4 if tile & 1 else 0) & 15) << 4
        for pair in dots[tile * 32:tile * 32 + 32]:
            out += bytes((group | pair & 15, group | pair >> 4))
    return squares, bytes(out)


def tunnel_pictures(data):
    """Every picture in its twelve sizes. Each is a byte with its palette and then two dots a byte, the upper half
    first; an odd last dot has a byte of its own."""
    pictures, at = [], 0
    for _ in range(PICTURES):
        sizes = []
        for size in SIZES:
            palette, count = data[at], size * size
            packed = data[at + 1:at + 1 + (count + 1) // 2]
            at += 1 + len(packed)
            dots = [dot for pair in packed for dot in (pair >> 4, pair & 15)][:count]
            sizes.append(bytes(dot | palette if dot else 0 for dot in dots))
        pictures.append(sizes)
    for n in range(MIRRORED):
        pictures[PICTURES - MIRRORED + n] = [
            b''.join(dots[row:row + size][::-1] for row in range(0, size * size, size))
            for size, dots in zip(SIZES, pictures[n])]
    return [dots for sizes in pictures for dots in sizes]


def shapes(data):
    """Dots of the tunnel's rows: across, down, and the picture, which the cartridge has as a place in a table of 24
    bytes each."""
    return b''.join(bytes((x, y, picture // 24)) for x, y, picture in struct.iter_unpack('<BBH', data))


def build(rom, pack):
    pack.numbers('random_table', 'u8', rom.u8(0xC0FD00, 256))
    pack.raw('event_battle_groups', rom.bytes(0xCF5000, 1024), 4)
    pack.raw('world_color_sets', rom.bytes(0xD2EC00, 1024), 256)
    pack.raw('world_party_sprites_1', tiles(unpack_at(rom, 0xEEB20C), 4), TILE)
    pack.raw('world_party_sprites_2', tiles(unpack_at(rom, 0xEEB251), 4), TILE)
    pack.raw('world_more_sprites', tiles(unpack_at(rom, 0xEEB245), 4), TILE)

    squares, dots = ground(unpack_at(rom, 0xEEB22A))
    pack.raw('sea_floor_map', unpack_at(rom, 0xEEB227), 128)
    pack.raw('sea_floor_squares', squares, 4)
    pack.raw('sea_floor_tiles', dots, TILE)
    pack.numbers('sea_floor_colours', 'u16', words(rom.unpack(0xD8E6BA)))
    pack.numbers('sea_floor_songs', 'u8', rom.u8(rom.ver(0xEE8397, 0xEE8391), 2))

    pack.raw('blast_records', rom.bytes(0xEE100E, 9 * 12), 12)
    pack.raw('beam_scene_tiles', tiles(rom.unpack(0xD8DFB8), 4), TILE)
    pack.raw('beam_scene_map', cells(words(rom.unpack(0xD8E5BF))), 32 * CELL)
    pack.numbers('beam_scene_colours', 'u16', rom.u16(rom.u24(0xEEB236)[0], 16))
    pack.numbers('far_flight_colours', 'u16', rom.u16(rom.u24(0xEEB254)[0], 128))

    pack.raw('trench_course', rom.bytes(rom.ver(0xEE2EF2, 0xEE2EEC), 52 * 5), 5)
    bends = rom.bytes(rom.ver(0xEE2692, 0xEE268C), 13 * HALF)
    depths = rom.bytes(rom.ver(0xEE2832, 0xEE282C), 13 * HALF)
    pack.raw('trench_bends_down', b''.join(bends[at:at + HALF] + depths[at:at + HALF]
                                           for at in range(0, 13 * HALF, HALF)), 2 * HALF)
    pack.raw('trench_bend_parts', rom.bytes(rom.ver(0xEE2A12, 0xEE2A0C), HALF), HALF)
    pack.raw('trench_bends_across', rom.bytes(rom.ver(0xEE2A32, 0xEE2A2C), 3 * HALF), HALF)
    pack.raw('trench_shape_lines', rom.bytes(rom.ver(0xEE2A92, 0xEE2A8C), 5 * HALF), HALF)
    pack.raw('trench_shapes', shapes(rom.bytes(rom.ver(0xEE2B32, 0xEE2B2C), 20 * 12 * 4)), 12 * 3)
    pack.numbers('trench_row_scales', 'u8', rom.u8(rom.ver(0xEE29D1, 0xEE29CB), 40))
    pack.numbers('trench_bend_scales', 'u8', rom.u8(rom.ver(0xEE29F9, 0xEE29F3), 25))

    pack.blocks('tunnel_pictures', tunnel_pictures(unpack_at(rom, 0xEEB215)))
    pack.numbers('tunnel_colours', 'u16', rom.u16(rom.u24(0xEEB21B)[0], 256))
    pack.numbers('tunnel_song', 'u8', rom.u8(rom.ver(0xEE8395, 0xEE838F)))
