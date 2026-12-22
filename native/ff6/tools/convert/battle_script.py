"""battle_script.py: the monsters, the battles and the monsters' scripts (src/data/battle_script_tables.h)."""

MONSTERS = 384
MONSTER_BYTES = 32
BATTLES = 576

ATTACK_ORDER = 15               # place in the lengths of orders that serves all attacks
FIRST_ORDER, SCRIPT_END = 0xF0, 0xFF
STEP_BYTES = 4                  # an order and three bytes behind it
NO_SCRIPT_STEP = 0xFFFF


def word(record, at):
    return record[at] | record[at + 1] << 8


def monster(record):
    """The values of a MonsterRecord. A monster's own states are three bytes, and two bits of the fourth beside other
    marks. Floating, the fourth byte's highest state, is written as the lowest bit of the third."""
    floats = (record[29] & 1) << 31
    third = record[29] & 0xFE
    guards = record[20] | record[21] << 8 | record[22] << 16
    states = record[27] | record[28] << 8 | third << 16 | (record[30] & 0x84) << 24 | floats
    lasting = record[28] << 8 | third << 16 | floats
    return (guards, states, lasting, word(record, 8), word(record, 10), word(record, 12), word(record, 14),
            record[16], record[0], record[1], record[2], record[3], record[4], record[5], record[6], record[7],
            record[23], record[24], record[25], record[26], record[31], record[17] & 0x1F, record[17] >> 5,
            record[18], record[19], record[30] & 0x82, record[30] & 1)


def battle(record):
    """The values of a BattleRecord. The ways to stand are kept turned over, a bit for each that is not allowed."""
    start, options, people, more = record

    def bits(value, *numbers):
        return tuple(value >> n & 1 for n in numbers)

    return ((~start >> 4 & 15, start & 15) + bits(options, 1, 2, 3, 7) + (people,) + bits(more, 0, 1, 2, 7)
            + (more >> 3 & 7,))


def formation(record):
    """The values of a FormationMonsters: the monsters' numbers have their ninth bits together in the last byte."""
    return tuple(record[2 + n] | (record[14] >> n & 1) << 8 for n in range(6)) + (record[1] & 0x3F, 0)


def name_kinds(rom):
    """For each monster the first one with the same name. Names have ten letters in the US version, eight in the
    Japanese one."""
    letters = rom.ver(10, 8)
    names = rom.bytes(rom.ver(0xCFC050, 0xCFC800), MONSTERS * letters)
    first = {}
    return [first.setdefault(names[n * letters:(n + 1) * letters], n) for n in range(MONSTERS)]


def scripts(rom):
    """Every script as steps, and for each monster where its two scripts begin. The second script follows the first; the
    end mark once more in its place says that there is none. Monsters that share a script share its steps."""
    lengths = rom.u8(rom.ver(0xC21DAF, 0xC21DAA), 16)
    first = 0xCF8700
    steps, starts, found = bytearray(), [], {}

    def walk(place):
        while True:
            step = rom.bytes(place, STEP_BYTES)
            steps.extend(step)
            place += lengths[step[0] - FIRST_ORDER if step[0] >= FIRST_ORDER else ATTACK_ORDER]
            if step[0] == SCRIPT_END:
                return place

    for offset in rom.u16(0xCF8400, MONSTERS):
        if offset not in found:
            turn = len(steps) // STEP_BYTES
            behind = walk(first + offset)
            answer = NO_SCRIPT_STEP
            if rom.u8(behind)[0] != SCRIPT_END:
                answer = len(steps) // STEP_BYTES
                walk(behind)
            found[offset] = turn, answer
        starts.append(found[offset])
    return bytes(steps), starts


def build(rom, pack):
    pack.records('monster_records', '3I4H20B',
                 [monster(rom.bytes(0xCF0000 + n * MONSTER_BYTES, MONSTER_BYTES)) for n in range(MONSTERS)])
    pack.raw('monster_loot', rom.bytes(0xCF3000, MONSTERS * 4), 4)

    pack.numbers('monster_name_kinds', 'u16', name_kinds(rom))

    pack.records('battle_records', '12B', [battle(rom.bytes(0xCF5900 + n * 4, 4)) for n in range(BATTLES)])
    pack.records('formation_records', '6H2B',
                 [formation(rom.bytes(0xCF6200 + n * 15, 15)) for n in range(BATTLES)])
    pack.raw('battle_replacements', rom.bytes(0xCF3780, 32), 4)

    steps, starts = scripts(rom)
    pack.raw('script_steps', steps, STEP_BYTES)
    pack.records('monster_scripts', '2H', starts)

    pack.numbers('command_waits', 'u8', rom.u8(0xC2067B, 30))
    pack.records('attack_commands', '2B', list(zip(rom.u8(rom.ver(0xC21DD8, 0xC21DD3), 11),
                                                   rom.u8(rom.ver(0xC21DE3, 0xC21DDE), 11))))
