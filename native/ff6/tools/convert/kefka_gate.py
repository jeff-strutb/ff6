"""kefka_gate.py: the fourth chapter's first part: what is left of the Espers' power, the Sealed Gate, and the cell.

At the Gate and at the cell everybody does and says what the original has, command for command. In between Kefka alone is
with the Espers, one after another (kefka_battles.py). It is he who leads there, and Terra or Locke where the original
is seen with their eyes.
"""
import struct

from . import (kefka_battles as fights, kefka_infusion as rig, kefka_room, kefka_slots, kefka_study as study,
               kefka_trials as trials, kefka_workrooms as rooms, story_choice)
from .btlgfx_enemies import SCENE_END, SCENE_SONG
from .event_writer import CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, IS_KEFKA, IS_SOLDIER, KEFKA, KNEELS, NO_DASH, NO_SONG, NOTHING, SHOCKED,
                           SONG, SONG_DIES_AWAY, SONG_HELD, SOUND, STUDY, fade_in, fade_out)

THE_GATE, THE_PALACE = 391, 250         # maps of the original's
KEFKA_NAME, KEFKAS_LEVEL = 0x29, 25
ALL_MAGIC_POINTS = 0x6D                 # event commands of our own (src/field/event_character_setup.c)
LEVEL, DEFEAT_LEADS_TO, FIGHT = 0xA4, 0xA5, 0x69
AS_ON_THE_MAP, AT_ONCE = 0x3F, 0xFF     # the background of a battle, and how it begins

SLOT = kefka_slots.GATE
LURED, CAUGHT, TOLD, LIFT_TAKEN, WORKMAN_GONE, SEEN_BY_LOCKE, SEEN_IN_FRONT = CHAPTER_FLAGS = SLOT.flags[:7]

# ---- the flasks (src/field/infusion.c) ----

NONE, EMPTY, RED, BLUE, GOLD, GREEN, PURPLE = range(7)
IN_HIS_HAND, IN_ONES_HAND, IN_ANOTHERS_HAND = 4, 5, 6       # the places before are on the floor
# What is in each he is given one after the other, the light in him, the flash, and the spell.
FLASKS = ((RED, 0x0F, rig.RED, rig.FIRE3), (BLUE, 0x1B, rig.BLUE, rig.ICE3), (GOLD, 0x07, rig.YELLOW, rig.BOLT2),
          (GOLD, 0x07, rig.WHITE, rig.BOLT3))
FLASKS_AT, BESIDE_HIM = (17, 17), (18, 14)
SONG_AT_VOLUME, SOFT = 0xEF, 0x90
EMPEROR_GESTAHL, WIND = 0x1B, 0x39

# ---- his chamber once more, and the room where he and Celes were given their magic ----

LAST_FLASKS, HER_FLASK = SLOT.maps[:2]
ONE, ANOTHER = 0x10, 0x11               # the soldiers in the chamber; src/field/infusion.c has the same
WORKMAN = 0x10
MAPS = (
    kefka_slots.Map(LAST_FLASKS, STUDY, 'flasks stand there',
                    ((*study.DOOR, IS_SOLDIER, UP, NOTHING), (*study.DOOR, IS_SOLDIER, UP, NOTHING))),
    kefka_slots.Map(HER_FLASK, study.HALL, 'her flask stands there', ((12, 12, IS_SOLDIER, UP, 'workman'),),
                    ((9, 17, 'flask 1'), (8, 16, 'flask 1'), (8, 18, 'flask 1'), (7, 16, 'flask 2'), (7, 18, 'flask 2'),
                     (6, 16, 'flask 3'), (5, 17, 'flask 3 from the left'), (6, 18, 'flask 3 from below'),
                     (16, 11, 'not yet back')),
                    lambda pack, record: rooms.build(pack, record, rooms.infusion_room_to_walk_in), 62),
)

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


# ---- the battles ----

THE_FIERCE_BATTLE = 0x33


def battles_of_its_own(pack, english):
    """Two scenes that only change the song: it breaks off when the fifth Esper goes, and another begins with the last."""
    size, _ = pack.shape('battle_scenes')
    for number, song in ((fights.BREAKS_OFF, 0), (fights.FIERCE_BATTLE, THE_FIERCE_BATTLE)):
        pack.put('battle_scenes', number, struct.pack('<H', pack.shape('scene_steps')[1]))
        pack.add('scene_steps', struct.pack('<B5xHB7x', SCENE_SONG, song, SCENE_END))


