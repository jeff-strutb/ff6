"""kefka_workrooms.py: Cid's two rooms in the Magitek Factory (kefka_crown.py).

In the workroom he makes the Slave Crown: his bench, his shelves and papers, a stove, crates, a chain with its hook and a
machine. In the other he puts magic into people: an Esper chamber for who gives it, a chair for who gets it, a tube from
one to the other, the machine that drives it between them, the switches of that on the wall, and a desk. The chair
and the tube are sprites (src/field/infusion.c).

The original has neither room, so they are put together from its pieces: the walls, floors and machines are the factory's
own, the chamber is one of the research facility's, which shares its colours, the furniture is that of the palace at Vector, most of it from its sickroom, the stove is from Vector's inn, and the switches
are the levers in the engine of the Phantom Train.
"""
from . import kefka_study as study
from .kefka_bay import DARK_KIND, OWN_COLOURS, PLATES
from .kefka_study import SIDE, Place, Room, furnished, machines, over

FACTORY, FACILITY, PALACE, INN, TRAIN = 262, 271, 250, 246, 3     # the original's maps
STOVE_COLOURS, SWITCH_COLOURS, FURNITURE_COLOURS, IRON_COLOURS = 4, 4, 6, 1     # 4 and 6 are free here
# The palace's iron has the factory's own colours, but for the last: that is a red lamp's there, and here nearly black.
LAST_IRON, NEARLY_BLACK = 15, 10
MIDDLE = 12
WORKROOM_DOOR, DOOR_AT = 8, 16           # columns; both are in the back wall
BENCH_AT = 12, 13
HER_CHAMBER, HIS_CHAIR = (7, 11), (16, 13)     # who is there; src/field/infusion.c has the same
SWITCHES = (17, 8), (18, 8), (19, 8)     # the one in the middle is thrown
SWITCH_KIND, THROWN_KIND = range(2)     # the first layer's first two kinds of tiles there
CHAMBER_MOVED = -7, 0                   # from where kefka_study.py has it
TOP, FLOOR, FRONT = 5, 11, 19           # rows: the wall's top, the first of the floor, and what closes the room
NOTHING_THERE = (None,) * 4

# What stands there: column and row, and its kinds of tiles row by row. Of the palace, a letter before each is the layer:
# a in front, b behind; with both, one lies on the other.
BENCH = 'a2b a3f a2e a2d', 'a3b a3c a3c a3d'
SHELF = 'b58 b59', 'b68 b69', 'b78 b79'
DESK = 'a2b a2e', 'a3b a3c'              # its right end is at a wall
SWITCH, SWITCH_THROWN, UNDER_SWITCH = ('beb',), ('bfb',), ('bfc',)
BOOK = 'a2e', 'a3c'
LAMP, BUCKET = ('a80',), ('abe',)
STOVE = '. bb2', 'bc1 bc2', 'ad1 ad2'
DOOR = 'a04', 'a14'
HOOK = 'a1b', 'a1b', 'a1b', 'a1a'
CRATE = 'b03 b04', 'a0a a0b'
PIPE = 'b99 b9a b9b', 'ba9 baa bab', 'bb9 bba bbb', 'bc9 bca bcb', '. bda .'          # down from the ceiling, with a valve
# Column, row and how many of both in the factory's map, the layer.
TURBINE, OPEN_TURBINE = (19, 49, 3, 5, 1), (11, 22, 3, 4, 1)   # the second has its cover off


PLATFORM = 0xC3, 0xD3
FREE = 0x02, 0x8F                       # of a kind of tile: the floor, from every side


