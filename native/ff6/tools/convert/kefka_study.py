"""kefka_study.py: the hidden chamber behind Kefka's desk, where he keeps the captive Esper (kefka_room.py).

It is an old cell of the palace that he has made himself at home in: the walls, the plates of the floor and the rest are those
of the cells below his room, and the bookshelf, the roses, the lamps and the red carpets are as in the room itself. What does
not belong there is the Esper chamber, out of the Magitek Research Facility, the chair in which he was given his magic
(kefka_workrooms.py), with a tube to it from the chamber, and the switch for them on the wall. The chair and the tube are
sprites (src/field/infusion.c); every tile is the original's. They are never seen together there, so the room gets a set of
graphics, tile sets and colours made of all.
"""
import struct

from .event_writer import CAMERA, DOWN, UP, speed, walk
from .kefka_common import NOTHING, PRESENT

PALACE, ROOMS, HALL, TRAIN = 250, 271, 274, 3     # the original's maps
SIDE = 32
CAPTIVE = 0x10
CAPTIVE_PALETTE, CAPTIVE_COLOURS = 5, 3  # its colours are Kefka's too: so it has them in a palette of its own
CAPTIVE_AT, STANDS_AT, ENTERS_AT, DOOR = (14, 11), (14, 16), (14, 19), (14, 20)
SQUARES = (*DOOR, 'leave study'),
CAPTIVE_OF_HALL = 1                     # among the hall's objects
# How the original has that Esper float, up and down: 11 bytes for each of them, its number first.
FLOATS, FLOATS_ENDS = 0x27A28 + 1, 0x27A28 + 11

# Of a map's properties:
LAYER_BYTES, TILE_PROPERTIES, GRAPHICS, TILE_SETS, PALETTE, MOVING_TILES, SONG, TILES_MOVE = 6, 24, 25, 30, 34, 36, 38, 40

# The room in the palace's kinds of tiles. The doorway is in the middle of the front.
LEFT, TOP, FLOOR = 7, 6, 12             # where it goes, and the first row of its floor
FIRST_LAYER = (
    '23 41 41 41 41 41 41 41 41 41 41 41 41 41 24',
    '32 51 51 51 51 51 51 51 51 51 51 51 51 51 30',
    '32 61 61 61 61 61 61 61 61 61 61 61 61 61 30',
    '32 71 71 71 71 71 71 71 71 71 71 71 71 71 30',
    '32 61 61 61 61 61 61 61 61 61 61 61 61 61 30',
    '32 71 71 71 71 71 71 71 71 71 71 71 71 71 30',
    *('32 63 63 63 45 43 44 63 63 45 43 44 63 63 30', '32 63 63 63 55 53 54 63 63 55 53 54 63 63 30') * 3,
    '33 63 63 63 63 63 63 63 63 63 63 63 63 63 34',
    '3e 63 63 63 63 63 63 63 63 63 63 63 63 63 3e',
    '01 3e 3e 3e 3e 3e 3e 63 3e 3e 3e 3e 3e 3e 01',
    '01 01 01 01 01 01 01 3e 01 01 01 01 01 01 01',
)
# What else there is: the layer, the column and row, and its tiles row by row.
THINGS = (
    (1, 7, 18, '00 21 21 21 21 21 22 00 20 21 21 21 21 21 00', '01 01 01 01 01 01 33 21 34 01 01 01 01 01 01',      # the front
     '00 11 11 11 11 11 11 01 11 11 11 11 11 11 00', '00 00 00 00 00 00 00 11 00 00 00 00 00 00 00'),
    (0, 8, 9, 'b3 81', 'c3', 'd3', '95', '96'), (1, 8, 9, '60', '70', '85', '94'),                      # as in a cell
    (0, 10, 8, '80'), (0, 19, 8, '80'),                                                                 # lamps
    (1, 10, 9, '58 59', '68 69', '78 79', '63 63'), (0, 10, 12, 'eb ec'),                               # the bookshelf
    (0, 18, 12, '88 89 8a', '98 99 9a', '98 99 9a', 'a8 a9 aa'),                                        # the chair's carpet
    (1, 9, 14, '6b', '6a 63', '63 63'), (0, 9, 15, '67 7f', '66 8f'),                                   # roses, and a chair
    (0, 12, 15, '88 89 89 89 8a', '98 99 99 99 9a', 'a8 a9 a9 a9 aa'),                                  # a carpet
)
TABLE = 9, 15                           # the back of it, which in his room nobody can get to
CHAIR = 19, 13                          # src/field/infusion.c has the same
SOLID = TABLE, CHAIR, (18, 12), (19, 12), (20, 12), (18, 13)     # with what is behind the chair, and the tube
# The switch, and what is under it: kinds of the second layer in the engine of the Phantom Train, as in the room where he
# was first given magic. Its two states are the first layer's first two kinds of tiles.
SWITCH, SWITCH_COLOURS = (20, 9), 7
AT_THE_SWITCH = 20, 12
SWITCH_TILE, THROWN_TILE, UNDER_SWITCH = 0xEB, 0xFB, 0xFC
SWITCH_KIND, THROWN_KIND = range(2)
TRAINS = 5                              # the set of colours it has there
# Of the set it has here the upper half is the windows'. So it keeps these of its colours, and four that hardly differ from
# one of them are that one.
KEPT, NEARLY = (0, 1, 3, 4, 5, 7, 11, 15), {6: 5, 8: 7, 9: 4, 10: 5}

