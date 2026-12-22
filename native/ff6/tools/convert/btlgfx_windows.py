"""btlgfx_windows.py: looks, motion and messages of the battle's windows (src/data/btlgfx_windows_tables.h)."""
from .pictures import tiles

TILE_DOTS = 64
LETTER_BYTES = 16               # a letter in the cartridge, 4 colours
SMALL_LETTERS = 0xC47FC0
LOOKS, LOOK_BYTES = 8, 0x380
TEXTS = 256
TEXT_END, NEW_LINE = 0, 1
# Codes of a message with a byte behind them: a character, a pause, a command, an item, an attack, a kind of name, and
# the four pages of Japanese letters.
CODES_WITH_OPERAND = (0x02, 0x06, 0x0C, 0x0E, 0x0F, 0x12, 0x1C, 0x1D, 0x1E, 0x1F)
SCROLL_MOTIONS = 28
LINE_BYTES = 4                  # a line's scroll: the cartridge counts lines so


def text(rom, place, others):
    """A message up to its end; an operand may be 0 as well. One that lacks its end stops where another begins."""
    out = bytearray()
    while True:
        if out and place + len(out) in others:
            return bytes(out).rstrip(bytes([NEW_LINE])) + bytes([TEXT_END])
        code = rom.u8(place + len(out), 1)[0]
        out.append(code)
        if code == TEXT_END:
            return bytes(out)
        if code in CODES_WITH_OPERAND:
            out += rom.bytes(place + len(out), 1)


def texts(rom, pack, name, list_place, bank):
    places = [bank | at for at in rom.u16(list_place, TEXTS)]
    pack.blocks(name, [text(rom, place, places) for place in places])


def names(rom, pack, name, place, count):
    size = rom.ver(10, 8)
    pack.raw(name, rom.bytes(place, count * size), size)


def build(rom, pack):
    ver = rom.ver

    names(rom, pack, 'lore_names', ver(0xE6F9FD, 0xED77B6), 24)
    names(rom, pack, 'magitek_names', ver(0xE6F9AD, 0xED7776), 8)
    names(rom, pack, 'enemy_attack_names', ver(0xCFD0D0, 0xCFD400), 384)

    texts(rom, pack, 'battle_messages', ver(0xD1F7A0, 0xCF3940), 0xD10000)
    texts(rom, pack, 'enemy_texts', ver(0xCFDFE0, 0xCFE000), 0xCF0000)
    texts(rom, pack, 'scene_texts', ver(0xD0D000, 0xD0FC00), 0xD00000)
    pack.numbers('message_frames', 'u8', rom.u8(ver(0xC1986F, 0xC19820), 8))

    pack.raw('window_look_tiles', b''.join(tiles(rom.bytes(place, LOOK_BYTES), 4)
                                           for place in rom.u24(ver(0xC13FDD, 0xC13FA3), LOOKS)), 28 * TILE_DOTS)
    pack.raw('window_sign_tiles', tiles(rom.bytes(0xD2F000, 0x800), 4), TILE_DOTS)
    letters = rom.u8(ver(0xC13FC8, 0xC14141), 21)
    pack.raw('window_letter_tiles', b''.join(tiles(rom.bytes(SMALL_LETTERS + letter * LETTER_BYTES, LETTER_BYTES), 2)
                                             for letter in letters), TILE_DOTS)
    pack.numbers('letter_colours', 'u16', rom.u16(0xED62C0, 16))
    pack.numbers('text_block_colours', 'u16', rom.u16(0xED62E8, 12))

    lines = rom.u16(ver(0xC2DE32, 0xC2DDD4), 2 * SCROLL_MOTIONS)
    values = rom.s16(ver(0xC2DEA2, 0xC2DE44), 2 * SCROLL_MOTIONS)
    pack.records('scroll_motions', '2B2h', [(lines[n] // LINE_BYTES, lines[n + 1], values[n], values[n + 1])
                                            for n in range(0, 2 * SCROLL_MOTIONS, 2)])
