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

KNOWN = rig.NARSHE + rig.FACTORY


# ---- who is there ----

def heroes(s, *who):
    """A party of theirs, at Kefka's level. The first leads it."""
    story_choice.nobody(s)
    for one in who:
        picture, palette = PICTURES[one]
        s.do(0x7F, one, one, 0x40, one, one, LEVEL, one, KEFKAS_LEVEL, 0x3D, one, 0x3F, one, 1, 0x37, one, picture,
             0x43, one, palette)
    s.do(0x3C, *who, *(0xFF,) * (4 - len(who)), 0x46, 1, 0x45, 0x47)


def kefka_leads(s):
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    # leads() has already created and seated him. Another $40 clears his party
    # when the field objects are saved on the way into the battle.
    s.do(LEVEL, KEFKA, KEFKAS_LEVEL, ALL_MAGIC_POINTS, KEFKA)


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

    s.label('gate menu')
    # Saves made before the stops were added have only the completion bit.
    for bit in (story_choice.GATE, story_choice.THAMASA_REACHED):
        s.when(story_choice.CHAPTERS_WON + bit, 'all gate stops')
    s.when(story_choice.CHAPTERS_WON + story_choice.CELL_REACHED, 'gate stops')
    s.go('gate chapter')
    first = ('From the beginning', 'gate chapter')
    prison = ('The prison', 'resume cell')
    cancel = ('(Never mind)', 'stays')
    s.label('gate stops')
    s.ask(None, first, prison, cancel)
    s.label('all gate stops')
    s.ask(None, first, prison, ('Thamasa', 'resume thamasa'), cancel)

    for label, text, scene in (
        ('resume cell', "Vector lies in ruins. The Emperor has invited the Returners to dinner…", 'ruse begins'),
        ('resume thamasa', "Dinner is over. The Emperor has one last errand for Kefka…", 'to thamasa'),
    ):
        s.label(label)
        story_choice.introduce(s, text)
        prepare(s, KNOWN + rig.LAST)
        s.go(scene)

    s.label('gate chapter')
    story_choice.introduce(s, "The Espers in Vector are gone. What the machines drew from them while they "
                              "lived is all that's left…")
    prepare(s, KNOWN)
    last_infusion(s)
    gate(s, original)
    with_the_espers(s)
    cell(s, original)
    s.do(0x76, story_choice.CELL_REACHED)
    kefka_ruse.beginning(s, original)
    s.do(0x76, story_choice.THAMASA_REACHED)
    s.label('to thamasa')
    kefka_thamasa.beginning(s, original)


def prepare(s, spells):
    kefka_leads(s)
    for spell in spells:
        kefka_room.teach(s, spell)
    flags(s, off=(SONG_HELD, NO_DASH, *rig.FLAGS, *CHAPTER_FLAGS))
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')


def last_infusion(s):
    flags(s, on=(EMPTY_TUBES, rig.CHAIR_OUT))
    arrive(s, RESEARCH, 10, 15, DOWN)
    s.below = True
    fade_in(s)
    s.quarters(3)
    s.say("SOLDIER: That's every last drop, Sir. Everything we drew from the Espers before they…")
    s.move(LEADER, face(LEFT))
    s.say("KEFKA: Before they turned to Magicite! And those Returners walked off with it! With MY Magicite!")
    s.move(LEADER, face(UP), rest(8), face(DOWN))
    s.say("SOLDIER: There won't be any more after this, Sir. Not unless somebody opens the Sealed Gate.")
    s.say("KEFKA: Then somebody had BETTER open it!")
    s.ask(None, ("Give me the fire!", 'last fire'), ("Would you like some?", 'none for you'))
    s.label('none for you')
    s.say("SOLDIER: M…me, Sir? No, thank you, Sir!")
    s.say("KEFKA: Good! It's all MINE!")
    s.label('last fire')
    s.move(WEST, pose(0x10), rest(5), face(LEFT))
    rig.transfer(s, rig.FIRE3)
    s.say('KEFKA: Now the ice!')
    s.move(WEST, face(RIGHT), pose(0x10), rest(5), face(RIGHT))
    rig.transfer(s, rig.ICE3)
    s.say("SOLDIER: Sir! The gauge is past the limit!")
    s.move(LEADER, rest(8))
    s.say("KEFKA: Did I tell you to stop!? Keep going!")
    s.move(WEST, pose(SHOCKED), rest(5), face(UP), pose(0x10), rest(5), face(LEFT))
    rig.transfer(s, rig.BOLT2)
    s.say("SOLDIER: The cables are red hot, Sir!")
    s.say("KEFKA: MORE!!")
    rig.transfer(s, rig.BOLT3)
    s.quarters(4)
    s.move(LEADER, pose(KNEELS), rest(14), face(LEFT))
    s.say("KEFKA: And that green one in the back! Were you trying to hide it from me!?")
    s.say("SOLDIER: But, Sir, that's for the men in the infirmary!")
    s.say("KEFKA: Let them use bandages!")
    s.flag(rig.GENTLE)
    rig.transfer(s, *rig.INFIRMARY)
    s.flag(rig.GENTLE, False)
    s.say("SOLDIER: That's the end of it, Sir. There's nothing in the tubes now but the dregs.")
    s.say("KEFKA: Then give me the dregs!")
    s.flag(rig.DARK)
    rig.runs_into_him(s, rig.FROM_BOTH, rig.PURPLE)
    s.do(SOUND, 0x15)
    s.quarters(6)
    s.move(LEADER, face(LEFT), rest(12), face(RIGHT), rest(12), face(UP), rest(12))
    s.say("KEFKA: That's IT!? That's all there IS!?")
    s.say("SOLDIER: There isn't any more, Sir. Not in the whole world…")
    s.quarters(3)
    s.move(LEADER, face(DOWN))
    s.say("KEFKA: Not in THIS world…")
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
    # Only Bahamut can end the sequence in a story defeat. A loss before then
    # restarts at Fenrir without repeating the infusion or the party battle.
    s.go('face the espers')
    s.label('espers escaped')
    s.map(story_choice.CHOICE, 8, 6, DOWN)
    s.do(0x42, story_choice.THE_LEAD, 0x42, story_choice.KEFKA_HERE, 0x42, LEADER)
    fade_in(s)
    s.ask("The Espers broke through…", ("Try again", 'retry espers'), ("Leave", 'back to the choice'))
    s.label('retry espers')
    fade_out(s)
    s.label('face the espers')
    kefka_leads(s)
    s.map(THE_GATE, 8, 19, UP)
    s.do(DEFEAT_LEADS_TO)
    s.to('espers escaped')
    fight(s, fights.FIRST_ESPER, AT_ONCE)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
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