# The Esper chamber. Layer, column and row in the facility's rooms, how many of both, and where they go; what is left out.
MACHINES = (1, 16, 23, 6, 3, 12, 7), (1, 16, 26, 6, 3, 12, 10), (0, 16, 28, 6, 2, 12, 12), (1, 16, 30, 5, 1, 12, 14)
NO_MACHINE = {0x01, 0x00, 0x10, 0x11, 0x21, 0x23, 0x33, 0x52, 0x62, 0x66, 0x67, 0x69, 0x76, 0x77, 0x86, 0x87}, {0x01, 0x90}
GLASS = 17, 24, 3, 6, 13, 8             # the chamber's glass is the third layer
# The sets of colours, by the palace's and by the chamber's; the glass has its own from the first.
CASTLE_COLOURS, MACHINE_COLOURS = {n: n for n in range(1, 6)}, {0: 0, 1: 6}
COLOURS = 32                            # bytes of a set
BLOCKED = 0xF7, 0xFF
DARK = 5                                # red, green and blue together, of 31 each

CELL = struct.Struct('<H4B')            # tile, colours, in front, turned left to right and upside down
NO_CELL = 0, 0, 0, 0, 0
TILE, SET_TILES = 64, 256


class Place:
    """One of the original's maps, to take tiles from."""

    def __init__(self, pack, number, colours):
        size, _ = pack.shape('map_property_records')
        record = pack.data('map_property_records')[number * size:][:size]
        blocks = pack.blocks_of('map_layouts')
        self.layers = []
        for layer in range(3):
            layout, last_column = struct.unpack_from('<HB', record, layer * LAYER_BYTES)
            self.layers.append((blocks[layout], last_column + 1))
        graphics, bytes_of_set = pack.data('map_graphics'), SET_TILES * TILE
        self.tiles = bytearray(1024 * TILE)
        for first, one in zip((0, 256, 384, 512), record[GRAPHICS:GRAPHICS + 4]):
            if first < 512 or one != record[GRAPHICS + 2]:
                self.tiles[first * TILE:first * TILE + bytes_of_set] = graphics[one * bytes_of_set:][:bytes_of_set]
        self.set_bytes, _ = pack.shape('map_tile_sets')
        self.sets = [pack.data('map_tile_sets')[one * self.set_bytes:][:self.set_bytes]
                     for one in record[TILE_SETS:TILE_SETS + 2]]
        size, _ = pack.shape('map_tile_properties')
        self.properties = pack.data('map_tile_properties')[record[TILE_PROPERTIES] * size:][:size]
        size, _ = pack.shape('map_palettes')
        self.palette = pack.data('map_palettes')[record[PALETTE] * size:][:size]
        self.colours = colours

    def kind(self, layer, x, y):
        layout, columns = self.layers[layer]
        return layout[y * columns + x]

    def cells(self, layer, kind):
        """Its four: the dots as they are seen, the colours, and if it is in front."""
        out = []
        for corner in range(4):
            tile, colours, front, turned, upside = CELL.unpack_from(self.sets[layer], (4 * kind + corner) * CELL.size)
            dots = self.tiles[tile * TILE:(tile + 1) * TILE]
            rows = [dots[n:n + 8] for n in range(0, TILE, 8)]
            if turned:
                rows = [row[::-1] for row in rows]
            dots = b''.join(rows[::-1] if upside else rows)
            out.append((dots, self.colours[colours], front) if any(dots) else None)
        return out


class Switch(Place):
    def cells(self, layer, kind):
        return [one and (bytes(KEPT.index(NEARLY.get(dot, dot)) for dot in one[0]), *one[1:])
                for one in super().cells(layer, kind)]


