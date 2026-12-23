"""btlgfx_anim_player.py: the battle's animations (src/data/btlgfx_anim_player_tables.h)."""
import struct

from .pictures import tiles

NONE = 0xFFFF
RECORDS, RECORD_BYTES = 406, 14
WEAPONS, WEAPONS_SECOND, WEAPON_BYTES = 93, 35, 8
HEADERS, HEADER_BYTES = 0xD4D000, 6         # of each animation's pictures; the frames' places lie behind them
SCRIPTS, SCRIPT_BYTES = 0xD00000, 0xCF50
LISTS, LISTS_4 = 0x0000, 0xC000             # in bank D2: lists of tiles, a word each: of 8 colours and of 4
LIST_BYTES = 64                             # from one list's number to the next
ART, ART_4 = 0xD30000, 0x7000               # tiles of 24 bytes; and of 16, in bank D8
LONGEST_LIST = 160                          # tiles that are taken from a list at most
MOST_PARTS = 256                            # a frame that fills its map
WEAPON = '3H5Bx'                            # a WeaponAnimation's form
FRAME_LIST = 84                             # bytes of a frame's sprites where the original builds them


def layer(word):
    """An animation's number and whether its script starts."""
    return (NONE, 0) if word == NONE else (word & 0x7FFF, word < 0x8000)


def animation_record(record):
    """The values of an AnimationRecord."""
    sprites, layer_1, layer_3 = struct.unpack('<3H', record[:6])
    extra = record[11] | record[12] << 8
    parts = [layer(word) for word in (sprites, layer_1, layer_3)]
    numbers = [number for number, _ in parts]
    starts = [start for _, start in parts]
    return (*numbers, NONE if extra == NONE else extra & 0x7FFF,
            *starts, extra != NONE and extra >= 0x8000,
            *record[6:10], record[10] & 0x7F, record[10] >> 7, record[13])


def weapon_animation(record, second):
    """The values of a WeaponAnimation. In the second table a hit from 0x60 on is an animation 0x200 further."""
    swing, swing_other, colours, hit, layer_colours, effect, sound = record[:7]
    if second and hit >= 0x60:
        hit += 0x200
    return (hit, swing, swing_other, colours, layer_colours, effect & 0x7F, effect >> 7, sound)


def weapons(rom, place, count, second):
    return [weapon_animation(rom.bytes(place + n * WEAPON_BYTES, WEAPON_BYTES), second) for n in range(count)]


def frame_parts(rom, start, end, bank=0xD10000):
    """A frame's parts, two bytes each: place, then tile and mirroring. They end at the next frame's or at 0xFFFF."""
    parts = []
    while start != end:
        place, tile = rom.bytes(bank + start, 2)
        if place == 0xFF and tile == 0xFF:
            break
        parts.append((place >> 4, place & 15, (tile & 0x38) << 2 | (tile & 7) << 1, tile >> 6 & 1, tile >> 7))
        if len(parts) > MOST_PARTS:
            raise ValueError('the frame at %04X has no end' % start)
        start += 2
    return parts


class TileLists:
    """The lists of tiles that are in use, and those tiles, each once."""

    def __init__(self, rom):
        self.rom = rom
        self.starts = {}
        self.uses = []
        self.numbers = {}
        self.art = []

    def tile(self, place, planes):
        if place not in self.numbers:
            self.numbers[place] = len(self.art)
            self.art.append(tiles(self.rom.bytes(place, planes * 8), planes))
        return self.numbers[place]

    def start(self, number, four_colours):
        """Where in the uses the list begins."""
        base = LISTS_4 if four_colours else LISTS
        place = 0xD20000 | (number * LIST_BYTES + base & 0xFFFF)
        if place not in self.starts:
            self.starts[place] = len(self.uses)
            for word in self.rom.u16(place, LONGEST_LIST):
                if four_colours:
                    tile = self.tile(0xD80000 | ((word & 0x3FFF) * 16 + ART_4 & 0xFFFF), 2)
                else:
                    tile = self.tile(ART + (word & 0x1FFF) * 24, 3)
                self.uses.append((tile, word >> 14 & 1, word >> 15))
        return self.starts[place]


def build(rom, pack):
    ver = rom.ver
    records = [animation_record(rom.bytes(ver(0xD07FB2, 0xD07F8F) + n * RECORD_BYTES, RECORD_BYTES))
               for n in range(RECORDS)]
    pack.records('animation_records', '4H11Bx', records)
    pack.records('weapon_animations', WEAPON, weapons(rom, 0xECE400, WEAPONS, False))
    pack.records('weapon_animations_second', WEAPON, weapons(rom, 0xECE6E8, WEAPONS_SECOND, True))

    # each animation's pictures and script
    count = ver(650, 649)
    on_layer_3 = {record[2] for record in records}
    scripts = rom.u16(0xD1EAD8, count)
    lists = TileLists(rom)
    pictures = []
    owned = set()                           # frames of some animation; the others are read as empty
    for n in range(count):
        head, low, first, width, height = struct.unpack('<BBH2B', rom.bytes(HEADERS + n * HEADER_BYTES, HEADER_BYTES))
        number = low | (head >> 6 & 1) << 8
        # On layer 3 the list is always one of 4 colours, whatever the head says.
        pictures.append((lists.start(number, head >> 7), lists.start(number, True) if n in on_layer_3 else 0,
                         scripts[n], first, head & 0x3F, width, height))
        owned.update(range(first, first + (head & 0x3F)))
    pack.records('anim_pictures', '2I2H3Bx', pictures)
    pack.records('anim_tile_list', 'H2B', lists.uses)
    pack.raw('anim_tiles', b''.join(lists.art), 64)
    pack.raw('anim_scripts', rom.bytes(SCRIPTS, SCRIPT_BYTES))

    # the frames
    places = rom.u16(HEADERS + count * HEADER_BYTES, max(owned) + 2)
    starts, parts = [0], []
    for n in range(len(places) - 1):
        parts += frame_parts(rom, places[n], places[n + 1]) if n in owned else []
        starts.append(len(parts))
    pack.numbers('anim_frame_starts', 'u32', starts)
    pack.records('anim_frame_parts', '5B', parts)

    shared = rom.u16(ver(0xC1A053, 0xC1A004), 7 * 3)
    plain, mirrored = ver(0xCE3F, 0xCE0F), ver(0xD8BF, 0xD88F)
    pack.records('shared_frames', 'H2B', [(shared[n], (shared[n + 1] - plain) // FRAME_LIST,
                                           (shared[n + 2] - mirrored) // FRAME_LIST) for n in range(0, 21, 3)])
    colours = rom.u16(ver(0xC2B07D, 0xC2B01D), 7 * 8)
    pack.records('short_colours', '8H', [tuple(colours[n:n + 8]) for n in range(0, len(colours), 8)])
