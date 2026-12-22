"""btlgfx_anim_slots.py: poses and pictures that animation scripts pick (src/data/btlgfx_anim_slots_tables.h)."""

WAYS = 8


def build(rom, pack):
    pack.raw('way_poses', rom.bytes(rom.ver(0xC2C237, 0xC2C1D9), 2 * WAYS), WAYS)
    pack.raw('way_poses_b', rom.bytes(rom.ver(0xC2C1A3, 0xC2C145), 2 * WAYS), WAYS)
    pack.numbers('die_face_pictures', 'u8', rom.u8(rom.ver(0xC1CB12, 0xC1CAC3), 8))