class Room:
    """The room's own tiles, tile sets and layouts, as they are put together."""

    def __init__(self):
        self.tiles, self.kinds = [bytes(TILE)], ([], [])
        self.floors, self.exits = bytearray(BLOCKED[:1] * 256), bytearray(BLOCKED[1:] * 256)
        self.layouts = [bytearray(SIDE * SIDE) for _ in range(3)]

    def cell(self, one):
        if one is None:
            return NO_CELL
        dots, colours, front = one
        if dots not in self.tiles:
            self.tiles.append(dots)
        return self.tiles.index(dots), colours, front, 0, 0

    def put(self, layer, x, y, cells, properties=BLOCKED):
        kind = tuple(self.cell(one) for one in cells), properties if layer == 0 else None
        kinds = self.kinds[layer]
        if kind not in kinds:
            kinds.append(kind)
        number = kinds.index(kind)
        if layer == 0:
            self.floors[number], self.exits[number] = properties
        self.layouts[layer][y * SIDE + x] = number

    def tile_set(self, layer):
        cells = [cell for kind, _ in self.kinds[layer] for cell in kind]
        return b''.join(CELL.pack(*cell) for cell in cells).ljust(SET_TILES * 4 * CELL.size, b'\0')


def over(upper, lower):
    """Two cells of machines in one."""
    if upper is None or lower is None:
        return upper or lower
    if upper[1] != lower[1]:
        return upper                    # which covers all of it, or nearly
    return bytes(a or b for a, b in zip(upper[0], lower[0])), upper[1], 1


def machines(place):
    """What stands where: four cells for each place."""
    out = {}
    for layer, x, y, columns, rows, to_x, to_y in MACHINES:
        for row in range(rows):
            for column in range(columns):
                kind = place.kind(layer, x + column, y + row)
                if kind in NO_MACHINE[layer]:
                    continue
                at = to_x + column, to_y + row
                cells = place.cells(layer, kind)
                there = out.get(at, (None,) * 4)
                out[at] = [over(*((new, old) if layer == 0 else (old, new))) for new, old in zip(cells, there)]
    return without_dark(out, place)


