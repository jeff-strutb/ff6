"""kefka_bay.py: the bay of the Magitek Factory where the Armors are given their power, as the game's own opening movie has
it: he stands on a bridge between two soldiers before a column of glass, the three Armors wait below him on their
cables, and behind them is the gate (kefka_crown.py).

No room of the original's factory has all of that together, so this one is put together from its pieces: the walls, the
bridge, the floor, the machines and the pillars are the factory's, and the column is an Esper tube of the research
facility, which shares its colours. Every tile is the original's.
"""
import struct

from . import kefka_study as study
from .kefka_study import SIDE, Place, Room, furnished, machines

FACTORY, BRIDGES, FACILITY, PALACE = 262, 410, 271, 250         # the original's maps
OWN_COLOURS = {n: n for n in range(8)}
LIGHT, WHITE = 6, 0x7FFF                # a set of colours that no piece here has: what comes in by the gate
LIGHT_KIND = 0                          # the tile of it
LEFT, RIGHT, TOP = 3, 27, 4             # its walls
BRIDGE, FLOOR, FRONT = 13, 18, 24       # rows
MIDDLE = 15
GATE = 14, 15, 3, 3                     # column, row, and how many of both
COLUMN_MOVED = 1, -2                    # from where kefka_study.py has the tube

# Rows of the walls, by turns: the factory's own.
PLATES = ('56 57', '66 67', '74 75', '84 85', '66 67', '76 77', '66 67', '76 77')
UNDER = '74 75', '84 85', '86 87'
# Column, row, how many of both, and where they go.
TURBINES = (19, 49, 3, 5, 5, 15), (19, 49, 3, 5, 23, 15)
DARK_KIND = 1                           # nothing but black
PILLAR = 0x3F, 0x4F, 0x5F
LEAF = 0x4F                             # of the gate: the same plates


def composed(factory, bridges, facility):
    room, seen = Room(), {}
    nothing = (None,) * 4

    def put(layer, x, y, cells):
        seen[layer, x, y] = cells

    def stands(x, y, cells):
        """Something before a wall or on the floor, which goes behind it onto the other layer: people are before both."""
        seen[1, x, y], seen[0, x, y] = ([one and (*one[:2], 0) for one in both] for both in (seen[0, x, y], cells))

    for y in range(SIDE):
        for x in range(SIDE):
            put(0, x, y, factory.cells(0, 1))
            put(1, x, y, nothing)
    across = range(LEFT + 1, RIGHT)
    for x in across:
        n = (x - LEFT - 1) % 2
        put(0, x, TOP, factory.cells(0, 0xA1 + n))
        for row, pair in enumerate(PLATES):
            put(0, x, TOP + 1 + row, factory.cells(0, bytes.fromhex(pair)[n]))
        put(0, x, BRIDGE, bridges.cells(0, bridges.kind(0, 40 + n, 12)))
        put(1, x, BRIDGE, bridges.cells(1, bridges.kind(1, 42, 12)))
        put(0, x, BRIDGE + 1, bridges.cells(0, bridges.kind(0, 42, 13)))
        put(1, x, BRIDGE + 1, bridges.cells(1, bridges.kind(1, 42, 13)))
        for row, pair in enumerate(UNDER):
            put(0, x, BRIDGE + 2 + row, factory.cells(0, bytes.fromhex(pair)[n]))
        for y in range(FLOOR, FRONT):
            put(0, x, y, factory.cells(0, 0xC3 + n + 0x10 * ((y - FLOOR) % 2)))
        put(1, x, FRONT, factory.cells(1, factory.kind(1, 18 + n, 57)))
        put(1, x, FRONT + 1, factory.cells(1, 0x02))
    for x, column, corner in ((LEFT, 1, 1), (RIGHT, 26, 29)):
        for y in range(TOP, FRONT + 2):
            at = (column, 39) if y == TOP else (corner, 57 + y - FRONT) if y >= FRONT else (column, 41 + (y - TOP) % 8)
            for layer in (0, 1):
                put(layer, x, y, factory.cells(layer, factory.kind(layer, *at)))
    for x, y, columns, rows, to_x, to_y in TURBINES:
        for row in range(rows):
            for column in range(columns):
                kind = factory.kind(1, x + column, y + row)
                if kind != DARK_KIND:
                    stands(to_x + column, to_y + row, factory.cells(1, kind))

    x, y, columns, rows = GATE
    for row in range(rows):
        for column in (x - 1, x + columns):
            stands(column, y + row, factory.cells(1, PILLAR[row]))
        for column in range(columns):
            put(0, x + column, y + row, factory.cells(1, LEAF))

    for (x, y), cells in machines(facility).items():
        x, y = x + COLUMN_MOVED[0], y + COLUMN_MOVED[1]
        if y < BRIDGE:
            stands(x, y, [one and (one[0], 1 if one[1] == study.MACHINE_COLOURS[1] else one[1], 0) for one in cells])
    # The gate's leaf as the light in it: not in the room until it opens (gate_opens).
    room.put(0, 0, 0, [one and (one[0], LIGHT, 0) for one in factory.cells(1, LEAF)])
    for (layer, x, y), cells in seen.items():
        room.put(layer, x, y, cells)
    x, y, columns, rows, to_x, to_y = study.GLASS
    for row in range(rows):
        for column in range(columns):
            room.layouts[2][(to_y + COLUMN_MOVED[1] + row) * SIDE + to_x + COLUMN_MOVED[0] + column] = \
                facility.kind(2, x + column, y + row)
    return room


def build(pack, record):
    """Adds what the bay is made of. Returns its properties, from the hall's."""
    factory, bridges = (Place(pack, number, OWN_COLOURS) for number in (FACTORY, BRIDGES))
    room = composed(factory, bridges, Place(pack, FACILITY, study.MACHINE_COLOURS))
    palette = bytearray(factory.palette)
    palette[LIGHT * study.COLOURS:(LIGHT + 1) * study.COLOURS] = struct.pack('<H', WHITE) * 16
    size, _ = pack.shape('map_property_records')
    song = pack.data('map_property_records')[PALACE * size + study.SONG]        # the Empire's goes on
    return furnished(pack, record, room, palette, song)


def gate_opens(s, first_row, rows):
    """So much of the gate is light."""
    x, _, columns, _ = GATE
    s.do(0x73, x, first_row, columns, rows, bytes((LIGHT_KIND,)) * (columns * rows))
