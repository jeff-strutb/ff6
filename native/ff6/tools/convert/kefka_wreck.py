"""kefka_wreck.py: the two places of The Day the World Fell that the original does not have (kefka_worldfall.py).

The one is the Floating Continent as it falls: the high round place with the Statues is the original's, and behind it, where
the sea was, pieces of Vector go by. The other is in the heap that came of it all: the room in which Kefka was given his
magic has come down whole, or nearly, in one of the hollows of what is Kefka's Tower later on. Both are put together from the
original's tiles: the continent, the palace in ruins, the wreckage and the Magitek Factory.
"""
import struct

from . import kefka_study as study
from .kefka_bay import DARK_KIND, PLATES
from .kefka_study import SIDE, Place, Room, over
from .kefka_workrooms import (DOOR, FLOOR, PLATFORM, SWITCH, SWITCH_KIND, SWITCH_THROWN, THROWN_KIND, TRAIN, TURBINE,
                              UNDER_SWITCH)

CONTINENT, RUINS, HOLLOWS, HEAP, FACTORY = 394, 331, 287, 334, 262      # the original's maps
SEARCHLIGHTS = 46                       # in a map's record
NO_LAYER = 0
NOTHING_THERE = (None,) * 4
OPEN = 0x02, 0x0F                       # a floor for everybody, and ways out of it to all four sides

# ---- the hollow with the room in it ----

GROUND, LEFT_EDGE, RIGHT_EDGE = 0xFB, 0x70, 0x71        # kinds of the hollows
SKY = 6                                 # what the heap's outside has in this set of colours is the sky
HIS_CHAIR = 14, 13                      # src/field/infusion.c has the same
# The heap has four sets of its own colours, and the factory's three take others. The switches out of the Phantom Train have
# none left: they are in those of the heap's that come nearest.
HEAP_COLOURS, FACTORY_COLOURS = {n: n for n in range(8)}, {1: 2, 2: 7, 3: 6}
TRAINS_OWN, SWITCH_COLOURS = 5, 4       # the train's set, and the heap's

# The wall, from left to right: column and row in the hollows, and how many columns. They are of different walls there, so
# that nothing in it comes twice, and each goes on from the one before as it does somewhere in the original.
WALL = (5, 33, 10), (38, 22, 3), (6, 31, 2), (7, 3, 1), (6, 4, 3)
WALL_LEFT, WALL_AT, WALL_HEIGHT = 5, 2, 10
GROUND_ROWS, GROUND_COLUMNS = range(12, 16), range(6, 23)
FRONT_ROW, FRONT_FROM = 16, 54          # from here on it is the heap's outside, whose lowest path ends the ground
# Rock for the rest: the map, column, row and how many of both, and where it goes.
ROCKS = ((HOLLOWS, 29, 2, 5, 8, 0, 1), (HEAP, 36, 57, 5, 7, 0, 9), (HEAP, 42, 57, 1, 2, 5, 8), (HOLLOWS, 51, 42, 8, 8, 24, 2), (HEAP, 31, 27, 5, 7, 24, 10),
         (HEAP, 24, 28, 3, 9, 29, 10), (HEAP, 33, 57, 8, 6, 24, 16))
SEGMENTS = (10, 11, 12), (16, 17, 18)   # columns of what still stands of the room's wall
WALL_TOP, DOOR_COLUMN = 5, 18
SWITCHES = (16, 8), (17, 8)             # he throws the first
IN_THE_WAY = (*((x, y) for x in (6, 7, 8, 9, 19, 20, 21, 22) for y in (12, 13, 14, 15)), HIS_CHAIR)    # Statues, and the chair
PLATES_AT = 11, 11, 7, 5                # the floor that came with it: column, row, and how many


def colours_of(place, number):
    return [(one & 31, one >> 5 & 31, one >> 10 & 31)
            for one in struct.unpack_from('<16H', place.palette, number * study.COLOURS)]


def nearest(colours, others):
    """For each of the one set's colours the place of the other set's that comes nearest. The first is nothing."""
    return [0] + [min(range(1, 16), key=lambda n: sum((a - b) ** 2 for a, b in zip(one, others[n]))) for one in colours[1:]]


