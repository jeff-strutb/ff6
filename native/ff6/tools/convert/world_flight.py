"""world_flight.py: tables of flying and riding over the world map (src/data/world_flight_tables.h)."""
import struct


def signed(byte):
    return byte - 256 if byte >= 128 else byte


def pictures(rom, pack):
    """Each picture is a count, then for each part its place across and down and the two bytes of a sprite."""
    places = rom.u16(rom.ver(0xEE573E, 0xEE5738), 108)
    data = rom.bytes(rom.ver(0xEE5816, 0xEE5810), 5078)
    shapes, parts = [], []
    for place in places:
        count = data[place]
        shapes.append((len(parts), count))
        for part in range(count):
            x, y, sprite = struct.unpack_from('<BBH', data, place + 1 + part * 4)
            parts.append((signed(x), signed(y), sprite & 0x1FF, sprite >> 9 & 7, sprite >> 12 & 3,
                          sprite >> 14 & 1, sprite >> 15))
    pack.records('world_picture_shapes', 'HH', shapes)
    pack.records('world_picture_parts', 'bbHBBBB', parts)


def airship(rom, pack):
    # The table has a row for flying straight on, one for turning right and one for turning left, from 1, 5 and 9 on;
    # in each are level flight, climbing and sinking.
    attitudes = rom.u8(rom.ver(0xEE4566, 0xEE4560), 12)
    pack.raw('world_airship_attitudes',
             [attitudes[turning + climbing] for turning in (5, 1, 9) for climbing in (2, 0, 1)], 3)

    # Rows of six that lie one after the other, the last stage of one being the rest of the next.
    spray = rom.u8(rom.ver(0xEE5196, 0xEE5190), 43)
    pack.raw('world_spray_pictures', [spray[height * 6 + stage] for height in range(7) for stage in range(7)], 7)
    pack.numbers('beam_puff_pictures', 'u8', rom.u8(rom.ver(0xEE51A8, 0xEE51A2), 7))
    pack.numbers('lone_flyer_pictures', 'u8', rom.u8(rom.ver(0xEE5350, 0xEE534A), 4))
    pack.numbers('world_flier_colours', 'u16', rom.u16(rom.u24(0xEEB23C)[0], 16))

    pack.numbers('pad_cross_degrees', 'u16', rom.u16(rom.ver(0xEE6D2F, 0xEE6D29), 11))

    steps = rom.ver(0xEE98F1, 0xEE98E8)
    pack.records('boarding_view_steps', 'HHBBBx',
                 [rom.u16(steps + row * 7, 2) + rom.u8(steps + row * 7 + 4, 3) for row in range(32)])
    clouds = rom.ver(0xEE8066, 0xEE8060)
    pack.records('world_dust_clouds_start', '6B', [rom.u8(clouds + cloud * 6, 6) for cloud in range(6)])


def chance(rom, pack):
    """The start of another bank of data, which the shaken flight takes for chance: a byte for each second frame."""
    pack.numbers('flight_shakes', 's8', [min(byte & 3, 2) - 1 for byte in rom.u8(0xE00000, 2 * 271)[::2]])


def build(rom, pack):
    # 256 for each of the two worlds, already as GROUND_ bits.
    pack.raw('world_tile_kinds', rom.bytes(rom.ver(0xEE9B14, 0xEE9B0B), 1024), 512)
    pictures(rom, pack)
    airship(rom, pack)
    chance(rom, pack)
    # The sine of 0 to 90 degrees, and the cosine of a half turn, which goes on from it.
    pack.numbers('world_sine_table', 'u8', rom.u8(0xEFFEF1, 271))
    # Counted from the start of the event script.
    pack.records('world_flight_scripts', '4I',
                 [[rom.u24(place)[0] for place in (0xEEB269, 0xEEB26C, 0xEEB278, 0xEEB27B)]])
