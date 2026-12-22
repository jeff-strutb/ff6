"""battle_rules.py: the attacks and how a command comes to one (src/data/battle_rules_tables.h)."""
import struct

ATTACKS = 256
ATTACK = 14                 # bytes of a record: ten bytes, then four of states
EFFECT = 9                  # place of its effect
NO_EFFECT = 0
COMMANDS = 30
TOOLS = 5


def attack(record):
    """A record's fields. An effect past 127 is none."""
    fields = list(record[:EFFECT + 1])
    if fields[EFFECT] >= 0x80:
        fields[EFFECT] = NO_EFFECT
    return fields + [struct.unpack('<I', bytes(record[EFFECT + 1:]))[0]]


def command_load(ways):
    """The rules of aiming as the battle keeps them, whose bits 2 and 3 are bits 3 and 4 here, and the loader."""
    return (ways & 0xE1 | (ways & 0x18) >> 1, ways >> 1 & 3)


def build(rom, pack):
    records = rom.u8(0xC46AC0, ATTACKS * ATTACK)
    pack.records('attack_records', '10B2xI',
                 [attack(records[at:at + ATTACK]) for at in range(0, ATTACKS * ATTACK, ATTACK)])

    pack.records('command_loads', '2B',
                 [command_load(ways) for ways in rom.u8(rom.ver(0xC2278A, 0xC22785), COMMANDS)])
    # The cartridge has what to take off the item's number to get the attack's.
    items = rom.u8(rom.ver(0xC22778, 0xC22773), TOOLS)
    offsets = rom.u8(rom.ver(0xC2277D, 0xC22778), TOOLS)
    pack.records('tool_attacks', '2B', [(item, item - less & 0xFF) for item, less in zip(items, offsets)])

    pack.numbers('change_to_item_chances', 'u8', rom.u8(rom.ver(0xC23DC5, 0xC23DAD), 8))
    pack.raw('change_to_items', rom.bytes(0xC47F40, 32 * 4), 4)
    pack.raw('sketch_attacks', rom.bytes(0xCF4300, 384 * 2), 2)
