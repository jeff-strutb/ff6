"""menu_shops.py: shops, the colosseum's screen, names and saved games (src/data/menu_shops_tables.h)."""
from convert.left_out import goods
from convert.menu_core import pointers, sprite_lists, text, texts
from convert.pictures import cells, tiles

SHOPS, SHOP = 128, 9                # bytes of a record: kind and price rule, then the goods
MATCHES = 256

ARENA_PART = 0x1000                 # room for each half of the arena's tiles; the map uses none of what stays empty
ARENA_CELLS = 32 * 22
ARENA_TILES_LOWER = 0x380           # the menu keeps them that much lower than the battle
ARENA_COLOURS = 48

ENEMY = 5                           # bytes of an enemy's picture record
ENEMY_BANK, ENEMY_RECORDS, ENEMY_TILES, ENEMY_COLOURS = 0xD20000, 0xD27000, 0xE97000, 0xD27820
SMALL_SHAPES, LARGE_SHAPES = 0xD2A820, 0xD2A822     # where the shapes of 8 by 8 and of 16 by 16 tiles begin
STANDS = 0xECE800                   # how each monster stands: MonsterStand

WALKING_FIGURES, SHOP_FIGURES = 23, 14
MOVING = 9                          # a list of the figure that moves lies behind that of the one that stands


def shops(rom):
    rows = []
    for n in range(SHOPS):
        record = rom.u8(0xC47AC0 + n * SHOP, SHOP)
        rows.append((record[0] & 7, record[0] >> 3 & 7, *goods(record[1:])))
    return rows


def matches(rom):
    """The second byte of four is not used by the menu."""
    data = rom.u8(rom.ver(0xDFB600, 0xD0F200), MATCHES * 4)
    return [(data[at], data[at + 2], int(data[at + 3] != 0)) for at in range(0, len(data), 4)]


def build_arena(rom, pack):
    parts = [rom.unpack(rom.u24(place)[0]) for place in (0xE7168C, 0xE71692)]
    pack.raw('arena_tiles', b''.join(tiles(part.ljust(ARENA_PART, b'\0'), 4) for part in parts), 64)
    laid = rom.unpack(0xE70000 | rom.u16(0xE7187A)[0])
    words = [laid[at] | laid[at + 1] << 8 for at in range(0, ARENA_CELLS * 2, 2)]
    pack.raw('arena_map', cells([(word - ARENA_TILES_LOWER) & 0xFFFF for word in words]), 6)
    pack.numbers('arena_colours', 'u16', rom.u16(0xE70AB0, ARENA_COLOURS))


def rival(rom, number, pictures):
    """A RivalPicture; its tiles go to the end of `pictures`."""
    record = rom.u8(ENEMY_RECORDS + number * ENEMY, ENEMY)
    planes = 3 if record[1] & 0x80 else 4
    place = ENEMY_TILES + 8 * (record[0] | (record[1] & 0x7F) << 8)
    shape = record[4] | (record[2] & 0x40) << 2
    if record[2] & 0x80:
        side, start = 16, rom.u16(LARGE_SHAPES)[0]
    else:
        side, start = 8, rom.u16(SMALL_SHAPES)[0]
    size = side * side // 8
    bits = rom.u8((ENEMY_BANK | start) + shape * size, size)
    rows = []
    for row in range(side):
        filled = bits[row] if side == 8 else bits[2 * row] << 8 | bits[2 * row + 1]
        rows.append(sum((filled >> side - 1 - column & 1) << column for column in range(side)))
    count = sum(bin(row).count('1') for row in rows)
    first = len(pictures) // 64
    pictures += tiles(rom.bytes(place, count * planes * 8), planes)
    colours = rom.u16(ENEMY_COLOURS + 16 * ((record[2] & 3) << 8 | record[3]), 16)
    return (first, side, rom.u8(STANDS + number)[0], *rows, *[0] * (16 - side), *colours)


def build_rivals(rom, pack, numbers):
    """The pictures of the monsters that a match leads to."""
    pictures = bytearray()
    rows = [rival(rom, n, pictures) if n in numbers else (0,) * 35 for n in range(256)]
    pack.records('rival_pictures', 'I2B32H2x', rows)
    pack.raw('rival_tiles', pictures, 64)


def build_texts(rom, pack):
    """In the order of ShopsText."""
    def tall(us, jp):
        return text(rom.ver(us, jp), tall=True)

    places = [
        tall(0xC3C2FC, 0xC3D257), tall(0xC3C305, 0xC3D25D), tall(0xC3C30D, 0xC3D264), tall(0xC3C314, 0xC3D26B),
        tall(0xC3C31D, 0xC3D275),
        tall(0xC3C338, 0xC3D28B), tall(0xC3C33D, 0xC3D290), tall(0xC3C326, 0xC3D27E), tall(0xC3C36F, 0xC3D2C2),
        tall(0xC3C3A2, 0xC3D300), tall(0xC3C385, 0xC3D2D8), tall(0xC3C396, 0xC3D2EE), tall(0xC3C3B1, 0xC3D316),
        tall(0xC3C3BD, 0xC3D327), tall(0xC3C3F5, 0xC3D363), tall(0xC3C3CE, 0xC3D33D), tall(0xC3C3E2, 0xC3D351),
        tall(0xC3C342, 0xC3D295), tall(0xC3C34B, 0xC3D29F), tall(0xC3C357, 0xC3D2AB), tall(0xC3C361, 0xC3D2B7),
        rom.ver(0xC3C36B, 0xC3D2BE),
        tall(0xC3AD9A, 0xC3B709), tall(0xC3ADA6, 0xC3B711), tall(0xC3B40F, 0xC3BD7C), tall(0xC3B406, 0xC3BD73),
        rom.ver(0xC3B427, 0xC3BD8E),
        tall(0xC34AF1, 0xC34FB3), tall(0xC31A78, 0xC31AE1), tall(0xC31A7F, 0xC31AE7)]
    places += [rom.ver(us, us + 0x69) for us in (
        0xC31A24, 0xC31A2C, 0xC31A34,       # empty
        0xC31A3C, 0xC31A43, 0xC31A4A,       # time
        0xC31A51, 0xC31A55, 0xC31A59,       # the colon
        0xC31A5D, 0xC31A62, 0xC31A67,       # level
        0xC31A6C, 0xC31A70, 0xC31A74)]      # the stroke
    if not rom.jp:
        places.append(0xC368E3)
    texts(rom, pack, 'shops_texts', places)


def build_pictures(rom, pack):
    """In the order of ShopsPictures."""
    figures = pointers(rom, rom.ver(0xD8E917, 0xD8E9A1), WALKING_FIGURES)
    signs = rom.ver(0xD8EBCD, 0xD8EC57)
    lists = figures + [place + MOVING for place in figures[:SHOP_FIGURES]]
    lists.append(rom.ver(0xD8EBA9, 0xD8EC33))
    lists += [signs + 12 * n for n in range(4)]
    lists += [rom.ver(0xD8EC87, 0xD8ED11), rom.ver(0xC3B452, 0xC3C34E)]
    if rom.jp:
        lists += pointers(rom, 0xC37011, 2)
    sprite_lists(rom, pack, 'shops_pictures', lists)


def build(rom, pack):
    pack.records('shop_records', '10B', shops(rom))
    found = matches(rom)
    pack.records('colosseum_matches', '2HB3x', found)
    build_arena(rom, pack)
    build_rivals(rom, pack, {row[0] for row in found})
    pack.numbers('name_letters', 'u8', rom.u8(0xD8E8C8, rom.ver(70, 200)))
    build_texts(rom, pack)
    build_pictures(rom, pack)
