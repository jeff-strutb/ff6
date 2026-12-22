"""battle_flow.py: the last battle's stages and what battles and levels teach (src/data/battle_flow_tables.h)."""

STAGES = 3


def build(rom, pack):
    # Each stage is followed by the next. The ways of changing lie two bytes apart.
    battles = rom.u16(rom.ver(0xC24AAB, 0xC24A93), STAGES + 1)
    ways = rom.u8(rom.ver(0xC24AB3, 0xC24A9B), STAGES * 2)
    pack.records('last_battle_stages', '2HBx',
                 [(battles[stage], battles[stage + 1], ways[stage * 2]) for stage in range(STAGES)])

    pack.numbers('battle_magic_points', 'u8', rom.u8(rom.ver(0xDFB400, 0xD0FE00), 512))
    pack.raw('terra_spell_levels', rom.bytes(0xECE3C0, 16 * 2), 2)
