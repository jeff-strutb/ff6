"""kefka_gate.py: the fourth chapter's first part: what is left of the Espers' power, the Sealed Gate, and the cell.

At the Gate and at the cell everybody does and says what the original has, command for command. In between Kefka alone is
with the Espers, one after another (kefka_battles.py). It is he who leads there, and Terra or Locke where the original
is seen with their eyes.
"""
import struct

from . import kefka_battles as fights, kefka_infusion as rig, kefka_room, kefka_trials as trials, story_choice
from .event_writer import CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, pose, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, IS_KEFKA, KEFKA, KNEELS, LAUGHS, NO_DASH, RESEARCH, SHOCKED, SONG_HELD,
                           SOUND, arrive, fade_in, fade_out)

THE_GATE, THE_PALACE = 391, 250         # maps of the original's
KEFKA_NAME, KEFKAS_LEVEL = 0x29, 25
ALL_MAGIC_POINTS = 0x6D                 # event commands of our own (src/field/event_character_setup.c)
LEVEL, DEFEAT_LEADS_TO, FIGHT = 0xA4, 0xA5, 0x69
AS_ON_THE_MAP, AT_ONCE = 0x3F, 0xFF     # the background of a battle, and how it begins

EMPTY_TUBES = 0x67                      # the hall where the Espers were, after them
CHAPTER_FLAGS = range(0x67, 0x70)
WEST = 0x1F                             # the soldier at the switch (kefka_factory.RESEARCH_PEOPLE)

PICTURES = {0: (0, 2), 1: (1, 1), 3: (3, 4), 4: (4, 0), 5: (5, 0), 7: (7, 3), 8: (8, 3)}     # characters, and their palettes
TERRA, LOCKE, SHADOW, EDGAR, SABIN, STRAGO, RELM = PICTURES

KNOWN = (trials.FIRE, trials.BOLT, trials.POISON, trials.BIO, trials.CURE, rig.ICE, rig.FIRE2, rig.ICE2)


# ---- who is there ----

def heroes(s, *who):
    """A party of theirs, at Kefka's level. The first leads it."""
    story_choice.nobody(s)
    for one in who:
        picture, palette = PICTURES[one]
        s.do(0x7F, one, one, 0x40, one, one, LEVEL, one, KEFKAS_LEVEL, 0x3D, one, 0x3F, one, 1, 0x37, one, picture,
             0x43, one, palette)
    s.do(0x3C, *who, *(0xFF,) * (4 - len(who)), 0x46, 1, 0x45, 0x47)


def kefka_is_himself(s):
    """His figures: the original's own scenes make another fighter of him."""
    s.do(0x40, KEFKA, trials.KEFKA_FIGURES, 0x7F, KEFKA, KEFKA_NAME, LEVEL, KEFKA, KEFKAS_LEVEL, ALL_MAGIC_POINTS, KEFKA)


def kefka_leads(s):
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    kefka_is_himself(s)


def fight(s, battle, how=AS_ON_THE_MAP):
    """The picture is dark afterwards."""
    s.do(0x88, KEFKA, 0, 0, 0x8B, KEFKA, 0x7F, 0x8C, KEFKA, 0x7F)
    s.do(FIGHT, 0, how, struct.pack('<H', battle))
    s.call(AFTER_A_BATTLE)


def flags(s, on=(), off=()):
    for number in on:
        s.flag(number)
    for number in off:
        s.flag(number, False)


# ---- the scenes ----

def beginning(s, original):
    from . import kefka_ruse, kefka_thamasa     # which need what is above

    s.label('gate chapter')
    story_choice.introduce(s, "The Espers in Vector are gone. What the machines drew from them while they "
                              "lived is all that's left…")
    kefka_leads(s)
    for spell in KNOWN:
        kefka_room.teach(s, spell)
    flags(s, off=(SONG_HELD, NO_DASH, *rig.FLAGS, *CHAPTER_FLAGS))
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    last_infusion(s)
    gate(s, original)
    with_the_espers(s)
    cell(s, original)
    kefka_ruse.beginning(s, original)
    kefka_thamasa.beginning(s, original)


