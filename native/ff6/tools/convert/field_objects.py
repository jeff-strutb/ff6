"""field_objects.py: the map objects' pictures and movement, and what the characters' levels bring."""
from convert.left_out import first_gear
from convert.pictures import tiles

PICTURES = 0xD50000             # of people and things, set after set, then the tiles all maps share
PICTURES_END = 0xD84C00
TILE_BYTES = 32
PICTURE_SETS = 165
POSES = 64                      # each also mirrored
MIRRORED = 0x40                 # in a half's attributes
START_BYTES = 22

PIECE = 'H4B'                   # VehiclePiece


def piece(word):
    """A 16 by 16 piece from the cartridge's sprite word: tile, palette, priority, flipped across, flipped down."""
    return word & 0x1FF, word >> 9 & 7, word >> 12 & 3, word >> 14 & 1, word >> 15


def quarters(rom, upper_left, upper_right, lower_left, lower_right, count):
    """The four quarters of a vehicle, each from a table of its own, as the values of VehicleQuarters."""
    tables = [rom.u16(place, count) for place in (upper_left, upper_right, lower_left, lower_right)]
    return [sum((piece(table[i]) for table in tables), ()) for i in range(count)]


def chocobo_steps(rom, sway_x, sway_y, bob, sway, upper, lower):
    pieces = [rom.u16(place, 4) for place in (sway, upper, lower)]
    figures = [rom.s16(place, 4) for place in (sway_x, sway_y, bob)]
    return [tuple(table[i] for table in figures) + sum((piece(table[i]) for table in pieces), ()) for i in range(4)]


def build_pictures(rom, pack):
    pack.raw('object_tiles', tiles(rom.bytes(PICTURES, PICTURES_END - PICTURES), 4), 64)
    low = rom.u16(rom.ver(0xC0D0F2, 0xC0D024), PICTURE_SETS)
    bank = rom.u16(rom.ver(0xC0D23C, 0xC0D16E), PICTURE_SETS)       # the high byte is the length of a tile
    pack.numbers('object_picture_sets', 'u16',
                 [((b & 0xFF) << 16 | a) - PICTURES >> 5 for a, b in zip(low, bank)])

    upper = rom.u8(rom.ver(0xC0CD3A, 0xC0CC6C), POSES * 2)
    lower = rom.u8(rom.ver(0xC0CDBA, 0xC0CCEC), POSES * 2)
    offsets = rom.u16(rom.ver(0xC0CE3A, 0xC0CD6C), POSES * 6)
    rows = []
    for pose in range(POSES * 2):
        first = pose % POSES * 6
        rows.append([offset // TILE_BYTES for offset in offsets[first:first + 6]]
                    + [int(upper[pose] & MIRRORED != 0), int(lower[pose] & MIRRORED != 0)])
    pack.records('poses', '6H2B', rows)

    pack.raw('walk_pictures', rom.bytes(0xC0581D, 16), 4)
    pack.raw('vehicle_pictures', rom.bytes(0xC0580D, 16), 4)
    pack.numbers('standing_pictures', 'u8', rom.u8(0xC0582D, 4))
    pack.numbers('clock_pictures', 'u8', rom.u8(0xC05831, 8))
    pack.numbers('portrait_tile_order', 'u8', rom.u8(0xC051DA, 25))


def build_vehicles(rom, pack):
    armor = quarters(rom, 0xC05EB6, 0xC05ED6, 0xC05EF6, 0xC05F16, 16)
    pack.records('armor_pictures', PIECE * 16, [sum(armor[facing * 4:facing * 4 + 4], ()) for facing in range(4)])
    for name, places in (
            ('raft_pictures', (0xC0609A, 0xC060A2, 0xC060AA, 0xC060B2)),
            ('chocobo_right_pictures', (0xC063D5, 0xC063CD, 0xC063E5, 0xC063DD)),
            ('chocobo_left_pictures', (0xC064CD, 0xC064D5, 0xC064DD, 0xC064E5))):
        pack.records(name, PIECE * 4, quarters(rom, *places, 4))
    pack.numbers('chocobo_side_bob', 's8', rom.s16(0xC063C5, 4))
    for name, places in (
            ('chocobo_behind_steps', (0xC061E0, 0xC061E8, 0xC061F0, 0xC061F8, 0xC06208, 0xC06210)),
            ('chocobo_front_steps', (0xC062B9, 0xC062C1, 0xC062C9, 0xC062D1, 0xC062E1, 0xC062E9))):
        pack.records(name, '3bx' + PIECE * 3, chocobo_steps(rom, *places))


def build_movement(rom, pack):
    share_x, left = rom.u16(0xC07ED4, 16), rom.u16(0xC07EF4, 16)
    share_y, up = rom.u16(0xC07F14, 16), rom.u16(0xC07F34, 16)
    facing = rom.u8(0xC07F54, 16)
    pack.records('direction_moves', '2bB',
                 [(-share_x[i] if left[i] else share_x[i], -share_y[i] if up[i] else share_y[i], facing[i])
                  for i in range(16)])
    pack.numbers('object_speed_factors', 'u8', rom.u8(0xC07ECA, 10))
    pack.raw('jump_curves', rom.bytes(0xC059AD, 128), 64)


def build_characters(rom, pack):
    changes = rom.s8(rom.ver(0xC0A228, 0xC0A15D), 4)
    rows = []
    for number in range(64):
        start = first_gear(rom.u8(0xED7CA0 + number * START_BYTES, START_BYTES))
        rows.append(start[:21] + [start[21] & 3, start[21] >> 4 & 1, changes[start[21] >> 2 & 3]])
    pack.records('character_starts', '23Bb', rows)
    pack.raw('character_names', rom.bytes(0xC478C0, 384), 6)
    pack.numbers('level_hp_gains', 'u8', rom.u8(0xE6F4A0, 98))
    pack.numbers('level_mp_gains', 'u8', rom.u8(0xE6F502, 98))
    pack.numbers('sword_skill_levels', 'u8', rom.u8(0xE6F490, 8))
    pack.numbers('blitz_levels', 'u8', rom.u8(0xE6F498, 8))
    pack.raw('celes_spell_levels', rom.bytes(0xECE3E0, 32), 2)


def build(rom, pack):
    build_pictures(rom, pack)
    build_vehicles(rom, pack)
    build_movement(rom, pack)
    build_characters(rom, pack)
