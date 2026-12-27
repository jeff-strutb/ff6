"""Infusions in the old human test rig. src/field/infusion.c shows the chair, its cables, the current and the flask."""
from . import kefka_trials as trials
from .event_writer import DOWN, LEADER, LEFT, RIGHT, UP, face, pose, rest
from .kefka_common import (BACKWARD, CHAIR_GONE, CHAIR_OUT, DARK, EMPTIES, FILLS, FROM_LEFT, FROM_RIGHT, GENTLE,
                           IN_TOW, KNEELS, LEFT_CABLE, MEMORY, OVERLOAD, RIG_FLAGS as FLAGS, RIGHT_CABLE, RUNIC, SHOCKED,
                           SOUND)
from .kefka_room import teach

NAMES = {0: 'Fire', 1: 'Ice', 2: 'Bolt', 4: 'Drain', 5: 'Fire 2', 6: 'Ice 2', 7: 'Bolt 2', 9: 'Fire 3', 10: 'Ice 3',
         11: 'Bolt 3', 25: 'Slow', 26: 'Rasp', 28: 'Safe', 30: 'Muddle',
         31: 'Haste', 37: 'Shell', trials.CURE: 'Cure', 46: 'Cure 2'}
(FIRE, ICE, BOLT, DRAIN, FIRE2, ICE2, BOLT2, FIRE3, ICE3, BOLT3, SLOW, RASP, SAFE, MUDDLE, HASTE, SHELL, CURE,
 CURE2) = NAMES

# Monster 330 (Narshe, formation 505) already uses both Ice spells, Drain and Muddle.
# Keep the chapter loadouts and the spells offered at the next infusion together.
NARSHE = (FIRE, BOLT, trials.POISON, trials.BIO, CURE, ICE, ICE2, DRAIN, MUDDLE)
FACTORY = (FIRE2, SLOW, RASP)
INFIRMARY = (CURE2, HASTE, SAFE, SHELL)
LAST = (FIRE3, ICE3, BOLT2, BOLT3, *INFIRMARY)

RED, GREEN, BLUE, YELLOW, PURPLE, WHITE = 0x20, 0x40, 0x80, 0x60, 0xA0, 0xE0        # of a flash
FROM_BOTH = FROM_LEFT, FROM_RIGHT
KINDS = {                               # the tubes it comes from, and its light
    **dict.fromkeys((FIRE, FIRE2, FIRE3), ((FROM_LEFT,), RED)), **dict.fromkeys((ICE, ICE2, ICE3), ((FROM_RIGHT,), BLUE)),
    SLOW: ((FROM_RIGHT,), BLUE), RASP: ((FROM_RIGHT,), PURPLE),
    **dict.fromkeys((BOLT, BOLT2, BOLT3), (FROM_BOTH, YELLOW)), DRAIN: (FROM_BOTH, PURPLE), CURE2: (FROM_BOTH, GREEN),
}
SECOND, THIRD = (FIRE2, ICE2, BOLT2), (FIRE3, ICE3, BOLT3)


def runs_into_him(s, sources, light, hard=0, backward=False):
    """What the tubes have runs down the cables into the flask in his hand, and out of that into him. hard: how often it
    surges. backward: it runs out of him, and there is nothing to inject."""
    s.move(LEADER, face(RIGHT if sources == (FROM_RIGHT,) else LEFT), rest(5))
    s.do(SOUND, 0x50)
    if not backward:
        s.flag(FILLS)
    for source in sources:
        s.flag(source)
    s.quarters(5)
    if backward:
        shocks(s, light)
    for _ in range(hard):
        s.do(0x58, 0xF3, SOUND, 0x51, 0x55, light)
        s.flag(OVERLOAD)
        s.quarters(3)
        s.do(0x58, 0)
        s.flag(OVERLOAD, False)
    if not backward:
        s.flag(FILLS, False)
    for source in sources:
        s.flag(source, False)
    if not backward:
        s.move(LEADER, rest(4), face(DOWN), rest(6))
        s.flag(EMPTIES)
        s.quarters(2)
        shocks(s, light)
        s.flag(EMPTIES, False)
    s.do(0x55, WHITE, SOUND, 0x8D)
    s.move(LEADER, rest(8), face(DOWN), rest(6))


def shocks(s, light):
    s.do(0x55, light, 0x58, 0xF2)
    s.move(LEADER, pose(SHOCKED), rest(8))
    s.do(0x58, 0)
    s.move(LEADER, pose(KNEELS), rest(12))


def transfer(s, spell, *others):
    sources, light = KINDS[spell]
    runs_into_him(s, sources, light, 1 if spell in SECOND else 2 if spell in THIRD else 0)
    learns(s, spell, *others)


def learns(s, spell, *others):
    for one in (spell, *others):
        teach(s, one)
    names = [NAMES[one] for one in (spell, *others)]
    s.say('KEFKA learned %s!' % (', '.join(names[:-1]) + ' and ' + names[-1] if others else names[0]))