class Recoloured(Place):
    """The Phantom Train, in colours of another place's."""

    def __init__(self, pack, other, others_set, colours):
        super().__init__(pack, TRAIN, dict.fromkeys(range(8), colours))
        self.dots = nearest(colours_of(self, TRAINS_OWN), colours_of(other, others_set))

    def cells(self, layer, kind):
        return [one and (bytes(self.dots[dot] for dot in one[0]), *one[1:]) for one in super().cells(layer, kind)]


def rows_of(place, layer, x, y, columns, rows):
    for down in range(rows):
        for across in range(columns):
            yield across, down, place.cells(layer, place.kind(layer, x + across, y + down))


class Wide(Room):
    """A room whose second layer can be larger than the first."""

    def __init__(self, behind):
        super().__init__()
        self.behind, self.layouts[1] = behind, bytearray(behind * behind)

    def put(self, layer, x, y, cells, properties=study.BLOCKED):
        if layer == 0:
            super().put(layer, x, y, cells, properties)
            return
        kind = tuple(self.cell(one) for one in cells), None
        if kind not in self.kinds[layer]:
            self.kinds[layer].append(kind)
        self.layouts[layer][y * self.behind + x] = self.kinds[layer].index(kind)


class Plan:
    """What is where, in cells, and where one can walk."""

    def __init__(self):
        self.seen, self.free = {}, set()

    def put(self, layer, x, y, cells):
        self.seen[layer, x, y] = cells

    def stands(self, x, y, cells):
        """Before what is there, which goes onto the layer behind."""
        behind = [over(new, old) for new, old in zip(self.seen[1, x, y], self.seen[0, x, y])]
        self.seen[1, x, y] = [one and (*one[:2], 0) for one in behind]
        self.seen[0, x, y] = [one and (*one[:2], 0) for one in cells]

    def room(self, first=(), behind=SIDE):
        room = Wide(behind)
        for x, cells in enumerate(first):
            room.put(0, x, 0, cells)
        for (layer, x, y), cells in self.seen.items():
            room.put(layer, x, y, cells, OPEN if layer == 0 and (x, y) in self.free else study.BLOCKED)
        return room


def hollow(pack):
    hollows, heap = Place(pack, HOLLOWS, HEAP_COLOURS), Place(pack, HEAP, HEAP_COLOURS)
    factory = Place(pack, FACTORY, FACTORY_COLOURS)
    train = Recoloured(pack, heap, SWITCH_COLOURS, SWITCH_COLOURS)
    plan = Plan()
    for y in range(SIDE):
        for x in range(SIDE):
            plan.put(0, x, y, hollows.cells(0, DARK_KIND))
            plan.put(1, x, y, NOTHING_THERE)
    to_x = WALL_LEFT
    for x, y, columns in WALL:
        for across, down, cells in rows_of(hollows, 0, x, y, columns, WALL_HEIGHT):
            plan.put(0, to_x + across, WALL_AT + down, cells)
        to_x += columns
    for y in GROUND_ROWS:
        plan.put(0, GROUND_COLUMNS[0] - 1, y, hollows.cells(0, LEFT_EDGE))
        plan.put(0, GROUND_COLUMNS[-1] + 1, y, hollows.cells(0, RIGHT_EDGE))
        for x in GROUND_COLUMNS:
            plan.put(0, x, y, hollows.cells(0, GROUND))
            plan.free.add((x, y))
    for layer in (0, 1):
        for across, down, cells in rows_of(heap, layer, 0, FRONT_FROM, SIDE, 64 - FRONT_FROM):
            if layer == 0 or all(one is None or one[1] != SKY for one in cells):
                plan.put(layer, across, FRONT_ROW + down, cells)
            if heap.properties[heap.kind(0, across, FRONT_FROM + down)] == OPEN[0] and down < 2:
                plan.free.add((across, FRONT_ROW + down))
    for number, x, y, columns, rows, to_x, to_y in ROCKS:
        for across, down, cells in rows_of({HOLLOWS: hollows, HEAP: heap}[number], 0, x, y, columns, rows):
            plan.put(0, to_x + across, to_y + down, cells)
            plan.put(1, to_x + across, to_y + down, NOTHING_THERE)
    the_room(plan, factory, train)
    first = [plan.seen[0, SWITCHES[0][0], SWITCHES[0][1]],
             [one and (*one[:2], 0) for one in train.cells(1, int(SWITCH_THROWN[0][1:], 16))]]
    return plan.room(first), (heap, factory)


