"""Infusions in the old human test rig. src/field/infusion.c draws the chair, its cables, the dummy and the current."""
from .event_writer import DOWN, LEADER, LEFT, RIGHT, UP, face, pose, rest
from .kefka_common import KNEELS, SHOCKED, SOUND
from .kefka_room import teach

NAMES = {0: 'Fire', 1: 'Ice', 2: 'Bolt', 4: 'Drain', 5: 'Fire 2', 6: 'Ice 2', 7: 'Bolt 2', 9: 'Fire 3', 10: 'Ice 3',
         11: 'Bolt 3', 25: 'Slow', 28: 'Safe', 31: 'Haste', 37: 'Shell', 46: 'Cure 2'}
(FIRE, ICE, BOLT, DRAIN, FIRE2, ICE2, BOLT2, FIRE3, ICE3, BOLT3, SLOW, SAFE, HASTE, SHELL, CURE2) = NAMES
# The chair is parked on the upper walkway unless it is out in the aisle, at (10, 15), or gone.
(FROM_LEFT, FROM_RIGHT, TEST_FLAME, OVERLOAD, MEMORY, CHAIR_OUT, CHAIR_GONE, DUMMY, DUMMY_BURNT) = range(0x70, 0x79)
# GENTLE: the current is green. DARK: the lights of the hall stay low. BACKWARD: it runs from the chair to the tubes. In
# the hall that is taken down: he has the chair in tow, and what he has found of the rest.
GENTLE, DARK, BACKWARD, IN_TOW, LEFT_CABLE, RIGHT_CABLE, GLASS = range(0x60, 0x67)
FLAGS = *range(0x70, 0x79), *range(0x60, 0x67)

RED, GREEN, BLUE, YELLOW, PURPLE, WHITE = 0x20, 0x40, 0x80, 0x60, 0xA0, 0xE0        # of a flash
FROM_BOTH = FROM_LEFT, FROM_RIGHT
KINDS = {                               # the tubes it comes from, and its light
    **dict.fromkeys((FIRE, FIRE2, FIRE3), ((FROM_LEFT,), RED)), **dict.fromkeys((ICE, ICE2, ICE3), ((FROM_RIGHT,), BLUE)),
    **dict.fromkeys((BOLT, BOLT2, BOLT3), (FROM_BOTH, YELLOW)), DRAIN: (FROM_BOTH, PURPLE), CURE2: (FROM_BOTH, GREEN),
}
SECOND, THIRD = (FIRE2, ICE2, BOLT2), (FIRE3, ICE3, BOLT3)


def runs_into_him(s, sources, light, hard=0):
    """What the machines have goes through him. hard: how often it surges."""
    s.move(LEADER, face(RIGHT if sources == (FROM_RIGHT,) else LEFT), rest(5), face(UP))
    s.do(SOUND, 0x50)
    for source in sources:
        s.flag(source)
    s.quarters(3)
    s.do(0x55, light, 0x58, 0xF2)
    s.move(LEADER, pose(SHOCKED), rest(8))
    s.do(0x58, 0)
    s.move(LEADER, pose(KNEELS), rest(12))
    for _ in range(hard):
        s.do(0x58, 0xF3, SOUND, 0x51, 0x55, light)
        s.flag(OVERLOAD)
        s.quarters(3)
        s.do(0x58, 0)
        s.flag(OVERLOAD, False)
    s.do(0x55, WHITE, SOUND, 0x8D)
    for source in sources:
        s.flag(source, False)
    s.move(LEADER, rest(8), face(DOWN), rest(6))


def transfer(s, spell, *others):
    sources, light = KINDS[spell]
    runs_into_him(s, sources, light, 1 if spell in SECOND else 2 if spell in THIRD else 0)
    for one in (spell, *others):
        teach(s, one)
    names = [NAMES[one] for one in (spell, *others)]
    s.say('KEFKA learned %s!' % (', '.join(names[:-1]) + ' and ' + names[-1] if others else names[0]))
