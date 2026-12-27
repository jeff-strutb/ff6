"""kefka_common.py: what the scenes of Kefka's story share: people, poses, flags, and how a scene opens and ends."""
from itertools import product

from .event_writer import LEADER, LEFT, RIGHT, face, pose, rest

(PALACE, CAMP, CHOICE, LAB, WORKROOM, YARD, FLOOR, RESEARCH, OFFICE,
 PRISON, DISMANTLED, STUDY, BAY, INJECTION) = range(432, 446)  # the maps of these scenes
PALACE_ITSELF = 250                     # as the heroes know it
NOTHING = 0x5EB3                        # a script that only ends
AFTER_A_BATTLE = 0x5EA9                 # the game's own: goes on only if the battle was not lost

# ---- people and pictures ----

KEFKA = 0x0F
(IS_SOLDIER, IS_LEO, IS_KEFKA, IS_GESTAHL, IS_GUARD, IS_SABIN, IS_FISH, IS_RETURNER, IS_MOOGLE,
 IS_OF_NARSHE, IS_TERRA, IS_CID, IS_FIRE) = (
    (0x0E, 1), (0x10, 0), (0x15, 3), (0x16, 3), (0x3E, 2), (0x05, 0), (0x3A, 4), (0x1E, 1), (0x0A, 5),
    (0x34, 1), (0x00, 2), (0x2F, 3), (0x70, 6))
BURNS = 1, 1, 3, 2, 0, 0, 0, 0           # how the original's fires are drawn: four pictures by the clock
KNEELS, SHOCKED, BOWS, BOWS_AWAY, LIES = 0x09, 0x1F, 0x20, 0x21, 0x28
LAUGHS = pose(0x1D) + rest(1) + pose(0x1E) + rest(1)
# For those whose pictures have only steps: Cid, Gestahl, the guards, whoever is of Narshe, the Returners.
STARTS = face(LEFT) + rest(1) + face(RIGHT) + rest(1) + face(LEFT) + rest(1) + face(RIGHT) + rest(2)
SOUND, FAMOUS_LAUGH = 0xF4, 0xCD
SONG, SONG_DIES_AWAY = 0xF0, 0xF2       # the second within a time
NO_SONG, KEFKAS_THEME = 0, 0x16

# ---- event flags ----

NO_DASH, NO_MENU, NO_BATTLES, SONG_HELD = 0x1C1, 0x1C2, 0x1CD, 0x1CC
FACES, BUTTON_A = 0x1B0, 0x1B4
PRESENT = 0x3FE                         # everybody on these maps

# Of the infusions; src/field/infusion.c looks at them. The chair is parked on the upper walkway unless it is out in the aisle, at (10, 15), or gone.
# The flask in somebody's hand FILLS and EMPTIES. In the room where he is injected, and in his
# hidden chamber, FROM_LEFT is what runs through the tube, and with OVERLOAD it races.
FROM_LEFT, FROM_RIGHT, _, OVERLOAD, MEMORY, CHAIR_OUT, CHAIR_GONE, FILLS, EMPTIES = range(0x70, 0x79)
# GENTLE: the current is green. DARK: the lights of the hall stay low; in his chamber the current is purple. BACKWARD: it
# runs from the chair to the tubes. In the hall that is taken down: he has the chair in tow, and what he has found of the rest.
GENTLE, DARK, BACKWARD, IN_TOW, LEFT_CABLE, RIGHT_CABLE, RUNIC = range(0x60, 0x67)
RIG_FLAGS = *range(0x70, 0x79), *range(0x60, 0x67)
# In the bay where the Armors are given their power: the column is lit, the cables are off, the gate is open, and all is
# lost in the light of it. The current is FROM_LEFT.
COLUMN_LIT, CABLES_OFF, GATE_OPEN, DAYLIGHT = BAY_FLAGS = range(0x79, 0x7D)


def fade_out(s):
    s.do(0x97, 0x5C)


def fade_in(s):
    s.do(0x96, 0x5C)


def play_on(s):
    """The scene is over: the player leads again."""
    s.do(0x39, 0x3A)
    s.back()


def arrive(s, number, x, y, facing, name=False):
    s.map(number, x, y, facing, name)
    s.do(0x41, LEADER)


def ask_known(s, choices):
    """What he may say, by what he knows: (flag or None, answer, label)."""
    flags = [flag for flag, _, _ in choices if flag is not None]
    done = s.own_label()
    for known in product((True, False), repeat=len(flags)):
        other = s.own_label()
        for flag, on in zip(flags, known):
            s.when(flag, other, not on)
        there = dict(zip(flags, known))
        s.ask(None, *((answer, label) for flag, answer, label in choices if flag is None or there[flag]))
        s.label(other)
    s.label(done)
