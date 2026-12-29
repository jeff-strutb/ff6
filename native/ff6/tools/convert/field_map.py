"""field_map.py: the maps: properties, ways out, chests, objects, and the art of their layers
(src/data/field_map_tables.h)."""
import struct

from .left_out import SHOES_MONEY, SPRINT_SHOES
from .pictures import cells, tiles

MAPS = 415
MAP_NUMBER = 0x1FF
LAYOUTS = 350

PROPERTIES = 0xED8F00
PROPERTY_BYTES = 33
TILE_EXITS = 0xDFBB00
LONG_EXITS = 0xEDF480
CHEST_STARTS = 0xED82F4
CHESTS = 0xED8634
OBJECTS = 0xC41A10
ENTRANCE_SCRIPTS = 0xD1FA00
EVENT_SCRIPTS = 0xCA0000
SCRIPT_END = 0xFE
SIZE_MASKS = 0xC0177A
FIRST_OBJECT_FLAG = 0x300

# Two mountain maps whose records give layer 2's sky 64 tiles a side. The picture has 32, as the other maps with it say,
# so its rows would be seen in the wrong places.
SKY_TOO_LARGE = 71, 108
SIDE_32 = 1                             # in a record: 16, 32, 64 or 128 tiles

LONG_EXIT, CHEST, OBJECT = 'BBBBH3Bx', 'BBHBB', 'IHBB19Bx'      # the records' forms


def field(data, first, width):
    """A number of so many bits in a run of bytes, lowest bit first."""
    return int.from_bytes(data, 'little') >> first & (1 << width) - 1


def properties(record, masks):
    graphics = [field(record[7:11], first, 7) for first in (0, 7, 14, 21)]
    layer3_graphics = field(record[7:12], 28, 6)        # goes on into the byte of the tile sets
    tile_sets = [field(record[11:13], first, 7) for first in (2, 9)]
    layouts = [field(record[13:17], first, 10) for first in (0, 10, 20)]

    # width and height of layers 1, 2 and 3, two bits each
    sizes = [(record[23] >> 6, record[23] >> 4 & 3), (record[23] >> 2 & 3, record[23] & 3),
             (record[24] >> 6, record[24] >> 4 & 3)]
    starts = [(0, 0), (record[18], record[19]), (record[20], record[21])]

    out = b''
    for layout, (width, height), start in zip(layouts, sizes, starts):
        out += struct.pack('<H4B', layout, masks[width], masks[height], *start)
    flags = record[1]
    out += bytes((
        record[30], record[31],
        record[0] & 0x7F, record[2] & 0x7F, flags & 3, record[6] & 3, record[4],
        *graphics, layer3_graphics, *tile_sets,
        record[17], record[22], record[25], record[26], record[27] & 0x1F, record[27] >> 5, record[28], record[32],
        record[27] != 0, record[5] >> 7, record[2] >> 7,
        flags >> 4 & 1, flags >> 3 & 1, flags >> 2 & 1, flags >> 5 & 1, flags >> 7))
    return out


def titles(rom):
    """Each map's name with the zero that ends it. In the Japanese version a code under 0x20 has a second byte."""
    out = []
    for offset in rom.u16(0xE68400, 73):
        place = rom.ver(0xCEF100, 0xE684C0) + offset
        text = bytearray()
        while True:
            code = rom.u8(place + len(text))[0]
            text.append(code)
            if code == 0:
                break
            if rom.jp and code < 0x20:
                text += rom.bytes(place + len(text), 1)
        out.append(bytes(text))
    return out


def entrance_scripts(rom):
    """Offsets in the event scripts; 0, where the script rests, for the maps whose script is only an end."""
    return [0 if rom.u8(EVENT_SCRIPTS + offset)[0] == SCRIPT_END else offset
            for offset in rom.u24(ENTRANCE_SCRIPTS, MAPS)]


def movements(rom):
    """Two layers' own speeds, signed and in sixteenths of a dot, then their shares."""
    out = b''
    for n in range(24):
        speeds = rom.s8(0xC0FE40 + n * 8, 4)
        shares = rom.u8(0xC0FE44 + n * 8, 4)
        for layer in (0, 2):
            out += struct.pack('<hhBB', speeds[layer] * 16, speeds[layer + 1] * 16, shares[layer], shares[layer + 1])
    return out


