"""field_events.py: the event scripts, the messages and their letters (src/data/field_events_tables.h)."""
from .left_out import message as message_left
from .pictures import tiles

SCRIPTS = 0xCA0000
SCRIPTS_SIZE = 0x2E600          # up to the messages' offsets

# What the game itself writes out behind a call of a map's entrance script: event flag 0x1CF cleared, a frame's
# rest, and the return.
ENTRANCE_OVER = bytes((0xD3, 0xCF, 0xFD, 0xFE))

MESSAGES = 3084
CODES = 0x20                    # script bytes below it are not letters


def message(rom, place):
    """A message up to the zero that ends it. A code's second byte may be zero too and does not end it."""
    with_second_byte = {0x11, 0x14, 0x16, 0x17, 0x18, 0x1C, 0x1D, 0x1E, 0x1F}
    text = bytearray()
    while True:
        code = rom.u8(place + len(text))[0]
        text.append(code)
        if code == 0:
            return bytes(text)
        if code in with_second_byte:
            text += rom.bytes(place + len(text), 1)


def messages(rom):
    second_bank_first = rom.u16(0xCCE600)[0]
    offsets = rom.u16(0xCCE602, MESSAGES)
    return [message_left(n, message(rom, (0xCD0000 if n < second_bank_first else 0xCE0000) + offset))
            for n, offset in enumerate(offsets)]


def letters(rom):
    """Eleven rows of sixteen dots a letter, of which the first four are always empty and left out."""
    count = rom.ver(0x100, 0x500)
    rows = rom.u16(rom.ver(0xC48E00, 0xC49200), count * 11)
    rows[:CODES * 11] = [0] * (CODES * 11)      # the letters' widths lie there, or nothing
    return bytes(row >> dot & 1 for row in rows for dot in range(11, -1, -1))


def phrase(rom, place):
    """Letters up to a zero; one of another page has the page's code before it."""
    text = bytearray()
    while True:
        code = rom.u8(place + len(text))[0]
        if code == 0:
            return bytes(text)
        text.append(code)
        if code < CODES:
            text += rom.bytes(place + len(text), 1)


def cursor(rom):
    """The hand: four empty rows, then twelve, each with its shadow a dot to the right in the second plane."""
    art = bytearray(8)
    for row in rom.u8(rom.ver(0xC08832, 0xC08767), 12):
        art += bytes((row, row >> 1))
    return tiles(bytes(art), 2)


def tints(rom):
    red = rom.u16(rom.ver(0xC0A76C, 0xC0A6A1), 4)
    blue = rom.u16(rom.ver(0xC0A774, 0xC0A6A9), 4)          # as in a colour's upper byte
    green = rom.u16(rom.ver(0xC0A77C, 0xC0A6B1), 4)
    return [(r, g >> 5, b >> 2) for r, g, b in zip(red, green, blue)]


def build(rom, pack):
    pack.raw('event_script', rom.bytes(SCRIPTS, SCRIPTS_SIZE) + ENTRANCE_OVER)
    pack.blocks('dialog_messages', messages(rom))
    pack.raw('dialog_font', letters(rom), 11 * 12)
    pack.numbers('letter_widths', 'u8', rom.u8(0xC48FC0, rom.ver(0x100, 0x500)))
    if rom.jp:
        pack.blocks('dialog_phrases', [phrase(rom, 0xC00000 + offset) for offset in rom.u16(0xC08BB0, 24)])
    else:
        pack.raw('letter_pairs', rom.bytes(0xC0DFA0, 256), 2)
    pack.raw('choice_cursor', cursor(rom), 64)
    pack.records('tint_strengths', '3B', tints(rom))
    pack.numbers('shade_masks', 'u16', rom.u16(rom.ver(0xC0AABB, 0xC0A9F0), 8))
    pack.numbers('event_hp_amounts', 'u16', rom.u16(rom.ver(0xC0AED8, 0xC0AE0D), 8))