def last_infusion(s):
    flags(s, on=(EMPTY_TUBES, rig.CHAIR_OUT))
    arrive(s, RESEARCH, 10, 15, DOWN)
    s.below = True
    fade_in(s)
    s.quarters(3)
    s.say("SOLDIER: That's every last drop, sir. Everything we drew from the Espers before they…")
    s.move(LEADER, face(LEFT))
    s.say("KEFKA: Before they WHAT?")
    s.say("SOLDIER: …Before they turned to stone, sir.")
    s.say("KEFKA: And those Returners walked off with the stones! With MY stones!")
    s.move(LEADER, face(UP), rest(8), face(DOWN))
    s.say("SOLDIER: There won't be any more after this, sir. Not unless somebody opens the Sealed Gate.")
    s.say("KEFKA: Then somebody had BETTER open it!")
    s.ask(None, ("Give me the fire!", 'last fire'), ("Is there any left for you?", 'none for you'))
    s.label('none for you')
    s.say("SOLDIER: For me, sir? No, thank you, sir!")
    s.say("KEFKA: Good! I wasn't offering.")
    s.label('last fire')
    s.move(WEST, pose(0x10), rest(5), face(LEFT))
    rig.transfer(s, rig.FIRE3)
    s.say("KEFKA: Hot! Hot, hot, HOT!!\fKEFKA: …Something cold!")
    s.move(WEST, face(RIGHT), pose(0x10), rest(5), face(RIGHT))
    rig.transfer(s, rig.ICE3)
    s.say("SOLDIER: Sir, your hair's frozen.")
    s.say("KEFKA: Then THAW it! Both sides! Together!")
    s.move(WEST, pose(SHOCKED), rest(5), face(UP), pose(0x10), rest(5), face(LEFT))
    rig.transfer(s, rig.BOLT2)
    s.say("SOLDIER: The leads are glowing, sir!")
    s.say("KEFKA: Did I say STOP?")
    rig.transfer(s, rig.BOLT3)
    s.quarters(4)
    s.move(LEADER, pose(KNEELS), rest(14), face(LEFT))
    s.say("KEFKA: …And what's THAT? The green one, at the back.")
    s.say("SOLDIER: Healing, mostly, sir. We weren't sure you'd be interested.")
    s.say("KEFKA: I just set fire to myself! Of COURSE I'm interested!")
    s.flag(rig.GENTLE)
    rig.transfer(s, rig.CURE2, rig.HASTE, rig.SLOW, rig.SAFE, rig.SHELL)
    s.flag(rig.GENTLE, False)
    s.say("SOLDIER: That's the end of it, sir. There's nothing in the tubes now but the dregs.")
    s.say("KEFKA: Then I'll have the dregs!")
    s.flag(rig.DARK)
    rig.transfer(s, rig.DRAIN)
    s.do(SOUND, 0x15)
    s.quarters(6)
    s.say("One after another, the lights on the tubes go out.")
    s.move(LEADER, face(LEFT), rest(12), face(RIGHT), rest(12), face(UP), rest(12))
    s.say("KEFKA: …That's IT? That's all there IS?")
    s.say("SOLDIER: In the whole world, sir.")
    s.quarters(3)
    s.move(LEADER, face(DOWN))
    s.say("KEFKA: Not in the whole world. There's a gate.")
    s.quarters(4)
    s.below = False
    fade_out(s)
    flags(s, off=(EMPTY_TUBES, rig.CHAIR_OUT, rig.DARK))


def gate(s, original):
    story_choice.narrate(s, "Beyond the Sealed Gate lies the world of the Espers. Only one person alive can open it.\f"
                            "The Emperor has let her go there. Kefka has only to follow…")
    heroes(s, TERRA, LOCKE, EDGAR, SABIN)
    flags(s, on=(0x468,), off=(0x46E, 0x46F, 0x470, 0x3FB, 0x3FF, 0x4FE))
    s.map(THE_GATE, 8, 21, UP)
    s.do(0x41, LEADER, 0x96)
    # Up to the point where he goes into battle, and from there until the Gate is open.
    s.do(original[0x139D0:0x13ABF])
    fight(s, fights.AT_THE_GATE, 0x7F)
    s.do(original[0x13AE3:0x13B66])
    fight(s, fights.GATE_OPENS, AT_ONCE)


def with_the_espers(s):
    kefka_leads(s)
    s.map(THE_GATE, 8, 19, UP)
    fight(s, fights.FIRST_ESPER, AT_ONCE)
    fight(s, fights.FLATTENED, AT_ONCE)


def cell(s, original):
    """He is where the heroes find him. What comes of it is in kefka_ruse.py."""
    s.do(0xF2, 0x40)
    s.quarters(8)
    heroes(s, LOCKE)
    flags(s, on=(0x62F, 0x13B), off=(0x62C, 0x62D, 0x62E, 0x630, 0x634, 0x636))
    s.map(THE_PALACE, 76, 57, UP)
    s.do(0x41, LEADER)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 1))
    s.do(original[0x283F4:0x2848F])
    s.do(0x38)
    s.move(LEADER, speed(2), walk(RIGHT, 5), walk(DOWN, 2), HIDE)
    s.quarters(4)
    s.move(CAMERA, speed(2), walk(UP, 6))
    s.quarters(4)
    fade_out(s)
    s.do(0x39)