# ---- the scenes ----

def near(s):
    """A timer's script has to lie near the beginning."""
    s.label('dinner without him')
    s.go('dinner is over')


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
    s.go('at the gate')
    flasks_stand_there(s)
    s.label('at the gate')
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


def flask(s, place, kind):
    s.do(*kefka_slots.order(SLOT, 0, place | kind << 8))


def pours(s, into_it=False):
    s.do(*kefka_slots.order(SLOT, 1, into_it))


def flasks_stand_there(s):
    s.label('flasks stand there')
    for place, (kind, *_) in enumerate(FLASKS[:-1]):
        flask(s, place, kind)
    s.back()


def takes(s, one, there, n):
    """From beside the chair to where a flask stands, and back with it. The empty one goes to its place on the way."""
    to = FLASKS_AT[0] + n - BESIDE_HIM[0]
    before = n - 1
    s.move(one, speed(3), walk(DOWN, 2))
    if n:
        s.move(one, *steps(to - 1), face(DOWN), pose(0x10), rest(2))
        flask(s, there, NONE)
        flask(s, before, EMPTY)
        s.move(one, face(DOWN), rest(1), walk(RIGHT, 1))
    else:
        s.move(one, *steps(to))
    s.move(one, face(DOWN), pose(0x10), rest(2))
    flask(s, n, NONE)
    flask(s, there, FLASKS[n][0])
    s.move(one, face(DOWN), rest(1), *steps(-to), walk(UP, 2), face(RIGHT), rest(2))


def steps(across):
    return (walk(RIGHT if across > 0 else LEFT, abs(across)),) if across else ()


def injects(s, there, kind, light, flash, waves):
    """The flask goes over into his hand, and what is in it into his arm."""
    s.move(LEADER, face(LEFT), rest(3))
    flask(s, there, NONE)
    flask(s, IN_HIS_HAND, kind)
    s.move(LEADER, rest(3), face(RIGHT), rest(6))
    pours(s)
    s.do(SOUND, 0x50)
    kefka_room.light_through(s, IS_KEFKA[1], light, waves)
    s.move(LEADER, pose(SHOCKED), rest(3))
    s.do(0x55, flash, SOUND, kefka_room.LEARNS)


def gives_back(s, there):
    s.move(LEADER, face(LEFT), rest(2))
    flask(s, IN_HIS_HAND, NONE)
    flask(s, there, EMPTY)
    s.move(LEADER, rest(3))


