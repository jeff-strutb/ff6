"""btlgfx_effects.py: colours, numbers and pictures of the attacks' screen effects (src/data/btlgfx_effects_tables.h)."""
from .pictures import tiles

PLANE_TILES, PLANE_CELLS = 63, 32 * 32
TILE = 32                       # bytes of a tile of 16 colours
LAYER_COLOURS = 48              # where the 16 colours of a picture on layer 1 are among the 256


def plane_picture(art, maps, tiles_at, map_at):
    """A PlanePicture. A turned picture has all 256 colours, so each dot gets its place among them."""
    dots = tiles(art[tiles_at:tiles_at + PLANE_TILES * TILE], 4)
    dots = bytes(dot + LAYER_COLOURS if dot else 0 for dot in dots)
    cells = maps[map_at:map_at + PLANE_CELLS]
    if len(dots) != PLANE_TILES * 64 or len(cells) != PLANE_CELLS:
        raise ValueError('a plane picture is not whole')
    return dots + cells


def build(rom, pack):
    ver = rom.ver

    # colours
    pack.numbers('fade_greys', 'u16', rom.u16(ver(0xC1414B, 0xC14111), 8))
    pack.numbers('fade_text_colours', 'u16', rom.u16(ver(0xC14163, 0xC14129), 12))
    pack.raw('look_colours', rom.bytes(0xED6300, 6 * 32), 32)

    # screen effects
    pack.numbers('chosen_esper_pictures', 'u16', rom.u16(ver(0xC2EA9D, 0xC2EA5F), 5))
    copies = rom.u8(ver(0xC2F654, 0xC2F60F), 7)
    slots = rom.u8(ver(0xC2F65B, 0xC2F616), 7)
    pack.records('trail_shares', '2B', list(zip(copies, slots)))

    # S. Cross, Overcast, H-Bomb
    art, maps = rom.unpack(0xD8D000), rom.unpack(0xD8DAF2)
    pictures = [plane_picture(art, maps, tiles_at, map_at)
                for tiles_at, map_at in ((0x800, 0x000), (0x000, 0x400), (0x1000, 0x800))]
    pack.raw('plane_pictures', b''.join(pictures), PLANE_TILES * 64 + PLANE_CELLS)