def the_room(plan, factory, train):
    for columns in SEGMENTS:
        for x in columns:
            n = x % 2
            plan.put(0, x, WALL_TOP, factory.cells(0, 0xA1 + n))
            for y in range(WALL_TOP + 1, FLOOR):
                row = y - WALL_TOP - 1 if y < FLOOR - 1 else 3
                plan.put(0, x, y, factory.cells(0, bytes.fromhex(PLATES[row])[n]))
    left, top, columns, rows = PLATES_AT
    for x in range(left, left + columns):
        for y in range(top, top + rows):
            plan.put(0, x, y, factory.cells(0, PLATFORM[(y - top) % 2] + (x - left) % 2))
            plan.free.add((x, y))
    from_x, from_y, columns, rows, layer = TURBINE
    for x, y, cells in rows_of(factory, layer, from_x, from_y, columns, rows):
        if factory.kind(layer, from_x + x, from_y + y) != DARK_KIND:
            plan.stands(SEGMENTS[0][0] + x, 7 + y, cells)
    plan.put(0, DOOR_COLUMN, FLOOR, factory.cells(0, PLATFORM[0]))
    plan.free.add((DOOR_COLUMN, FLOOR))
    plan.free.difference_update(IN_THE_WAY)
    for down, one in enumerate(DOOR):
        plan.stands(DOOR_COLUMN, FLOOR - 2 + down, factory.cells(0, int(one[1:], 16)))
    for x, y in SWITCHES:
        for down, one in enumerate((SWITCH[0], UNDER_SWITCH[0])):
            plan.stands(x, y + down, train.cells(1, int(one[1:], 16)))


# ---- the continent as it falls ----

CONTINENT_FROM, CONTINENT_AT = 44, 6    # its first column here, and how many rows down it is, with nothing above it
BROKEN_OFF, MIDDLE = 16, 15             # so many rows of it have no neighbours any more, and a column that is its own
STILL_THERE = 8                          # the first column of those rows, on the other side of the deep cleft in the west
# Where the slope in the east ends in each of them; what is beyond is a height of its own, across another cleft.
SLOPE_ENDS = {6: 22, 7: 22, 8: 23, 9: 24, 10: 25, 11: 25, 12: 26}
CONTINENT_COLOURS, RUINS_COLOURS = {n: n for n in range(8)}, {1: 7, 2: 7, 3: 4, 4: 5, 5: 6, 6: 5}
BEHIND = 64                             # columns and rows of the layer behind, which goes by from below
BEHIND_FROM = 3, 61                     # where it begins, so that nothing but sky is seen at first
# The pieces: column, row and how many of both in the ruins, and where they are. The layer goes round once to the end:
# the left half goes by first, and the right half when it has gone sideways, while only sky is to be seen.
PIECES = ((80, 44, 4, 8, 15, 18), (113, 7, 10, 8, 6, 27), (21, 8, 5, 8, 14, 37), (49, 7, 11, 11, 7, 46), (100, 8, 4, 7, 15, 57),
          (95, 45, 6, 7, 38, 17), (30, 14, 9, 10, 43, 26), (8, 7, 9, 10, 37, 38), (108, 45, 6, 9, 46, 50))
VOID = 0x01


def merged(ruins, upper, lower):
    """Two cells of the ruins in one, in the colours of the one that has more of it."""
    if upper is None or lower is None or upper[1] == lower[1]:
        return over(upper, lower)
    theirs = {ours: number for number, ours in sorted(RUINS_COLOURS.items(), reverse=True)}
    kept = upper if 2 * sum(map(bool, upper[0])) >= len(upper[0]) else lower

    def in_its_colours(one):
        if one is kept:
            return one[0]
        dots = nearest(colours_of(ruins, theirs[one[1]]), colours_of(ruins, theirs[kept[1]]))
        return bytes(dots[dot] for dot in one[0])

    return bytes(a or b for a, b in zip(in_its_colours(upper), in_its_colours(lower))), kept[1], 0


