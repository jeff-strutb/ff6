"""bonus_animations.py: the bonus content's battle animations (bonus.py): their pictures, frames and scripts, and what a
summoned one shows on layer 1 behind itself."""
import struct

from . import advance, btlgfx_anim_player as anim

DOTS = 64                               # bytes of a decoded tile

# the first new ones, and how many there are then of everything
NEW_PICTURES, PICTURES = 650, 675
NEW_FRAMES, FRAMES = 2948, 3025
OLD_RECORDS, RECORDS = anim.RECORDS, 417
OLD_WEAPONS, WEAPONS = anim.WEAPONS, 108

HEADERS, FRAME_PLACES, FRAME_PARTS = 0x63E81B, 0x67EED2, 0x670000
LAST_FRAME_PARTS = 16 * 6                       # nothing says where the last one ends
LISTS, ART, LISTS_4, ART_4 = 0x750000, 0x650858, 0x64C244, 0x640F04     # lists of tiles: of 8 colours and of 4
SPELL_RECORDS, SUMMON_RECORDS, RECORD_BYTES = 0x98D4A, 0x9A37F, 15      # animation records: three, and eight
WEAPON_RECORDS = 0xBF7B8
OWN_EFFECT, NO_EFFECT = 0x80, 0x0D              # screen effects of the summoned ones' own; here they go by the pictures

# The scripts: a stretch with the new ones, and two that they call. A place in them is written after these commands.
SCRIPTS = 0x620000
SCRIPT_PLACES = 0x6207B2
STRETCHES = ((0x33EA, 0x4143), (0x7135, 0x719B))
JUMP_BY_BLOW, MORE = 0xC5, 0x80
ONE_PLACE, SOME_PLACES = (0xFA, 0xBF), (0x2D, 0x32, 0x9B)       # the second behind 0x80
# The command that jumps by the blow of an attack has the number of its last place behind it there. Here it is the
# original's, which has none, and the new scripts have one of their own with that number in it.
BLOW_COMMANDS = 0xA0
# There layer 3 is mixed with what is under it; here with it, from the sub screen.
WATERFALL_THERE, WATERFALL = bytes.fromhex('D40204 12808D67'), bytes.fromhex('D40212 04803E13')

# in the order of SummonTiles: sheets for sprites, and pictures of layer 1 that are records like the enemies' ones
SHEETS, SHEET_TILES = (0x6F9866, 0x6FB8A6, 0x6FC8C6), 128
BACKS, BACK_TILES, BACK_SIDE = (415, 76, 417, 418, 419, 416), 192, 16
WATERFALL_SHEET, WATERFALL_COLOURS = 0x6FA886, 0x6FB886
SHEET_COLOURS = (0x6FD8C6, 0x6FC8A6, 0x6FA866)  # of the sprites, in the order of SummonColours
TILE_BLOCKS, COLOUR_SETS = 10, 11

ROOM = {
    'anim_scripts': anim.SCRIPT_BYTES + sum(end - start for start, end in STRETCHES), 'animation_records': RECORDS,
    'weapon_animations': WEAPONS, 'anim_pictures': PICTURES,
}


def turned(tile, across, down):
    rows = [tile[at:at + 8] for at in range(0, DOTS, 8)]
    if across:
        rows = [row[::-1] for row in rows]
    return b''.join(rows[::-1] if down else rows)


def empty(pack):
    pack.blocks('summon_tiles', [b''] * TILE_BLOCKS)
    pack.raw('summon_colours', bytes(32 * COLOUR_SETS), 32)


def pictures(pack, us):
    """The new pictures: lists of tiles behind the others. Gives back their AnimPictures."""
    first_tile = len(pack.data('anim_tiles')) // DOTS
    first_use = len(pack.data('anim_tile_list')) // 4
    numbers, art, uses, starts = {}, [], [], {}

    def start(number, four_colours):
        """Where in the uses a list begins."""
        base, tiles = (LISTS_4, ART_4) if four_colours else (LISTS, ART)
        place = base + number * anim.LIST_BYTES
        if place not in starts:
            starts[place] = len(uses)
            for word in us.u16(place, anim.LONGEST_LIST):
                tile = tiles + (word & 0x3FFF) * 32
                if tile not in numbers:
                    numbers[tile] = len(art)
                    art.append(advance.dots(us.bytes(tile, 32)))
                uses.append((first_tile + numbers[tile], word >> 14 & 1, word >> 15))
        return first_use + starts[place]

    records = [anim.animation_record(data) for data in record_data(us)]
    on_layer_3 = {record[2] for record in records}
    scripts = us.u16(SCRIPT_PLACES, PICTURES)
    rows = []
    for n in range(NEW_PICTURES, PICTURES):
        head, low, first, width, height = struct.unpack('<BBH2B', us.bytes(HEADERS + n * 6, 6))
        number = low | (head >> 6 & 1) << 8
        rows.append((start(number, head >> 7), start(number, True) if n in on_layer_3 else 0,
                     moved_script(scripts[n]), first, head & 0x3F, width, height))
    pack.add('anim_tile_list', b''.join(struct.pack('<H2B', *use) for use in uses))
    pack.add('anim_tiles', b''.join(art))
    return rows


# ---- the scripts ----

def moved_script(place):
    """Where a script or a part of one is behind the original's; None for none of the new."""
    at = anim.SCRIPT_BYTES
    for start, end in STRETCHES:
        if start <= place < end:
            return at + place - start
        at += end - start
    return None


