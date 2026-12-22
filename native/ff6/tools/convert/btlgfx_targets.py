"""btlgfx_targets.py: names and the words of the battle's windows (src/data/btlgfx_targets_tables.h)."""

ITEMS, SPELLS, OTHER_ATTACKS, COMMANDS, STATES, SUMMON_ACTS = 256, 54, 175, 32, 32, 27
BLANK = 0xFF
FONT = 32                               # letters from here on, below them codes
CODE_END, CODE_BLANKS = 0, 5


def word(rom, place, letters):
    """A window's text of nothing but letters and runs of blanks, filled up with blanks."""
    out = bytearray()
    while True:
        byte = rom.u8(place)[0]
        if byte == CODE_END:
            break
        if byte == CODE_BLANKS:
            place += 1
            out += bytes([BLANK]) * rom.u8(place)[0]
        elif byte >= FONT:
            out.append(byte)
        else:
            raise ValueError('a code in a word at %06X' % place)
        place += 1
    if len(out) > letters:
        raise ValueError('a word too long at %06X' % place)
    return bytes(out).ljust(letters, bytes([BLANK]))


def build(rom, pack):
    def names(name, places, count, letters):
        size = rom.ver(*letters)
        pack.raw(name, rom.bytes(rom.ver(*places), count * size), size)

    names('item_names', (0xD2B300, 0xE6F700), ITEMS, (13, 9))
    names('spell_names', (0xE6F567, 0xED7400), SPELLS, (7, 5))
    names('attack_names', (0xE6F7B9, 0xED75E6), OTHER_ATTACKS, (10, 8))
    names('command_names', (0xD8CEA0, 0xECE300), COMMANDS, (7, 6))
    names('state_names', (0xC2ADE1, 0xC2ADE1), STATES, (10, 7))
    names('summon_act_names', (0xE6FE8F, 0xED7B5E), SUMMON_ACTS, (10, 9))
    if not rom.jp:
        pack.raw('item_kind_names', rom.bytes(0xD26F00, 32 * 7), 7)
        pack.raw('swordtech_act_names', rom.bytes(0xCF3C40, 8 * 12), 12)

    pack.raw('word_row', word(rom, rom.ver(0xC2E165, 0xC2E117), 7))
    pack.raw('word_defend', word(rom, rom.ver(0xC2E16B, 0xC2E11F), 7))
    pack.raw('hands_heading', word(rom, rom.ver(0xC2E172, 0xC2E127), rom.ver(31, 22)))

    looks = rom.u8(rom.ver(0xC1B531, 0xC1B4E2), 12)
    rows = [(tile, look >> 6 & 1, look >> 7) for tile, look in zip(looks[::2], looks[1::2])]
    pack.raw('list_mark_looks', b''.join(tile.to_bytes(2, 'little') + bytes((h, v)) for tile, h, v in rows), 8)