def runs(offsets, first, size):
    """The offsets of each map's entries, and of the end, as numbers of entries of `size` bytes."""
    if any((offset - first) % size for offset in offsets):
        raise ValueError('an offset lies inside an entry')
    return [(offset - first) // size for offset in offsets]


def destination(low, high, x, y):
    return (low | high << 8) & MAP_NUMBER, high & 0xFE, x, y


def long_exit_rows(rom, table, maps):
    offsets = rom.u16(table, maps + 1)
    starts = runs(offsets, offsets[0], 7)
    rows = []
    for n in range(starts[-1]):
        x, y, length, *to = rom.u8(table + offsets[0] + n * 7, 7)
        rows.append((x, y, length & 0x7F, length >> 7, *destination(*to)))
    return starts, rows


def exits(rom, pack):
    offsets = rom.u16(TILE_EXITS, MAPS + 1)
    starts = runs(offsets, offsets[0], 6)
    rows = []
    for n in range(starts[-1]):
        x, y, *to = rom.u8(TILE_EXITS + offsets[0] + n * 6, 6)
        rows.append((x, y, *destination(*to)))
    pack.numbers('tile_exit_starts', 'u16', starts)
    pack.records('tile_exits', 'BBH3Bx', rows)

    starts, rows = long_exit_rows(rom, LONG_EXITS, MAPS)
    pack.numbers('long_exit_starts', 'u16', starts)
    pack.records('long_exits', LONG_EXIT, rows)


def chest(record):
    x, y, low, high, contents = record
    kind = 1 if high & 0x80 else 2 if high & 0x40 else 3 if high & 0x20 else 0
    if kind == 2 and contents == SPRINT_SHOES:
        kind, contents = 1, SHOES_MONEY
    return x, y, (low | high << 8) & 0x1FF, kind, contents


def chests(rom, pack):
    starts = runs(rom.u16(CHEST_STARTS, MAPS + 1), 0, 5)
    pack.numbers('chest_starts', 'u16', starts)
    pack.records('chests', CHEST, [chest(rom.u8(CHESTS + n * 5, 5)) for n in range(starts[-1])])

    rows = []
    for place in (0xC04D0C, 0xC04E06, 0xC04E0A, 0xC04E0E):
        width, height = rom.u8(place, 2)
        rows.append((width, height, rom.bytes(place + 2, width * height)))
    pack.records('tile_patches', 'BB6s', rows)


def map_object(record):
    vehicle = record[7] >> 6
    marked = record[4] >> 7                 # a vehicle with its rider, or without a vehicle the special kind
    # of the special kind only, in place of the event
    down, rides = record[2] & 1, record[2] >> 1 & 1
    shift = (record[1] >> 5) * (16 if rides else 2)
    return (field(record[0:3], 0, 18), FIRST_OBJECT_FLAG + field(record[2:4], 6, 10),
            record[4] & 0x7F, record[5] & 0x3F,
            record[6], record[2] >> 2 & 7, record[5] >> 6, record[7] & 0x0F, record[8] & 3, min(record[7] >> 4 & 3, 2),
            vehicle, record[8] >> 3 & 3, record[8] >> 5,
            int(marked and vehicle != 0), int(marked and vehicle == 0), record[2] >> 5 & 1, record[8] >> 2 & 1,
            record[0] & 0x7F, record[0] >> 7, rides, record[1] & 0x1F, 0 if down else shift, shift if down else 0)


def objects(rom, pack):
    offsets = rom.u16(OBJECTS, MAPS + 1)
    starts = runs(offsets, offsets[0], 9)
    first = OBJECTS + offsets[0]
    pack.numbers('map_object_starts', 'u16', starts)
    pack.records('map_objects', OBJECT, [map_object(rom.bytes(first + n * 9, 9)) for n in range(starts[-1])])
    pack.numbers('object_shown_flags_new_game', 'u8', rom.u8(0xC0E0A0, 128))


def unpacked(rom, base, offsets, size=None):
    out = [rom.unpack(base + offset) for offset in offsets]
    if size is not None and any(len(block) != size for block in out):
        raise ValueError('a packed block at %06X is not of %d bytes' % (base, size))
    return out


def layers(rom, pack):
    pack.raw('map_tile_properties', b''.join(unpacked(rom, 0xD9A800, rom.u16(0xD9CD10, 42), 512)), 512)

    # a set can go on into the next 64 KB of the cartridge
    pack.raw('map_graphics', b''.join(tiles(rom.bytes(0xDFDB00 + offset, 0x2000), 4)
                                      for offset in rom.u24(0xDFDA00, 82)), 256 * 64)

    # a tile set is four times 256 cells, a corner of all the tiles after the other, the low bytes before the high ones
    out = b''
    for block in unpacked(rom, 0xDE0000, rom.u24(0xDFBA00, 75), 2048):
        words = [block[i] | block[1024 + i] << 8 for i in range(1024)]
        out += cells([words[corner * 256 + tile] for tile in range(256) for corner in range(4)])
    pack.raw('map_tile_sets', out, 256 * 4 * 6)

    out = b''
    for block in unpacked(rom, 0xE68780, rom.u24(0xE6CD60, 18), 0x1040):
        out += bytes(palette >> 2 & 7 for palette in block[:64]) + tiles(block[64:], 2)
    pack.raw('layer3_graphics', out, 64 + 256 * 64)

    pack.raw('map_palettes', rom.bytes(0xEDC480, 48 * 256), 256)


def moving_tiles(rom, pack):
    """Each set has sixteen groups, eight that move and eight that do not. The still ones of set 18 are missing, the
    table ends before them; they are empty."""
    starts = rom.u16(rom.ver(0xC091D5, 0xC0910A), 20)
    table, end = rom.ver(0xC091FF, 0xC09134), rom.ver(0xC0979F, 0xC096D4)
    places = []                 # of the pictures, each once; None for an empty one

    def picture(offset):
        if offset not in places:
            places.append(offset)
        return places.index(offset)

    sets = b''
    for start in starts:
        still = []
        for group in range(16):
            place = table + start + group * 10
            offsets = rom.u16(place + 2, 4)
            if group < 8:
                sets += struct.pack('<h4H', rom.s16(place)[0], *(picture(offset) for offset in offsets))
            else:
                still.append(picture(offsets[0] if place < end else None))
        sets += struct.pack('<8H', *still)
    pack.raw('moving_tile_sets', sets, 96)
    pack.raw('moving_tile_pictures',
             b''.join(tiles(bytes(128) if offset is None else rom.bytes(0xE60000 + offset, 128), 4)
                      for offset in places), 256)

    rows = []
    for start in rom.u16(end, 6):
        speed, size, *phases = rom.u16(rom.ver(0xC097AD, 0xC096E2) + start, 10)
        if any(place % 16 for place in (size, *phases)):
            raise ValueError('a phase of layer 3 does not begin at a tile')
        rows.append((speed, size // 16, *(phase // 16 for phase in phases)))
    pack.records('layer3_animations', '10H', rows)
    blocks = unpacked(rom, 0xE6CDC0, rom.u24(0xE6CDA0, 6), 0x1000)
    pack.raw('layer3_animation_tiles', b''.join(tiles(block, 2) for block in blocks), 256 * 64)


def moving_colours(rom, pack):
    """The places and lengths in the table count bytes of colours, the lengths two too few."""
    rows = b''
    table = rom.ver(0xC09825, 0xC0975A)
    for n in range(20):
        how, frames, start, length, source_low, source_high = rom.u8(table + n * 6, 6)
        kind = how >> 4 if how < 0x80 else 4
        rows += bytes((kind, how & 0x0F, frames, start // 2, length // 2 + 1, (source_low | source_high << 8) // 2))
    pack.raw('palette_cycles', rows, 12)
    pack.numbers('palette_cycle_colours', 'u16', rom.u16(0xE6F200, 256))
    pack.numbers('palette_glow_shares', 'u8', rom.u8(rom.ver(0xC08DF2, 0xC08D27), 18))


def overlays(rom, pack):
    out = b''
    for block in unpacked(rom, 0xC0F500, rom.u16(0xC0F4A0, 44), 272):
        out += block[:16]
        for cover in block[16:]:
            out += bytes((0, 0, 0) if cover == 0xFF else (0xC0 + (cover & 0x3F), cover >> 6 & 1, cover >> 7))
    pack.raw('map_overlays', out, 784)

    # a picture is four places in a store of tiles of one bit a dot
    out = b''
    for n in range(256):
        for place in rom.u16(0xC0EEA0 + n * 8, 4):
            out += tiles(rom.bytes(0xC0E2A0 + place, 8), 1)
    pack.raw('overlay_pictures', out, 256)

    # three bytes a piece: across, down, tile
    pack.raw('overlay_stair_pieces', rom.bytes(rom.ver(0xC0C9ED, 0xC0C91F), 5 * 9), 9)
    offsets = rom.u8(rom.ver(0xC0CC73, 0xC0CBA5), 5)
    pieces = rom.ver(0xC0CC7D, 0xC0CBAF)
    pack.raw('overlay_move_pieces', b''.join(rom.bytes(pieces + offset, 6) for offset in offsets), 6)


def property_record(rom, number, masks):
    record = bytearray(rom.bytes(PROPERTIES + number * PROPERTY_BYTES, PROPERTY_BYTES))
    if number in SKY_TOO_LARGE:
        record[23] = record[23] & 0xF0 | SIDE_32 << 2 | SIDE_32
    return properties(record, masks)


def build(rom, pack):
    pack.blocks('map_layouts', unpacked(rom, 0xD9D1B0, rom.u24(0xD9CD90, LAYOUTS)))
    masks = rom.u8(SIZE_MASKS, 4)
    pack.raw('map_property_records',
             b''.join(property_record(rom, n, masks) for n in range(MAPS)), 48)
    pack.blocks('map_titles', titles(rom))
    pack.numbers('map_entrance_scripts', 'u32', entrance_scripts(rom))
    pack.raw('layer_movements', movements(rom), 12)
    exits(rom, pack)
    chests(rom, pack)
    objects(rom, pack)
    layers(rom, pack)
    moving_tiles(rom, pack)
    moving_colours(rom, pack)
    overlays(rom, pack)
