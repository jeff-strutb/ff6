"""pictures.py: the cartridge's art and maps decoded into what the game uses.

    pack.raw('title_tiles', tiles(rom.bytes(place, size), 4), 64)      struct Tile (video/picture.h)
    pack.raw('title_map', cells(rom.u16(place, count)), 6)             Cell

Both give plain bytes, so they also make the blocks of pack.blocks.
"""
import struct


def tiles(data, planes):
    """Tiles of 1, 2, 3 or 4 bit planes as a byte a dot: planes in pairs, row by row, an odd last plane on its own."""
    if planes not in (1, 2, 3, 4) or len(data) % (planes * 8):
        raise ValueError('%d bytes are not whole tiles of %d planes' % (len(data), planes))
    out = bytearray()
    for tile in range(0, len(data), planes * 8):
        for row in range(8):
            line = []
            for plane in range(planes):
                pair = plane & ~1
                alone = pair + 1 == planes
                line.append(data[tile + pair * 8 + (row if alone else row * 2 + (plane & 1))])
            for dot in range(7, -1, -1):
                out.append(sum((bits >> dot & 1) << plane for plane, bits in enumerate(line)))
    return bytes(out)


def cells(words):
    """Map cells from the cartridge's 16-bit ones: tile, palette, priority, flipped across, flipped down."""
    return b''.join(struct.pack('<H4B', word & 0x3FF, word >> 10 & 7, word >> 13 & 1, word >> 14 & 1, word >> 15)
                    for word in words)
