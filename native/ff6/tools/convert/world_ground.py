"""world_ground.py: the tables of the world map's ground (src/data/world_ground_tables.h)."""
import struct

from convert.pictures import cells, tiles

TRIGGER_MAPS = 416
TRIGGER = 'IBB2x'               # a trigger's form
WORLDS = 2
TILE, CELL = 64, 6              # bytes of a tile, a byte a dot, and of a map cell
SKY_CELLS = 2 * 32 * 32


def ground_set(data):
    """The ground as WorldGroundSet: the four tiles of each kind of square, then the tiles, of 256 colours. They are
    kept as 16 colours, two dots a byte with the left one low, and half a byte names the sixteen a tile uses."""
    squares, dots, groups = data[:0x400], data[0x400:0x2400], data[0x2400:0x2480]
    if len(groups) != 0x80:
        raise ValueError('a set of ground tiles is %d bytes long' % len(data))
    out = bytearray(squares)
    for tile in range(256):
        group = (groups[tile >> 1] >> (tile & 1) * 4 & 15) << 4
        for pair in dots[tile * 32:tile * 32 + 32]:
            out.append(group | pair & 15)
            out.append(group | pair >> 4)
    return bytes(out)


def art(rom, pointer):
    """The packed tiles that the pointer at a place leads to, decoded. A last tile cut short is filled up."""
    data = rom.unpack(rom.u24(pointer)[0])
    return tiles(data + bytes(-len(data) % 32), 4)


def world_map(rom, pointer):
    data = rom.unpack(rom.u24(pointer)[0])
    if len(data) != 256 * 256:
        raise ValueError('a world map is %d bytes long' % len(data))
    return data


def sky(rom, pack):
    """The sky above the horizon: its tiles, and its map of two halves of 32 by 32 cells."""
    words = rom.unpack(rom.u24(0xEEB209)[0])[:SKY_CELLS * 2]
    if len(words) != SKY_CELLS * 2:
        raise ValueError('the map of the sky is %d bytes long' % len(words))
    pack.raw('world_sky_art', art(rom, 0xEEB206), TILE)
    pack.raw('world_sky_cells', cells(struct.unpack('<%dH' % SKY_CELLS, words)), CELL)


def trigger_rows(rom, table, maps):
    """The lists of tiles that start scripts: a word for each map, then five bytes an entry."""
    entry = 5
    offsets = rom.u16(table, maps + 1)
    first = 2 * (maps + 1)
    if any((offset - first) % entry for offset in offsets):
        raise ValueError('a list of triggers does not start at an entry')
    rows = []
    for at in range(table + first, table + offsets[-1], entry):
        x, y = rom.u8(at, 2)
        rows.append((rom.u24(at + 2)[0], x, y))
    return [(offset - first) // entry for offset in offsets], rows


def triggers(rom, pack):
    starts, rows = trigger_rows(rom, 0xC40000, TRIGGER_MAPS)
    pack.numbers('map_trigger_starts', 'u16', starts)
    pack.records('map_triggers', TRIGGER, rows)


def map_changes(rom, pack):
    """For each world pairs of an event flag and a piece of map: its corner, its size in one byte, its squares. The
    pieces of both worlds are counted from the first world's list."""
    lists = rom.u24(0xEEB260, WORLDS + 1)
    starts, rows, pieces = [0], [], bytearray()
    for world in range(WORLDS):
        for at in range(lists[world], lists[world + 1], 4):
            flag, offset = rom.u16(at, 2)
            piece = lists[0] + offset
            x, y, size = rom.u8(piece, 3)
            width, height = size >> 4, size & 15
            if width == 0 or height == 0 or x + width > 256 or y + height > 256:
                raise ValueError('a piece of map does not lie on the map: %06X' % piece)
            rows.append((len(pieces), flag & 0x7FFF, x, y, width, height))
            pieces += rom.bytes(piece + 3, width * height)
        starts.append(len(rows))
    pack.numbers('world_map_change_starts', 'u16', starts)
    pack.records('world_map_changes', 'IHBBBB2x', rows)
    pack.raw('world_map_change_squares', pieces)


def build(rom, pack):
    triggers(rom, pack)
    pack.raw('object_colour_sets', rom.bytes(0xE68000, 32 * 32), 32)

    sets = [ground_set(rom.unpack(rom.u24(pointer)[0])) for pointer in (0xEEB212, 0xEEB21E)]
    pack.raw('world_ground_sets', b''.join(sets), len(sets[0]))
    pack.raw('world_maps', world_map(rom, 0xEEB20F) + world_map(rom, 0xEEB224), 256 * 256)
    map_changes(rom, pack)
    pack.raw('world_common_sprites', art(rom, 0xEEB242), TILE)
    pack.raw('world_chocobo_sprites', art(rom, 0xEEB230), TILE)
    pack.raw('world_more_chocobo_sprites', art(rom, 0xEEB248), TILE)
    pack.raw('world_sprites_1', art(rom, 0xEEB24B), TILE)
    pack.raw('world_sprites_2', art(rom, 0xEEB24E), TILE)
    sky(rom, pack)

    airship = rom.bytes(rom.ver(0xEE8389, 0xEE8383), 4)
    chocobo = rom.bytes(rom.ver(0xEE838D, 0xEE8387), 4)
    walking = rom.bytes(rom.ver(0xEE8391, 0xEE838B), 4)
    pack.raw('world_songs', walking + airship + chocobo, 4)
    pack.records('world_ground_scripts', '3I', [tuple(rom.u24(0xEEB26F, 3))])

    first = rom.u8(rom.ver(0xEE4852, 0xEE484C), 128)
    second = rom.u8(rom.ver(0xEE48D2, 0xEE48CC), 128)
    pack.records('world_pose_halves', '2B', [(int(a != 0), int(b != 0)) for a, b in zip(first, second)])
    pack.raw('world_walk_poses', rom.bytes(rom.ver(0xEE4842, 0xEE483C), 16), 4)
    pack.numbers('world_line_of_distance', 'u8', rom.u8(rom.ver(0xEE4952, 0xEE494C), 178))
    pack.numbers('world_leap_airship_pictures', 'u8', rom.u8(rom.ver(0xEE4DE3, 0xEE4DDD), 5))

    # the size of the coarse pixels less one is in the upper half of the byte
    pack.numbers('trench_battle_mosaic', 'u8', [(size >> 4) + 1 for size in rom.u8(0xEE1907, 41)])
    zoom = rom.u8(rom.ver(0xEE224E, 0xEE2248), 68)
    pack.records('walk_battle_zoom', 'HBx', [(zoom[i] << 8, zoom[i + 1]) for i in range(0, 68, 2)])