def last_infusion(s):
    """In his own chamber, out of flasks: there is no Esper left to draw from."""
    s.map(LAST_FLASKS, 15, 14, DOWN)
    s.do(0x38, 0x41, LEADER, 0x78, LEADER, 0x78, ONE, 0x78, ANOTHER)
    s.move(LEADER, put(*study.CHAIR), face(DOWN), rest(1))
    s.do(SONG_AT_VOLUME, EMPEROR_GESTAHL, SOFT)
    fade_in(s)
    s.quarters(4)
    s.move(LEADER, face(LEFT), rest(8), face(DOWN), rest(6), face(LEFT))
    # What they carry is not to be seen before they are.
    s.move(ONE, speed(2), walk(UP, 1))
    flask(s, IN_ONES_HAND, FLASKS[-1][0])
    s.move(ONE, walk(UP, 3), walk(RIGHT, 6), face(DOWN), rest(2), wait=False)
    s.frames(64)
    s.move(ANOTHER, speed(2), walk(UP, 1))
    flask(s, IN_ANOTHERS_HAND, GREEN)
    s.move(ANOTHER, walk(UP, 2), walk(RIGHT, 1), face(RIGHT), wait=False)
    s.until_done(ONE)
    s.move(ONE, pose(0x10), rest(3))
    flask(s, IN_ONES_HAND, NONE)
    flask(s, 3, GOLD)
    s.move(ONE, face(DOWN), rest(3), speed(2), walk(LEFT, 2), walk(UP, 2), face(RIGHT))
    s.say("SOLDIER: That's every last drop, Sir. Everything we drew from the Espers before they…")
    s.say("KEFKA: Before they turned to Magicite! And those Returners walked off with it! With MY Magicite!")
    s.move(LEADER, face(UP), rest(8), face(LEFT))
    s.say("SOLDIER: There won't be any more after this, Sir. Not unless somebody opens the Sealed Gate.")
    s.say("KEFKA: Then somebody had BETTER open it!")
    s.ask(None, ("Give me the fire!", 'last fire'), ("Would you like some?", 'none for you'))
    s.label('none for you')
    s.move(ONE, pose(SHOCKED), rest(5), face(RIGHT))
    s.say("SOLDIER: M…me, Sir? No, thank you, Sir!")
    s.say("KEFKA: Good! It's all MINE!")
    s.label('last fire')
    for n, (kind, light, flash, spell) in enumerate(FLASKS):
        takes(s, ONE, IN_ONES_HAND, n)
        injects(s, IN_ONES_HAND, kind, light, flash, n + 1)
        if n == 1:
            s.move(LEADER, pose(KNEELS), rest(8), face(DOWN), rest(4))
        rig.learns(s, spell)
        if n == 0:
            s.say('KEFKA: Now the ice!')
        elif n == 1:
            s.say("SOLDIER: Sir! General Celes was given ONE flask! Just one!")
            s.move(LEADER, face(LEFT), rest(5))
            s.say("KEFKA: Did I tell you to stop!? Keep going!")
        elif n == 2:
            s.move(ONE, pose(SHOCKED), rest(4), face(RIGHT))
            s.say("SOLDIER: You're shaking, Sir!")
            s.say("KEFKA: MORE!!")
        gives_back(s, IN_ONES_HAND)
    s.quarters(3)
    s.move(LEADER, pose(KNEELS), rest(14), face(LEFT), rest(4))
    s.say("KEFKA: And that green one! Were you trying to hide it from me!?")
    s.move(ANOTHER, face(LEFT), rest(8), face(RIGHT), rest(2))
    s.say("SOLDIER: But, Sir, that's for the men in the infirmary!")
    s.say("KEFKA: Let them use bandages!")
    # The one makes room for the other.
    s.move(ONE, speed(2), walk(DOWN, 2), walk(RIGHT, 2), face(DOWN), pose(0x10), rest(2))
    flask(s, IN_ONES_HAND, NONE)
    flask(s, 3, EMPTY)
    s.move(ONE, face(LEFT))
    s.move(ANOTHER, speed(2), walk(UP, 1), walk(RIGHT, 3), walk(UP, 2), face(RIGHT), rest(3))
    injects(s, IN_ANOTHERS_HAND, GREEN, 0x17, rig.GREEN, 3)
    rig.learns(s, *rig.INFIRMARY)
    gives_back(s, IN_ANOTHERS_HAND)
    s.move(ANOTHER, speed(2), walk(DOWN, 2), walk(LEFT, 2), face(RIGHT))
    s.say("SOLDIER: That's the end of it, Sir. There's nothing left in them now but the dregs.")
    s.say("KEFKA: Then give me the dregs!")
    # He gets up himself, and pours together what is left in all of them.
    s.move(LEADER, speed(2), walk(DOWN, 3), walk(LEFT, 2), face(DOWN), pose(0x10), rest(2), wait=False)
    s.move(ANOTHER, rest(4), speed(2), walk(LEFT, 1), face(RIGHT), wait=False)
    s.until_done(LEADER)
    flask(s, 0, NONE)
    flask(s, IN_HIS_HAND, PURPLE)
    pours(s, True)
    s.move(LEADER, face(RIGHT), rest(2), speed(2), walk(RIGHT, 1), face(DOWN), pose(0x10), rest(3), face(RIGHT),
           walk(RIGHT, 1), face(DOWN), pose(0x10), rest(6), face(RIGHT), rest(8))
    s.move(LEADER, face(DOWN), rest(8))
    pours(s)
    s.do(SOUND, 0x50)
    kefka_room.light_through(s, IS_KEFKA[1], 0x0B, 4)
    s.move(LEADER, pose(SHOCKED), rest(6), face(DOWN))
    s.do(0x55, rig.PURPLE, SOUND, 0x8D)
    s.quarters(3)
    flask(s, IN_HIS_HAND, NONE)
    s.do(SOUND, kefka_room.CRASH, SONG_DIES_AWAY, 0x40)
    s.quarters(5)
    s.move(LEADER, face(UP), rest(10), face(RIGHT), rest(10), face(LEFT), rest(10))
    s.say("KEFKA: That's IT!? That's all there IS!?")
    s.say("SOLDIER: There isn't any more, Sir. Not in the whole world…")
    s.quarters(3)
    s.move(LEADER, face(DOWN), rest(4))
    s.say("KEFKA: Not in THIS world…")
    s.quarters(4)
    fade_out(s)
    s.do(0x39)


