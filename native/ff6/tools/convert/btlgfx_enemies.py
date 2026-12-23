"""btlgfx_enemies.py: the enemies' pictures, the battle's backgrounds and scenes (src/data/btlgfx_enemies_tables.h)."""
from .pictures import cells, tiles

DOTS = 64                       # a decoded tile
PICTURES, SIDE = 416, 16
ENEMY_PICTURE = 'IHBB16H'       # an entry's form
FOOT_OFFSETS = 384
LAYOUTS, MONSTERS = 13, 6
STAGES = 24
ATTACK_BYTES = 14               # an attack's record: the tables name one by its place
WAYS, EFFECTS = 18, 14
SOUND_ONLY = 9                  # the effect that is a sound and has no script
BACKGROUNDS, TILE_SETS_PACKED_FROM = 56, 0xE7
NOTHING = 0xFF
ENEMYS_BACKGROUND = 50
SCENES, LOOKS = 33, 24

# SceneStepKind
(SCENE_END, SCENE_MESSAGE, SCENE_DIALOGUE, SCENE_OPEN_DIALOGUE, SCENE_CLOSE_DIALOGUE, SCENE_READY, SCENE_PLAY,
 SCENE_MEMBER_ANIMATION, SCENE_ENEMY_ANIMATION, SCENE_PARTY_ANIMATION, SCENE_ATTACK, SCENE_SHOW_CHARACTER,
 SCENE_LIST_CHARACTER) = range(13)
# MotionOn, by the number of a script's command
MOTION_NONE, MOTIONS = 0, {3: 1, 4: 2, 5: 3}


# ---- the enemies' pictures ----

def shape_rows(rom, number, large):
    """A shape's sixteen rows, a bit for each tile, bit 0 the leftmost."""
    if large:
        data = rom.bytes(0xD20000 + rom.u16(0xD2A822)[0] + number * 32, 32)
        rows = [data[n] << 8 | data[n + 1] for n in range(0, 32, 2)]
    else:
        data = rom.bytes(0xD20000 + rom.u16(0xD2A820)[0] + number * 8, 8)
        rows = [value << 8 for value in data] + [0] * 8
    return [int(format(row, '016b')[::-1], 2) for row in rows]


def picture(rom, number, entries=0xD27000, apart=None):
    """One picture's entry taken apart: its tiles, colours, size and rows. `apart` has the places of tiles that lie
    elsewhere than the others, by the entry's number for them."""
    first, high, low, shape = [rom.u16(entries + number * 5)[0], *rom.u8(entries + number * 5 + 2, 3)]
    rows = shape_rows(rom, (high & 0x40) << 2 | shape, high & 0x80)
    height = rows.index(0) if 0 in rows else SIDE
    used = 0
    for row in rows[:height]:
        used |= row
    count = sum(bin(row).count('1') for row in rows[:height])
    planes = 3 if first & 0x8000 else 4
    place = (apart or {}).get(first & 0x7FFF, 0xE97000 + (first & 0x7FFF) * 8)
    art = tiles(rom.bytes(place, count * planes * 8), planes)
    return art, (high << 8 | low) & 0x3FF, used.bit_length(), height, rows


def enemy_pictures(rom, pack):
    """All pictures. Those with the same tiles share them."""
    records, art, places = [], [], {}
    for number in range(PICTURES):
        own, colours, width, height, rows = picture(rom, number)
        if own not in places:
            places[own] = sum(map(len, art)) // DOTS
            art.append(own)
        records.append((places[own], colours, width, height, *rows))
    pack.records('enemy_pictures', ENEMY_PICTURE, records)
    pack.raw('enemy_picture_tiles', b''.join(art), DOTS)