def falling(pack):
    continent, ruins = Place(pack, CONTINENT, CONTINENT_COLOURS), Place(pack, RUINS, RUINS_COLOURS)
    plan = Plan()
    for y in range(SIDE):
        for x in range(SIDE):
            plan.put(0, x, y, NOTHING_THERE)
    for down in range(SIDE - CONTINENT_AT):
        for way in (range(MIDDLE, SIDE), range(MIDDLE - 1, -1, -1)):
            for x in way:
                cells = continent.cells(0, continent.kind(0, CONTINENT_FROM + x, down))
                if down < BROKEN_OFF and (not STILL_THERE <= x < SLOPE_ENDS.get(down, SIDE) or not any(cells)):
                    break
                plan.put(0, x, CONTINENT_AT + down, cells)
                plan.free.add((x, CONTINENT_AT + down))
    for y in range(BEHIND):
        for x in range(BEHIND):
            plan.put(1, x, y, ruins.cells(0, VOID))
    for x, y, columns, rows, to_x, to_y in PIECES:
        behind = {(across, down): cells for across, down, cells in rows_of(ruins, 1, x, y, columns, rows)}
        for across, down, cells in rows_of(ruins, 0, x, y, columns, rows):
            both = [merged(ruins, one, other) for one, other in zip(cells, behind[across, down])]
            plan.put(1, to_x + across, to_y + down, [one and (*one[:2], 0) for one in both])
    return plan.room(behind=BEHIND), (continent, ruins)


def build_falling(pack, record):
    room, (continent, ruins) = falling(pack)
    return furnished(pack, record, room, with_colours(continent, (ruins, {1: 7, 3: 4, 4: 5, 5: 6})),
                     BEHIND, BEHIND_FROM)


def with_colours(base, *others):
    """A map's colours with sets of others: pairs of a place and whose of its sets becomes which."""
    palette = bytearray(base.palette)
    for place, sets in others:
        for theirs, ours in sets.items():
            palette[ours * study.COLOURS:(ours + 1) * study.COLOURS] = \
                place.palette[theirs * study.COLOURS:(theirs + 1) * study.COLOURS]
    return palette


def build_hollow(pack, record):
    room, (heap, factory) = hollow(pack)
    return furnished(pack, record, room, with_colours(heap, (factory, FACTORY_COLOURS)))


def build_heap(pack, record):
    """The original's, from before he put up his searchlights. The third layer is what is seen in their beams."""
    record = bytearray(record)
    record[SEARCHLIGHTS] = 0
    struct.pack_into('<H', record, 2 * study.LAYER_BYTES, NO_LAYER)
    return record


def furnished(pack, record, room, palette, behind=SIDE, start=(0, 0)):
    """As kefka_study.py does it, with twice the tiles, and the second layer as large as it has to be."""
    tiles = b''.join(room.tiles)
    size = study.SET_TILES * study.TILE
    if len(tiles) > 3 * size or any(len(kinds) > 256 for kinds in room.kinds):
        raise ValueError('too many tiles in a place: %d' % len(room.tiles))
    record = bytearray(record)
    # The third set goes over the second half of the second, and the fourth over that of the third.
    record[study.GRAPHICS:study.GRAPHICS + 4] = (
        study.added(pack, 'map_graphics', tiles[first * study.TILE:][:size]) for first in (0, 256, 384, 512))
    record[study.TILE_SETS:study.TILE_SETS + 2] = (study.added(pack, 'map_tile_sets', room.tile_set(layer))
                                                   for layer in range(2))
    record[study.TILE_PROPERTIES] = study.added(pack, 'map_tile_properties', room.floors + room.exits)
    record[study.PALETTE] = study.added(pack, 'map_palettes', palette)
    record[study.MOVING_TILES] = record[study.TILES_MOVE] = 0
    record[study.SONG] = record[SEARCHLIGHTS] = 0
    layouts = pack.blocks_of('map_layouts')
    pack.change_blocks('map_layouts', layouts + [bytes(layout) for layout in room.layouts])
    for layer in range(3):
        side, first = (behind, start) if layer == 1 else (SIDE, (0, 0))
        struct.pack_into('<H4B', record, layer * study.LAYER_BYTES, len(layouts) + layer, side - 1, side - 1, *first)
    record[3 * study.LAYER_BYTES:3 * study.LAYER_BYTES + 2] = 0, 0          # the camera has no edges
    return record