class Plan:
    """What is where, before it is made into the room's own tiles."""

    def __init__(self, factory, left, right, floor):
        self.seen, self.glass, self.left, self.right = {}, {}, left, right
        for y in range(SIDE):
            for x in range(SIDE):
                self.put(0, x, y, factory.cells(0, DARK_KIND))
                self.put(1, x, y, NOTHING_THERE)
        for x in range(left + 1, right):
            n = (x - left - 1) % 2
            self.put(0, x, TOP, factory.cells(0, 0xA1 + n))
            for y in range(TOP + 1, FLOOR):
                row = y - TOP - 1 if y < FLOOR - 1 else 3       # the last is the wall's foot
                self.put(0, x, y, factory.cells(0, bytes.fromhex(PLATES[row])[n]))
            for y in range(FLOOR, FRONT):
                self.put(0, x, y, factory.cells(0, floor[(y - FLOOR) % 2][n]))
            self.put(1, x, FRONT, factory.cells(1, factory.kind(1, 18 + n, 57)))
            self.put(1, x, FRONT + 1, factory.cells(1, 0x02))
        for x, column, corner in ((left, 1, 1), (right, 26, 29)):
            for y in range(TOP, FRONT + 2):
                at = ((column, 39) if y == TOP else (corner, 57 + y - FRONT) if y >= FRONT
                      else (column, 41 + (y - TOP) % 8))
                for layer in (0, 1):
                    self.put(layer, x, y, factory.cells(layer, factory.kind(layer, *at)))

    def put(self, layer, x, y, cells):
        self.seen[layer, x, y] = cells

    def stands(self, x, y, cells):
        """Before the wall or on the floor, which goes behind it onto the other layer. People are before both."""
        there = self.seen[0, x, y]
        if self.seen[1, x, y] != NOTHING_THERE:                 # something stands there already
            cells = [over(new, old) for new, old in zip(cells, there)]
            there = self.seen[1, x, y]
        self.seen[1, x, y], self.seen[0, x, y] = ([one and (*one[:2], 0) for one in both] for both in (there, cells))

    def piece(self, place, x, y, rows):
        for down, row in enumerate(rows):
            for across, kinds in enumerate(row.split()):
                if kinds != '.':
                    cells = NOTHING_THERE
                    for kind in kinds.split('+'):
                        one = place.cells('ab'.index(kind[0]), int(kind[1:], 16))
                        cells = [over(upper, lower) for upper, lower in zip(cells, one)]
                    self.stands(x + across, y + down, cells)

    def machine(self, factory, x, y, which=TURBINE):
        from_x, from_y, columns, rows, layer = which
        for row in range(rows):
            for column in range(columns):
                kind = factory.kind(layer, from_x + column, from_y + row)
                if kind != DARK_KIND:
                    self.stands(x + column, y + row, factory.cells(layer, kind))

    def chamber(self, facility):
        across, down = CHAMBER_MOVED
        for (x, y), cells in machines(facility).items():
            self.stands(x + across, y + down,
                        [one and (one[0], 1 if one[1] == study.MACHINE_COLOURS[1] else one[1], 0) for one in cells])
        x, y, columns, rows, to_x, to_y = study.GLASS
        for row in range(rows):
            for column in range(columns):
                self.glass[to_x + across + column, to_y + down + row] = facility.kind(2, x + column, y + row)

    def platform(self, factory, x, y, columns, rows):
        for row in range(rows):
            for column in range(columns):
                self.put(0, x + column, y + row, factory.cells(0, PLATFORM[row % 2] + column % 2))

    def room(self, *first, open_floor=()):
        """What comes first has the first numbers among the first layer's kinds, for the scripts. Only on the open floor
        can the player walk."""
        room = Room()
        for x, cells in enumerate(first):
            room.put(0, x, 0, cells)
        for (layer, x, y), cells in self.seen.items():
            room.put(layer, x, y, cells, FREE if (x, y) in open_floor else study.BLOCKED)
        for (x, y), kind in self.glass.items():
            room.layouts[2][y * SIDE + x] = kind
        return room


class Furniture(Place):
    """The palace's, in the colours it has here."""

    def cells(self, layer, kind):
        return [one if one is None or one[1] != IRON_COLOURS else
                (one[0].replace(bytes((LAST_IRON,)), bytes((NEARLY_BLACK,))), *one[1:])
                for one in super().cells(layer, kind)]


BROWN_PLATES, PALE_PLATES = ((0x50, 0x51), (0x60, 0x61)), ((0x23, 0x33), (0x33, 0x23))


