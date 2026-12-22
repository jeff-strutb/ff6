"""btlgfx_party.py: where the figures of a battle stand and how the party looks (src/data/btlgfx_party_tables.h)."""
from .pictures import tiles

FORMATIONS, FORMATION_BYTES = 576, 15
PARTY_BATTLES, PARTY_BATTLE_BYTES, GUEST_BYTES = 24, 24, 5
NOTHING = 0xFF
TILE = 32                       # bytes of a tile of 16 colours
DOTS = 64                       # and decoded
LOOKS, LOOK_TILES, POSE_TILES = 24, 256, 8
NO_TILE = 0xFFFF
SHARED_TILES = 256


def formation(record):
    """The values of a BattleFormation. The marks are the first byte's low half and the second one's top two bits."""
    marks = (record[0] << 2 | record[1] >> 6) & 0x3F
    places = [value for place in record[8:14] for value in ((place & 0xF0) >> 1, (place & 0x0F) << 3)]
    return (record[0] >> 4, record[1] & 0x3F, marks, *places)


def guest(entry):
    """The values of a PartyGuest: the character with two marks, picture, script, half the place across from 0x80."""
    who, picture, script, across, down = entry
    place = (1, across * 2 + 0x80, down * 2) if across != NOTHING else (0, 0, 0)
    if who == NOTHING:
        return (NOTHING, 0, 0, picture, script, *place)
    return (who & 0x3F, who >> 7, who >> 6 & 1, picture, script, *place)


def party_battle(record):
    """The values of a PartyBattle."""
    guests = [guest(record[4 + n * GUEST_BYTES:9 + n * GUEST_BYTES]) for n in range(4)]
    return (record[0] >> 7, record[0] & 1, *record[1:4], *[value for one in guests for value in one])


def part(entry):
    """The values of a SpritePart: across and down, and a sprite's tile, colours and mirroring."""
    x, y, tile, look = entry

    def signed(value):
        return value - 256 if value & 0x80 else value

    return (signed(x), signed(y), tile | (look & 1) << 8, look >> 1 & 7, look >> 6 & 1, look >> 7)


def parts(rom, place, count):
    data = rom.bytes(place, count * 4)
    return [part(data[n * 4:n * 4 + 4]) for n in range(count)]


def mirrored(picture):
    """Decoded tiles with the dots of each turned from left to right."""
    return b''.join(picture[row:row + 8][::-1] for row in range(0, len(picture), 8))


def looks(rom):
    """All poses of all looks, eight tiles to a pose. Where it has none there is an empty one.
    The lower two tiles of two poses are turned round, dots and all."""
    offsets = rom.u16(rom.ver(0xC2C745, 0xC2C6E7), LOOK_TILES)
    out = []
    for place in rom.u24(rom.ver(0xC2CE43, 0xC2CDE5), LOOKS):
        look = [bytes(DOTS) if at == NO_TILE else tiles(rom.bytes(place + at, TILE), 4) for at in offsets]
        for pose in (3, 16):
            for tile in (6, 7):
                look[pose * POSE_TILES + tile] = mirrored(look[pose * POSE_TILES + tile])
        out += look
    return b''.join(out)


def shared_tiles(rom):
    """The block of tiles every battle has."""
    return tiles(rom.unpack(0xD2E000)[:SHARED_TILES * TILE], 4)


def armour(rom):
    """The five pictures of the armour, four tiles by four, whose rows lie apart in the cartridge."""
    pictures = b''
    places = rom.u16(rom.ver(0xC2CF5F, 0xC2CF01), 10)
    for at, bank in zip(places[::2], places[1::2]):
        for row in (0, 0x200, 0x80, 0x280):
            pictures += tiles(rom.bytes((bank & 0xFF) << 16 | at + row, 4 * TILE), 4)
    return pictures