def scripts(us):
    out = b''
    for start, end in STRETCHES:
        script = bytearray(us.bytes(SCRIPTS + start, end - start))

        def move(at):
            """Changes a place written there, if it is one of the new scripts'."""
            to = moved_script(int.from_bytes(script[at:at + 2], 'little'))
            if to is not None:
                script[at:at + 2] = to.to_bytes(2, 'little')
            return to is not None

        at = 0
        while at < len(script) - 2:
            command, second = script[at], script[at + 1]
            if command in ONE_PLACE and move(at + 1):
                at += 3
            elif command == MORE and second in SOME_PLACES:
                at += 2
                while move(at):
                    at += 2
            elif command == JUMP_BY_BLOW and all(
                    moved_script(int.from_bytes(script[at + 2 + 2 * n:at + 4 + 2 * n], 'little')) is not None
                    for n in range(second + 1)):
                script[at:at + 2] = MORE, BLOW_COMMANDS + second
                at += 2
                for _ in range(second + 1):
                    move(at)
                    at += 2
            else:
                at += 1
        out += script
    if out.count(WATERFALL_THERE) != 1:
        raise ValueError('the waterfall is not where it was')
    return out.replace(WATERFALL_THERE, WATERFALL)


# ---- the summoned ones' own ----

def back(picture):
    """A picture on layer 1: its tiles in rows of sixteen, each where it is seen."""
    art, _, _, _, rows = picture
    out, taken = bytearray(BACK_TILES * DOTS), 0
    for row, filled in enumerate(rows):
        for column in range(BACK_SIDE):
            if filled >> column & 1:
                at = (row * BACK_SIDE + column) * DOTS
                out[at:at + DOTS] = art[taken:taken + DOTS]
                taken += DOTS
    return bytes(out[:BACK_TILES * DOTS])


def parts_of(colour):
    return colour & 31, colour >> 5 & 31, colour >> 10 & 31


def in_four_colours(dots, colours):
    """Dots of up to sixteen colours in three and none: the colours from the darkest to the lightest are cut into three
    groups, where the dots change the least, and each group gets its middle colour."""
    counts = [dots.count(value) for value in range(16)]

    def brightness(value):
        red, green, blue = parts_of(colours[value])
        return 3 * red + 6 * green + blue

    used = sorted((value for value in range(1, 16) if counts[value]), key=brightness)

    def middle(group):
        """The group's colour, and how far its dots are from it."""
        count = sum(counts[value] for value in group)
        mean = [(sum(counts[value] * parts_of(colours[value])[n] for value in group) + count // 2) // count
                for n in range(3)]
        far = sum(counts[value] * sum((a - b) ** 2 for a, b in zip(parts_of(colours[value]), mean)) for value in group)
        return mean[0] | mean[1] << 5 | mean[2] << 10, far

    best = None
    for first in range(1, len(used) - 1):
        for second in range(first + 1, len(used)):
            groups = used[:first], used[first:second], used[second:]
            middles = [middle(group) for group in groups]
            far = sum(one for _, one in middles)
            if best is None or far < best[0]:
                best = far, groups, [colour for colour, _ in middles]
    _, groups, middles = best
    to = bytearray(256)
    for n, group in enumerate(groups):
        for value in group:
            to[value] = n + 1
    return dots.translate(to), [colours[0], *middles]


def record_data(us):
    """The animation records of the new spells and of the summoned ones' acts, in the order of the attacks."""
    places = [SPELL_RECORDS + n * RECORD_BYTES for n in range(3)]
    places += [SUMMON_RECORDS + n * RECORD_BYTES for n in range(8)]
    out = []
    for place in places:
        record = bytearray(us.bytes(place, anim.RECORD_BYTES))
        if record[10] >= OWN_EFFECT:
            record[10] = NO_EFFECT
        out.append(bytes(record))
    return out


def build(pack, us, backs):
    """`backs` are the pictures of BACKS, each taken apart and with its colours."""
    pack.add('anim_scripts', scripts(us))
    pack.add('anim_pictures', b''.join(struct.pack('<2I2H3Bx', *row) for row in pictures(pack, us)))
    pack.add('animation_records', b''.join(
        struct.pack('<4H11Bx', *anim.animation_record(data)) for data in record_data(us)))
    pack.add('weapon_animations', b''.join(
        struct.pack('<' + anim.WEAPON, *row) for row in anim.weapons(us, WEAPON_RECORDS, WEAPONS - OLD_WEAPONS, False)))

    places = us.u16(FRAME_PLACES, FRAMES - NEW_FRAMES)
    places.append(places[-1] + 2 * LAST_FRAME_PARTS)
    starts, parts = [], []
    before = len(pack.data('anim_frame_parts')) // 5
    for place, end in zip(places, places[1:]):
        parts += anim.frame_parts(us, place, end, FRAME_PARTS)
        starts.append(before + len(parts))
    pack.add('anim_frame_starts', struct.pack('<%dI' % len(starts), *starts))
    pack.add('anim_frame_parts', b''.join(struct.pack('<5B', *part) for part in parts))

    waterfall, few = in_four_colours(advance.dots(us.bytes(WATERFALL_SHEET, 32 * SHEET_TILES)),
                                     us.u16(WATERFALL_COLOURS, 16))
    pack.change_blocks('summon_tiles', [advance.dots(us.bytes(place, 32 * SHEET_TILES)) for place in SHEETS]
                       + [back(one) for one, _ in backs] + [waterfall])
    pack.change('summon_colours', b''.join(colours for _, colours in backs)
                + b''.join(us.bytes(place, 32) for place in SHEET_COLOURS)
                + struct.pack('<4H24x', *few) + us.bytes(WATERFALL_COLOURS, 8).ljust(32, b'\0'))