def places(pack):
    others = dict.fromkeys(range(8), IRON_COLOURS)
    return (Place(pack, FACTORY, OWN_COLOURS), Furniture(pack, PALACE, {**others, 1: FURNITURE_COLOURS}),
            Place(pack, INN, {**others, 6: STOVE_COLOURS}))


def workroom(pack):
    factory, palace, inn = places(pack)
    plan = Plan(factory, 4, 20, BROWN_PLATES)
    plan.piece(factory, WORKROOM_DOOR, FLOOR - 2, DOOR)
    plan.piece(inn, 5, 9, STOVE)
    plan.piece(palace, 10, 9, SHELF)
    plan.piece(palace, 12, 9, SHELF)
    plan.machine(factory, 17, 7, OPEN_TURBINE)
    plan.piece(palace, *BENCH_AT, BENCH)
    plan.piece(factory, 15, 6, HOOK)
    plan.piece(palace, 7, 7, LAMP)
    plan.piece(palace, 14, 7, LAMP)
    plan.piece(palace, 5, 14, BOOK)
    plan.piece(palace, 5, 16, BUCKET)
    plan.piece(palace, 6, 16, BUCKET)
    plan.piece(factory, 18, 13, CRATE)
    plan.piece(factory, 17, 16, CRATE)
    plan.piece(factory, 18, 15, CRATE)
    return plan.room()


def infusion_room(pack, open_floor=()):
    factory, palace, _ = places(pack)
    train = Place(pack, TRAIN, dict.fromkeys(range(8), SWITCH_COLOURS))
    plan = Plan(factory, 4, 20, PALE_PLATES)
    plan.platform(factory, 6, 12, 13, 4)
    plan.piece(factory, DOOR_AT, FLOOR - 2, DOOR)
    plan.piece(factory, 13, 6, PIPE)
    plan.machine(factory, 11, 7)
    plan.chamber(Place(pack, FACILITY, study.MACHINE_COLOURS))
    plan.piece(palace, 18, 13, DESK)
    plan.piece(palace, 16, 7, LAMP)
    for x, y in SWITCHES:
        plan.piece(train, x, y, SWITCH)
        plan.piece(train, x, y + 1, UNDER_SWITCH)
    x, y = SWITCHES[1]
    return plan.room(plan.seen[0, x, y], [(*one[:2], 0) for one in train.cells(1, int(SWITCH_THROWN[0][1:], 16))],
                     open_floor=open_floor)


def infusion_room_to_walk_in(pack):
    """The same, where the player finds his way about: between the machines, the chair with its tube, the desk, and the flasks
    on the floor (src/field/infusion.c)."""
    stands = {(x, y) for x in range(5, 11) for y in range(FLOOR, 15)} | {(x, FLOOR) for x in range(11, 14)} \
        | {(x, 13) for x in range(9, 17)} | {(18, 13), (19, 13)} | {(x, 17) for x in range(6, 9)}
    return infusion_room(pack, {(x, y) for x in range(5, 20) for y in range(FLOOR, FRONT)} - stands)


def throws(s, on, switches=SWITCHES[1:2]):
    """The switch in the middle, or others."""
    for one in switches:
        s.do(0x73, *one, 1, 1, THROWN_KIND if on else SWITCH_KIND)


def build(pack, record, put_together):
    """Adds what one of the two is made of. Returns its properties."""
    factory, palace, inn = places(pack)
    fourth = (SWITCH_COLOURS, Place(pack, TRAIN, {}), 5) if put_together is not workroom else (STOVE_COLOURS, inn, 6)
    palette = bytearray(factory.palette)
    for ours, place, theirs in ((FURNITURE_COLOURS, palace, 1), fourth):
        palette[ours * study.COLOURS:(ours + 1) * study.COLOURS] = \
            place.palette[theirs * study.COLOURS:(theirs + 1) * study.COLOURS]
    size, _ = pack.shape('map_property_records')
    song = pack.data('map_property_records')[FACTORY * size + study.SONG]
    return furnished(pack, record, put_together(pack), palette, song)