def blitzes(rom):
    """The eight Blitzes, twelve bytes each: ten presses, one byte of no use, and twice how many they are."""
    records = [rom.u8(0xC47A40 + 12 * n, 12) for n in range(8)]
    return [(*record[:10], record[11] // 2) for record in records]


def build(rom, pack):
    ver = rom.ver

    # who stands where
    pack.records('battle_formations', '15B',
                 [formation(rom.bytes(0xCF6200 + n * FORMATION_BYTES, FORMATION_BYTES)) for n in range(FORMATIONS)])
    pack.records('party_battles', '5Bx' + '6B2H' * 4,
                 [party_battle(rom.bytes(ver(0xD0FD00, 0xD0F800) + n * PARTY_BATTLE_BYTES, PARTY_BATTLE_BYTES))
                  for n in range(PARTY_BATTLES)])
    pack.raw('member_lines', rom.bytes(ver(0xC2CF03, 0xC2CEA5), 5 * 4), 4)
    mirrorings = rom.u8(ver(0xC2E43E, 0xC2E400), 4 * 4)
    pack.raw('member_mirrored', bytes(value >> 6 & 1 for value in mirrorings), 4)
    pack.raw('member_faces_right', rom.bytes(ver(0xC2E44E, 0xC2E410), 4 * 4), 4)
    pack.records('member_ground_places', '4h', rows(rom.s16(ver(0xC2CF17, 0xC2CEB9), 4 * 4), 4))
    pack.records('back_row_steps', '4h', rows(rom.s16(ver(0xC2CEE3, 0xC2CE85), 4 * 4), 4))
    pack.raw('opening_scene_first', bytes(value != 0 for value in rom.u8(ver(0xC11420, 0xC113F8), 16)))
    pack.numbers('battle_songs', 'u8', rom.u8(ver(0xC2BF3B, 0xC2BEDD), 8))
    pack.numbers('shake_steps', 's8', rom.s8(ver(0xC10D4B, 0xC10D2E), 17))

    # the members' pictures
    pack.raw('look_poses', looks(rom), 32 * POSE_TILES * DOTS)
    pack.numbers('look_colour_set', 'u8', rom.u8(ver(0xC2CE2B, 0xC2CDCD), LOOKS))
    pack.raw('member_pose_rows', rom.bytes(ver(0xC2C6A9, 0xC2C64B), 39 * 4), 4)
    pack.records('member_layouts', 'bbH3Bx' * 4, joined(parts(rom, ver(0xC2CEA3, 0xC2CE45), 16), 4))
    pack.records('sign_parts', 'bbH3Bx' * 7, joined(parts(rom, ver(0xC2E3DA, 0xC2E39C), 14), 7))
    pack.numbers('sign_mirror_shift', 'u16', rom.u16(ver(0xC2E3CA, 0xC2E38C), 8))
    pack.numbers('float_heights', 's8', rom.s8(ver(0xC2E3A2, 0xC2E364), 8))
    pack.raw('shared_battle_tiles', shared_tiles(rom), DOTS)

    # the armour
    pack.raw('armour_pictures', armour(rom), 16 * DOTS)
    pack.raw('armour_steps', rom.bytes(ver(0xC2CF73, 0xC2CF15), 4 * 4), 4)
    pack.records('armour_sprites', 'bbH3Bx', parts(rom, ver(0xC2CF83, 0xC2CF25), 4))

    # colours
    pack.records('party_shared_colours', '4H', rows(rom.u16(ver(0xC2C689, 0xC2C62B), 4 * 4), 4))
    pack.numbers('spare_palette_colours', 'u16', rom.u16(ver(0xC2CFD4, 0xC2CF76), 12))
    pack.numbers('petrify_colours', 'u16', rom.u16(ver(0xC2CFEC, 0xC2CF8E), 11))
    pack.numbers('freeze_colours', 'u16', rom.u16(ver(0xC2D004, 0xC2CFA6), 11))
    pack.records('status_skin_colours', '2H', rows(rom.u16(ver(0xC2E3AE, 0xC2E370), 3 * 2), 2))
    pack.numbers('glow_colours', 'u16', rom.u16(ver(0xC2E3BA, 0xC2E37C), 8))
    pack.numbers('glow_member_step', 'u8', rom.u8(ver(0xC2E3AA, 0xC2E36C), 4))

    # the Blitzes
    pack.records('blitzes', '11B', blitzes(rom))
    pack.numbers('blitz_buttons', 'u16', rom.u16(ver(0xC16F67, 0xC16F0B), 15))


def rows(values, count):
    return [tuple(values[n:n + count]) for n in range(0, len(values), count)]


def joined(records, count):
    """So many records in one."""
    return [sum(records[n:n + count], ()) for n in range(0, len(records), count)]