def gate(s, original):
    story_choice.narrate(s, "Beyond the Sealed Gate lies the world of the Espers. Only one person alive can open it.\f"
                            "The Emperor has let her go there. Kefka has only to follow…")
    s.label('once more at the gate')
    s.do(DEFEAT_LEADS_TO)
    s.to('beaten at the gate')
    heroes(s, TERRA, LOCKE, EDGAR, SABIN)
    flags(s, on=(0x468,), off=(0x46E, 0x46F, 0x470, 0x3FB, 0x3FF, 0x4FE))
    s.map(THE_GATE, 8, 21, UP)
    s.do(0x41, LEADER, 0x96)
    # Up to the point where he goes into battle, and from there until the Gate is open.
    s.do(original[0x139D0:0x13ABF])
    fight(s, fights.AT_THE_GATE, 0x7F)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    s.do(original[0x13AE3:0x13B66])
    fight(s, fights.GATE_OPENS, AT_ONCE)


def beaten(s, label, hint, question, again, on=(), off=()):
    """He is on his knees before the Gate, and knows what he will do the next time. on, off: whether it is shut."""
    s.label(label)
    kefka_leads(s)
    flags(s, on, (0x46E, 0x46F, 0x470, 0x3FB, 0x3FF, 0x4FE, *off))
    s.do(0x39)
    s.map(THE_GATE, 8, 19, UP)
    s.do(SONG, NO_SONG, SONG, WIND, 0x41, LEADER)
    s.move(LEADER, pose(KNEELS))
    fade_in(s)
    s.quarters(4)
    s.move(LEADER, face(DOWN), rest(5))
    s.say(hint)
    leaves = s.own_label()
    s.ask(question, ("Try again", again + ' again'), ("Leave", leaves))
    s.label(leaves)
    fade_out(s)
    s.go('back to the choice')
    s.label(again + ' again')
    fade_out(s)
    s.do(SONG, NO_SONG)


def with_the_espers(s):
    # Only Bahamut can end the sequence in a story defeat. A loss before then
    # restarts at Fenrir without repeating the infusion or the party battle.
    s.go('face the espers')
    beaten(s, 'beaten at the gate',
           "KEFKA: Ugh… Three against one! But I don't have to beat them. I only have to stay on my feet until that "
           "girl opens the Gate!",
           "Terra has not opened the Gate yet…", 'at the gate', on=(0x468,))
    s.go('once more at the gate')
    beaten(s, 'espers escaped',
           "KEFKA: Ugh… Fire for the wolf! Ice for the one that shakes the ground! Bolt for the bird!\f"
           "KEFKA: And I'd better Slow that healer down, before she can Cure herself!",
           "The Espers broke through…", 'the espers', off=(0x468,))
    s.label('face the espers')
    kefka_leads(s)
    s.map(THE_GATE, 8, 19, UP)
    s.do(DEFEAT_LEADS_TO)
    s.to('espers escaped')
    fight(s, fights.FIRST_ESPER, AT_ONCE)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    s.do(SONG, NO_SONG)
    s.quarters(3)
    # Those who opened the Gate see what becomes of him.
    heroes(s, TERRA, LOCKE, EDGAR, SABIN)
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
    s.move(LEADER, speed(2), walk(RIGHT, 5), walk(DOWN, 3), HIDE)
    s.quarters(4)
    s.move(CAMERA, speed(2), walk(UP, 6))
    s.quarters(4)
    fade_out(s)
    s.do(0x39)
