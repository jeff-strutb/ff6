"""btlgfx_anim_screen.py: lines, light, angles and colours of the battle's animations
(src/data/btlgfx_anim_screen_tables.h)."""
import struct

ROWS = 224                      # of the screen
PATTERNS = 12
LAYER_LINES = (0x43F5, 0x4775, 0x4AF5)          # where the game keeps each layer's scrolls, four bytes a line
PATTERN_LAYERS = (0, 1, 2, 0, 1, 2, 0, 2, 0, 0, 1, 1)
MEASURE_STEPS = 32


def scroll_pattern(rom, place, layer):
    """The line of its table that each row takes. The cartridge has runs: how many rows, and the line's place in work
    memory, with the top bit for a run in which each row has the next line. The later patterns, for the slot machine's
    layer 3, are not needed: it has no layer 3 on the rows where they differ."""
    rows = []
    while True:
        count = rom.u8(place)[0]
        if count == 0:
            break
        line = (rom.u16(place + 1)[0] - LAYER_LINES[layer]) // 4
        each = count > 0x80
        rows += [line + n if each else line for n in range(count & 0x7F)]
        place += 3
    if len(rows) != ROWS or min(rows) < 0 or max(rows) >= ROWS:
        raise ValueError('not a pattern of scrolls: %06X' % place)
    return rows


def distances(steps):
    """Each distance is told as a step from the one before it in its row."""
    out = []
    for row in range(MEASURE_STEPS):
        distance = 0
        for step in steps[row * MEASURE_STEPS:(row + 1) * MEASURE_STEPS]:
            distance += step
            out.append(distance)
    return out


def build(rom, pack):
    places = rom.u16(rom.ver(0xC2D150, 0xC2D0F2), PATTERNS)
    patterns = [scroll_pattern(rom, 0xC20000 + place, layer) for place, layer in zip(places, PATTERN_LAYERS)]
    pack.raw('scroll_patterns', [line for rows in patterns for line in rows], ROWS)
    pack.numbers('bend_line_counts', 'u8', rom.u8(rom.ver(0xC2D39F, 0xC2D341), 54))

    pack.numbers('colour_wave_strengths', 'u8', rom.u8(rom.ver(0xC1D299, 0xC1D24A), 32))
    lights = rom.u8(rom.ver(0xC1D2B9, 0xC1D26A), 16)
    pack.raw('colour_wave_colours', [light >> part & 1 for light in lights for part in (5, 6, 7)], 8 * 3)

    pack.raw('line_angles', rom.bytes(rom.ver(0xC2C945, 0xC2C8E7), 1024), MEASURE_STEPS)
    steps = rom.unpack(rom.ver(0xC2CD45, 0xC2CCE7))[:1024]
    pack.raw('line_distances', struct.pack('<1024H', *distances(steps)), MEASURE_STEPS * 2)
    pack.numbers('sine_words', 's16', rom.s16(0xC2FC6D, 256))

    pack.numbers('random_anim_palettes', 'u8', rom.u8(rom.ver(0xC1CF74, 0xC1CF25), 8))
    pack.numbers('random_palette_numbers', 'u8', rom.u8(rom.ver(0xC2BBF2, 0xC2BB94), 8))
    pack.raw('animation_colours', rom.bytes(0xD26000, 256 * 16), 16)
    pack.raw('enemy_palette_colours', rom.bytes(0xD27820, 768 * 16), 16)
    pack.raw('running_enemy_palettes', rom.bytes(rom.ver(0xC2D499, 0xC2D43B), 5 * 32), 32)
