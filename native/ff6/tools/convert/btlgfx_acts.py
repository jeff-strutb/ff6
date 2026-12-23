"""btlgfx_acts.py: what the battle commands look like (src/data/btlgfx_acts_tables.h)."""

RECORD = 14                     # bytes of an animation's record; the cartridge names records by the byte they begin at
NO_RECORD = 0xFFFF
COMMAND_POSES = 42


def records(places):
    """Places in the list of animation records as numbers of records."""
    numbers = []
    for place in places:
        if place != NO_RECORD and place % RECORD:
            raise ValueError('no record begins there: %04X' % place)
        numbers.append(place if place == NO_RECORD else place // RECORD)
    return numbers


def item_look(look):
    """The values of an ItemLook."""
    return look >> 7, look & 0x0F, look >> 4 & 7


def item_looks(rom):
    """By the item's number. In the cartridge each lies one place on, and the first is the empty hand."""
    data = rom.u8(0xD10040, 256)
    return [item_look(data[(item + 1) & 0xFF]) for item in range(256)]


def arena_places(rom):
    steps = rom.s8(rom.ver(0xC11584, 0xC1155C), 4)
    return [(choice == 0, steps[choice - 1] if choice else 0) for choice in rom.u8(0xECE800, 256)]


def build(rom, pack):
    ver = rom.ver

    # commands
    pack.numbers('command_poses', 'u8', rom.u8(ver(0xC2E49A, 0xC2E45C), COMMAND_POSES))
    pack.numbers('command_animations', 'u16', records(rom.u16(ver(0xC2B4BE, 0xC2B45E), 58)))
    pack.numbers('casting_glows', 'u16', records(rom.u16(ver(0xC1918B, 0xC19141), 3)))
    pack.raw('background_kept_by_dance', bytes(mark != 0 for mark in rom.u8(ver(0xC2E462, 0xC2E424), 56)))

    # items
    pack.numbers('item_animations', 'u16', records(rom.u16(0xD10000, 32)))
    pack.records('item_looks', '3B', item_looks(rom))

    # figures
    parry = ver(0xC1B748, 0xC1B6F9)
    pack.records('parries', '3B', list(zip(*(rom.u8(parry + 7 * column, 7) for column in range(3)))))
    pack.raw('protector_steps', rom.bytes(ver(0xC1BE9E, 0xC1BE4F), 24), 12)
    pack.raw('row_steps_back', rom.bytes(0xC2A86F, 16), 4)
    pack.raw('row_steps_front', rom.bytes(0xC2A87F, 16), 4)
    pack.records('arena_places', 'Bb', arena_places(rom))

    # numbers
    pack.numbers('number_jump', 'u8', rom.u8(ver(0xC2CF93, 0xC2CF35), 64))