def without_dark(stand, place):
    """The facility's machines stand in the dark. Here there is a floor, so what is only dark round their feet goes."""
    theirs = {ours: number for number, ours in MACHINE_COLOURS.items()}
    dots = {}
    for (x, y), cells in stand.items():
        for corner, one in enumerate(cells):
            for n, dot in enumerate(one[0] if one else ()):
                if dot:
                    dots[16 * x + corner % 2 * 8 + n % 8, 16 * y + corner // 2 * 8 + n // 8] = one[1], dot

    def is_dark(at):
        colours, dot = dots[at]
        value, = struct.unpack_from('<H', place.palette, theirs[colours] * COLOURS + 2 * dot)
        return (value & 31) + (value >> 5 & 31) + (value >> 10 & 31) <= DARK

    def beside(x, y):
        return (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)

    left = [at for at in dots if at[1] >= 16 * FLOOR and any(one not in dots for one in beside(*at))]
    while left:
        at = left.pop()
        if at in dots and at[1] >= 16 * FLOOR and is_dark(at):
            del dots[at]
            left += beside(*at)

    def kept(x, y, corner, one):
        left, top = 16 * x + corner % 2 * 8, 16 * y + corner // 2 * 8
        seen = bytes(dot if (left + n % 8, top + n // 8) in dots else 0 for n, dot in enumerate(one[0]))
        return (seen, *one[1:]) if any(seen) else None

    return {(x, y): [one and kept(x, y, corner, one) for corner, one in enumerate(cells)]
            for (x, y), cells in stand.items()}


def composed(castle, facility, train):
    room = Room()
    switch, thrown = ([one and (*one[:2], 0) for one in train.cells(1, kind)] for kind in (SWITCH_TILE, THROWN_TILE))
    room.put(0, 0, 0, switch)
    room.put(0, 1, 0, thrown)
    stand = machines(facility)
    seen = {}

    def put(layer, x, y, kinds):
        for column, kind in enumerate(bytes.fromhex(kinds)):
            cells = castle.cells(layer, kind) if layer == 0 or kind else (None,) * 4
            solid = (x + column, y) in SOLID
            seen[layer, x + column, y] = cells, BLOCKED if solid else (castle.properties[kind], castle.properties[256 + kind])

    for y in range(SIDE):
        put(0, 0, y, '01' * SIDE)
        put(1, 0, y, '00' * SIDE)
    for row, kinds in enumerate(FIRST_LAYER):
        put(0, LEFT, TOP + row, kinds)
    for layer, x, y, *rows in THINGS:
        for row, kinds in enumerate(rows):
            put(layer, x, y + row, kinds)
    for x, y, cells in ((*SWITCH, switch), (SWITCH[0], SWITCH[1] + 1, train.cells(1, UNDER_SWITCH))):
        seen[1, x, y] = [one and (*one[:2], 0) for one in seen[0, x, y][0]], BLOCKED        # the wall behind it
        seen[0, x, y] = [one and (*one[:2], 0) for one in cells], BLOCKED
    for (layer, x, y), (cells, properties) in seen.items():
        if (x, y) not in stand:
            room.put(layer, x, y, cells, properties)
        elif layer == 0:
            behind = [one and (*one[:2], 0) for one in cells]
            machine = [one and (*one[:2], int(y < FLOOR)) for one in stand[x, y]]
            # Whoever steps up to its foot is seen before it.
            for on_layer, there in enumerate((behind, machine) if y < FLOOR else (machine, behind)):
                room.put(on_layer, x, y, there)
    x, y, columns, rows, to_x, to_y = GLASS
    for row in range(rows):
        for column in range(columns):
            room.layouts[2][(to_y + row) * SIDE + to_x + column] = facility.kind(2, x + column, y + row)
    return room


def build(pack, record):
    """Adds what the room is made of. Returns its properties, from the hall's."""
    castle, facility = Place(pack, PALACE, CASTLE_COLOURS), Place(pack, ROOMS, MACHINE_COLOURS)
    train = Switch(pack, TRAIN, dict.fromkeys(range(8), SWITCH_COLOURS))
    palette = bytearray(castle.palette)
    for theirs, ours in MACHINE_COLOURS.items():
        palette[ours * COLOURS:(ours + 1) * COLOURS] = facility.palette[theirs * COLOURS:(theirs + 1) * COLOURS]
    for ours, theirs in enumerate(KEPT):
        struct.pack_into('<2B', palette, SWITCH_COLOURS * COLOURS + 2 * ours,
                         *train.palette[TRAINS * COLOURS + 2 * theirs:][:2])
    return furnished(pack, record, composed(castle, facility, train), palette, 0)         # the palace's song goes on


def added(pack, name, data):
    """One more of a kind. Returns its number."""
    size, count = pack.shape(name)
    pack.change(name, pack.data(name) + bytes(data).ljust(size, b'\0'))
    return count


def furnished(pack, record, room, palette, song):
    """A map's properties with a room of our own, whose tiles, colours and layouts it adds."""
    tiles = b''.join(room.tiles)
    if len(room.tiles) > SET_TILES + SET_TILES // 2 or any(len(kinds) > 256 for kinds in room.kinds):
        raise ValueError('too many tiles in a room')
    record = bytearray(record)
    first = added(pack, 'map_graphics', tiles[:SET_TILES * TILE])
    second = added(pack, 'map_graphics', tiles[SET_TILES * TILE:])
    record[GRAPHICS:GRAPHICS + 4] = first, second, first, first         # the last two are not used
    record[TILE_SETS:TILE_SETS + 2] = (added(pack, 'map_tile_sets', room.tile_set(layer)) for layer in range(2))
    record[TILE_PROPERTIES] = added(pack, 'map_tile_properties', room.floors + room.exits)
    record[PALETTE] = added(pack, 'map_palettes', palette)
    record[MOVING_TILES] = record[TILES_MOVE] = 0
    record[SONG] = song
    layouts = pack.blocks_of('map_layouts')
    pack.change_blocks('map_layouts', layouts + [bytes(layout) for layout in room.layouts])
    for layer in range(3):
        struct.pack_into('<H4B', record, layer * LAYER_BYTES, len(layouts) + layer, SIDE - 1, SIDE - 1, 0, 0)
    record[3 * LAYER_BYTES:3 * LAYER_BYTES + 2] = 0, 0          # the camera has no edges
    return record


def people(pack, row):
    first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * HALL)[0]
    captive = row.unpack_from(pack.data('map_objects'), (first + CAPTIVE_OF_HALL) * row.size)
    return [(NOTHING, PRESENT, *CAPTIVE_AT, *captive[4:])]


def look_up(s, rows, wait=True):
    """From where the leader is in the middle: 3 rows show the whole chamber, and 1 leaves room for the window."""
    s.do(0x38)
    s.move(CAMERA, speed(2), walk(UP, rows), wait=wait)


def look_down(s, rows):
    s.move(CAMERA, speed(2), walk(DOWN, rows))


def throws(s, on):
    s.do(0x73, *SWITCH, 1, 1, THROWN_KIND if on else SWITCH_KIND)


def opens(s, original, spent):
    s.label('study opens')
    s.do(0x60, 0x08 + CAPTIVE_PALETTE, CAPTIVE_COLOURS, 0x43, CAPTIVE, CAPTIVE_PALETTE)
    lies_still = s.own_label()
    s.when(spent, lies_still)
    s.do(0x78, CAPTIVE)
    s.do(bytes((CAPTIVE,)) + original[FLOATS:FLOATS_ENDS])
    s.label(lies_still)
    s.back()
