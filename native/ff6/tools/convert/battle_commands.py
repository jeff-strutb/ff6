"""battle_commands.py: what the battle's commands are like, the attacks they draw, and the order of the spell lists."""

PLAYERS_COMMANDS = 30
MONSTERS = 384
CAN_BE_LENT, CAN_BE_MIMICKED, IMPS_CAN = 1, 2, 4       # bits of a command's first byte
FIRST_RELIC_BIT = 0x04          # for the last of the commands that relics change; each before it has the next bit


def build_commands(rom, pack):
    data = rom.u8(0xCFFE00, PLAYERS_COMMANDS * 2)
    pack.records('command_data', '4B',
                 [(flags & CAN_BE_LENT != 0, flags & CAN_BE_MIMICKED != 0, flags & IMPS_CAN != 0, aim)
                  for flags, aim in zip(data[::2], data[1::2])])
    pack.records('numbered_commands', '2B',
                 list(zip(rom.u8(rom.ver(0xC24E3C, 0xC24E24), 5), rom.u8(rom.ver(0xC24E41, 0xC24E29), 5))))
    # The game tries them from the last to the first.
    commands = rom.u8(rom.ver(0xC25452, 0xC2543A), 5)[::-1]
    become = rom.u8(rom.ver(0xC25457, 0xC2543F), 5)[::-1]
    pack.records('relic_commands', '3B',
                 [(commands[i], become[i], FIRST_RELIC_BIT << i) for i in range(5)])
    pack.numbers('commands_at_random', 'u8', rom.u8(0xC204D0, 4))
    pack.numbers('commands_when_berserk', 'u8', rom.u8(0xC204D4, 4))
    pack.numbers('commands_without_targets', 'u8', rom.u8(rom.ver(0xC24E46, 0xC24E2E), 4))


def build_attacks(rom, pack):
    pack.raw('control_attacks', rom.bytes(0xCF3D00, MONSTERS * 4), 4)
    pack.raw('rage_attacks', rom.bytes(0xCF4600, 512), 2)
    # One for every monster, not only for the 256 whose rage can be learnt.
    pack.numbers('monster_attack_looks', 'u8', rom.u8(0xCF37C0, MONSTERS))
    pack.raw('dance_steps', rom.bytes(0xCFFE80, 32), 4)
    # The game holds a random byte against the last limit first; the order does not show.
    pack.numbers('dance_step_limits', 'u8', rom.u8(0xC205CE, 3))
    pack.numbers('dance_grounds', 'u8', rom.u8(0xD1F9AB, 8))
    pack.numbers('ground_dance', 'u8', rom.u8(0xED8E5B, 56))
    pack.numbers('slots_attacks', 'u8', rom.u8(rom.ver(0xC24E4A, 0xC24E32), 8))
    # The cartridge has each weight less one and the likeliest row place first, which is choice 3. A weight of 256
    # leaves the sum of eight bits as it was, so it is none.
    weights = rom.u8(rom.ver(0xC25269, 0xC25251), 20)
    pack.raw('pick_weights', bytes((weight + 1) & 0xFF for row in range(0, 20, 4)
                                   for weight in reversed(weights[row:row + 4])), 4)


def build_spell_order(rom, pack):
    pack.records('spell_order_moves', '3b',
                 list(zip(rom.s8(rom.ver(0xC2574B, 0xC25733), 6), rom.s8(rom.ver(0xC25751, 0xC25739), 6),
                          rom.s8(rom.ver(0xC25757, 0xC2573F), 6))))


def build(rom, pack):
    build_commands(rom, pack)
    build_attacks(rom, pack)
    build_spell_order(rom, pack)