def enemy_rooms(rom):
    """Each layout's six rooms: where in the 16 by 16 tiles, how large, and which blocks of 4 by 4 are shown."""
    places = rom.u16(rom.ver(0xC2D01A, 0xC2CFBC), LAYOUTS)
    streams = rom.u16(rom.ver(0xC2C4A4, 0xC2C446), LAYOUTS * MONSTERS)
    out = []
    for layout in range(LAYOUTS):
        row = []
        for enemy in range(MONSTERS):
            entry = 0xC20000 | places[layout] + enemy * 4
            offset, (width, height) = rom.u16(entry)[0], rom.u8(entry + 2, 2)
            at, blocks = 0xC20000 | streams[layout * MONSTERS + enemy] + 2, 0
            while not rom.u8(at)[0] & 0x80:
                blocks |= 1 << rom.u8(at)[0]
                at += 1
            row += [offset // 32 % SIDE, offset // 32 // SIDE, width, height, blocks]
        out.append(row)
    return out


def crumble_patterns(rom):
    """The bits of a dot's number that go in each step, as tiles. Of a line's two masks one is for bits 0 and 2 of its
    dots and the other for 1 and 3; what is not set in it goes. Each step begins a line further into the masks."""
    masks = rom.bytes(0xC2A8D2, (STAGES - 1) * 2 + 16)
    out = bytearray()
    for stage in range(STAGES):
        for line in range(8):
            even, odd = masks[(stage + line) * 2:(stage + line) * 2 + 2]
            out += bytes((0 if even >> dot & 1 else 5) | (0 if odd >> dot & 1 else 10) for dot in range(7, -1, -1))
    return bytes(out)


# ---- how they come and go ----

def motion(rom, place):
    """The values of an EnemyMotion. A script is an animation between making ready and playing, or nothing at all."""
    script = rom.u8(0xC20000 | place, 6)
    if script[0] >= 0xFE:
        return (MOTION_NONE, script[0] == 0xFE, 0)
    ready, on, low, high, play, end = script
    if (ready, play) != (0, 1) or end < 0xFE or (low | high << 8) % ATTACK_BYTES:
        raise ValueError('enemies move by a script of another kind at C2%04X' % place)
    return (MOTIONS[on], end == 0xFE, (low | high << 8) // ATTACK_BYTES)


# ---- backgrounds ----

def tile_set(rom, number):
    place = rom.u24(0xE71650 + number * 3)[0]
    return rom.unpack(place) if place >> 16 >= TILE_SETS_PACKED_FROM else rom.bytes(place, 0x2000)


def background_map(rom, number):
    words = rom.unpack(0xE70000 | rom.u16(0xE71848 + number * 2)[0])
    return [words[n] | words[n + 1] << 8 for n in range(0, 0x800, 2)]


def backgrounds(rom, pack):
    records = [rom.u8(0xE70000 + n * 6, 6) for n in range(BACKGROUNDS)]
    art, places, total = [], {}, 0
    for record in records:
        for number in record[:3]:
            count = 256 if number & 0x80 else 128
            if number != NOTHING and places.get(number & 0x7F, (0, 0))[1] < count:
                places[number & 0x7F] = (total, count)
                art.append(tiles(tile_set(rom, number & 0x7F), 4)[:count * DOTS].ljust(count * DOTS, b'\0'))
                total += count

    def one_set(number):
        """Where a set is and how many tiles of it are loaded; what is not in it is empty."""
        return (0, 0) if number == NOTHING else (places[number & 0x7F][0], 256 if number & 0x80 else 128)

    pack.records('battle_backgrounds', '6H4B',
                 [(*one_set(r[0]), *one_set(r[1]), *one_set(r[2]), r[3], r[4], r[5] & 0x7F, r[5] >> 7)
                  for r in records])
    pack.raw('background_tiles', b''.join(art), DOTS)
    maps = max(number for r in records for number in r[3:5]) + 1
    pack.raw('background_maps', b''.join(cells(background_map(rom, n)) for n in range(maps)), 32 * 32 * 6)
    sets = max(r[5] & 0x7F for r in records) + 1
    pack.raw('background_colours', rom.bytes(0xE70150, sets * 96), 96)
    pack.raw('animation_background_colours', rom.bytes(rom.ver(0xC2E288, 0xC2E24A), 2 * 96), 96)


def background_enemy(rom):
    """The enemy that is drawn with a background's tiles, in the order in which its map names them."""
    record = rom.u8(0xE70000 + ENEMYS_BACKGROUND * 6, 6)
    first, third = tile_set(rom, record[0] & 0x7F), tile_set(rom, record[2] & 0x7F)
    data = b''
    for word in background_map(rom, record[3])[:SIDE * SIDE]:
        tile = word & 0x1FF
        at = (tile & 0xFF) - 0x80 if tile >= 0x100 else tile
        data += (third if tile >= 0x100 else first)[at * 32:at * 32 + 32]
    return tiles(data, 4)


# ---- scenes ----

def scene(rom, place, attacks, looks):
    """A scene's steps, each the values of a SceneStep: kind, group, who, goes, aim, number."""
    steps = []
    while True:
        code, *rest = rom.u8(0xD00000 | place, 4)
        word = rest[1] | rest[2] << 8
        if code == NOTHING:
            steps.append((SCENE_END, 0, 0, 0, 0, 0))
            return steps
        length = 1
        if code in (0, 1):
            steps.append((SCENE_MESSAGE + code, 0, 0, 0, 0, rest[0]))
            length = 2
        elif 3 <= code <= 6:
            steps.append((SCENE_MEMBER_ANIMATION, code - 3, rest[0], 0, 0, word))
            length = 4
        elif 7 <= code <= 12:
            steps.append((SCENE_ENEMY_ANIMATION, code - 3, rest[0], 0, 0, word))
            length = 4
        elif code == 13:
            steps.append((SCENE_ATTACK, 0, rest[1], 0, rest[2], attacks[rest[0]]))
            length = 4
        elif code in (14, 15, 16, 17):
            kind = {14: SCENE_READY, 15: SCENE_PLAY, 16: SCENE_CLOSE_DIALOGUE, 17: SCENE_OPEN_DIALOGUE}[code]
            steps.append((kind, 0, 0, 0, 0, 0))
        elif code == 18:
            scripts = tuple(rom.u16(0xD00000 | place + 1, LOOKS))
            if scripts not in looks:
                looks.append(scripts)
            steps.append((SCENE_PARTY_ANIMATION, 0, 0, 0, 0, looks.index(scripts)))
            length = 1 + 2 * LOOKS
        elif code in (19, 20):
            kind = SCENE_SHOW_CHARACTER if code == 19 else SCENE_LIST_CHARACTER
            steps.append((kind, 0, rest[0] & 0x7F, rest[0] >> 7, 0, 0))
            length = 2
        elif code != 2:
            raise ValueError('a scene has the command %d at D0%04X' % (code, place))
        place += length


def scenes(rom, pack):
    attacks = [place // ATTACK_BYTES for place in rom.u16(rom.ver(0xC1FE0C, 0xC1FDA7), 20)]
    starts, steps, looks = [], [], []
    for place in rom.u16(0xD09800, SCENES):
        starts.append(len(steps))
        steps += scene(rom, place, attacks, looks)
    pack.numbers('battle_scenes', 'u16', starts)
    pack.records('scene_steps', '5BxH', steps)
    pack.records('scene_party_scripts', '%dH' % LOOKS, looks)


def build(rom, pack):
    ver = rom.ver

    enemy_pictures(rom, pack)
    pack.numbers('monster_foot_offsets', 'u8', rom.u8(0xCF3600, FOOT_OFFSETS))
    pack.raw('background_enemy_tiles', background_enemy(rom), DOTS)
    pack.numbers('fallen_enemy_colours', 'u16', rom.u16(ver(0xC2B05D, 0xC2AFFD), 16))
    pack.records('enemy_rooms', '4BH' * MONSTERS, enemy_rooms(rom))
    pack.raw('crumble_patterns', crumble_patterns(rom), DOTS)
    pack.numbers('crumble_tremble', 'u8', rom.u16(ver(0xC2B13E, 0xC2B0DE), 8))

    pack.records('enemies_leave', '2BH', [motion(rom, at) for at in rom.u16(ver(0xC2E4EB, 0xC2E4AD), WAYS)])
    pack.records('enemies_come', '2BH', [motion(rom, at) for at in rom.u16(ver(0xC2E50F, 0xC2E4D1), WAYS)])
    pack.records('enemy_effects', '2BH', [(0, 0, 0) if n == SOUND_ONLY else motion(rom, at)
                                          for n, at in enumerate(rom.u16(ver(0xC2E5D3, 0xC2E595), EFFECTS))])
    pack.numbers('flicker_waits_old', 'u8', rom.u8(ver(0xC2E84C, 0xC2E80E), 32))
    pack.numbers('flicker_waits_new', 'u8', rom.u8(ver(0xC2E86C, 0xC2E82E), 32))

    backgrounds(rom, pack)
    scenes(rom, pack)
