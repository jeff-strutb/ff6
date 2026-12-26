"""kefka_crown.py: the first chapter of Kefka's story: how he talks Cid into building the Slave Crown, puts it on Terra,
and teaches her to kill in the arena.

The crown is a machine and no magic: the headband of a Magitek Armor's pilot with its current turned round. The crowning
and the burning of the soldiers are the original's own scenes, which Terra remembers later, and the chapter ends in the
opening of the game, with her on the way to Narshe. Its maps are the research facility, the factory and the roof of the
Imperial castle once more, with other people on them.
"""
import struct

from . import kefka_infusion as rig, kefka_arena as arena, kefka_trials as trials, story_choice
from .event_writer import DOWN, DOWN_LEFT, HIDE, LEADER, LEFT, RIGHT, SHOW, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, BOWS, FACTORY, FAMOUS_LAUGH, IS_CID, IS_GESTAHL, IS_GUARD, IS_KEFKA,
                           IS_SOLDIER, IS_TERRA, KEFKA, LAB, LAUGHS, NO_DASH, NOTHING, PALACE_ITSELF, SHOCKED,
                           SONG_HELD, SOUND, YARD, arrive, fade_in, fade_out)
from .kefka_room import SPELLS_ROW

CHAPTER = 1                             # its number for story_choice.CHAPTERS

TERRA, TERRA_NAME = 0x00, 0x00
KEFKA_NAME = 0x29
HAMMER, ARMOR_STEP, CRASH = 0x99, 0x99, 0xBB
WHITE, BLUE = 0xE0, 0x80                # flashes
# Cid's pictures have no other poses than his steps.
STEPS_RIGHT = 0x46, 0x48
STARTS = face(LEFT) + rest(1) + face(RIGHT) + rest(1) + face(LEFT) + rest(1) + face(RIGHT) + rest(2)
YARD_GROUND = 20

# ---- the original's own scripts, by their places ----

CROWNING_OPENS, CROWNING_SPEAKS, CROWNING_ENDS = 0x2A44F, 0x2A464, 0x2A4B2
BURNING, BURNING_ENDS = 0x2A4B3, 0x2A4DB
ESPERS_MOVE, ESPERS_MOVE_ENDS = 0x27A1D, 0x27A5F
NEW_PARTY, NEW_PARTY_ENDS = 0x5E34, 0x5E7E          # Terra, Wedge and Vicks in their Armor
ON_THE_CLIFF = 0x298EC
CROWNING_PLACE = 112, 49
KEFKA_THERE, TERRA_THERE = 0x1A, 0x1D

# ---- the research facility: its first twelve are the original's, the Espers and the glass before them ----

ESPERS = 6
CID = 0x10 + 2 * ESPERS
SUBJECT = CID + 1
LAB_PEOPLE = ((10, 11, IS_CID, UP, NOTHING), (4, 14, IS_TERRA, RIGHT, NOTHING))

# ---- the factory ----

BUILDER = 0x10
FACTORY_PEOPLE = (42, 32, IS_CID, RIGHT, NOTHING),

# ---- the roof of the castle ----

(GESTAHL, GUARD_LEFT, GUARD_RIGHT, FIRST_SOLDIER, *_, TERRA_HERE, CID_HERE, GUARD_1, GUARD_2, ARMOR, VICKS, WEDGE
 ) = range(0x10, 0x20)
SOLDIERS = range(FIRST_SOLDIER, TERRA_HERE)
SOLDIER_PLACES = (13, 13), (13, 14), (12, 13), (12, 14), (11, 13), (11, 14)
YARD_PEOPLE = (
    (15, 10, IS_GESTAHL, DOWN, NOTHING), (14, 10, IS_GUARD, DOWN, NOTHING), (16, 10, IS_GUARD, DOWN, NOTHING),
    *((x, y, IS_SOLDIER, RIGHT, NOTHING) for x, y in SOLDIER_PLACES),
    (15, 14, IS_TERRA, LEFT, NOTHING), (20, 14, IS_CID, LEFT, NOTHING),
    (19, 13, IS_GUARD, LEFT, NOTHING), (20, 13, IS_GUARD, LEFT, NOTHING),
    (20, 14, IS_SOLDIER, LEFT, NOTHING), (9, 14, IS_SOLDIER, RIGHT, NOTHING), (11, 14, IS_SOLDIER, RIGHT, NOTHING),
)
IN_ARMOR, EMPTY_ARMOR = 0xC0, 0x40


def flash(s, colour=BLUE):
    s.do(0x55, colour)


def kefka(s, text):
    s.say('KEFKA: ' + text)


def cid(s, text):
    s.say('CID: ' + text)


def beginning(s, original):
    s.label('crown')
    story_choice.introduce(s, "Deep beneath Vector, Cid studies the power of the Espers…\nKefka has another use for it.")
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(0xA4, KEFKA, arena.KEFKA_LEVEL)
    for _ in range(arena.POTIONS):
        s.do(0x80, trials.POTION)
    s.do(0xA3, SPELLS_ROW, trials.CURE)
    s.do(0x68, KEFKA, arena.KNIFE)
    s.flag(SONG_HELD, False)
    s.flag(NO_DASH, False)
    s.do(0xA5)
    s.to('back to the choice')
    talk_with_cid(s)
    making(s)
    crowning(s, original)
    first_infusion(s)
    in_the_arena(s)
    the_armor(s, original)
    to_narshe(s, original)

    s.label('lab opens')
    s.do(0x42, SUBJECT)
    s.do(0x60, 0x0E, 0x0C)
    for esper in range(0x10, 0x10 + ESPERS):
        s.do(0x78, esper)
    s.do(original[ESPERS_MOVE:ESPERS_MOVE_ENDS])
    s.back()
    s.label('factory opens')
    s.back()
    s.label('yard opens')
    s.do(0x42, CID_HERE, 0x42, GUARD_1, 0x42, GUARD_2, 0x42, ARMOR, 0x42, VICKS, 0x42, WEDGE)
    s.back()


# ---- the promise ----

def refused(s, there, *words):
    """Cid turns away, and Kefka tries once more from the same question on."""
    for text in words:
        cid(s, text)
    s.move(CID, face(UP), rest(8))
    s.move(LEADER, face(DOWN), rest(6))
    kefka(s, 'Oops! Let\'s try the soft sell…')
    s.move(LEADER, rest(4), face(UP), rest(4))
    s.move(CID, face(DOWN), rest(3))
    s.go(there)


def talk_with_cid(s):
    s.below = True                      # they stand high in the picture
    arrive(s, LAB, 10, 21, UP, name=True)
    fade_in(s)
    s.quarters(9)                       # the place's name has the window for as long
    s.move(LEADER, speed(2), walk(UP, 8), rest(3))
    s.move(CID, rest(2), face(DOWN), rest(3))
    cid(s, 'Kefka! What are you doing down here?')
    kefka(s, "Just one more treatment, Cid. All I got out of the last one was Cure!")
    cid(s, "You nearly died! I'll never put you in that chair again.")
    kefka(s, "Then how come the girl can use Fire?")
    cid(s, "Terra? I never gave her a drop of magic. She was BORN with it.")
    s.move(LEADER, face(LEFT), rest(9), face(UP))
    kefka(s, "…How terribly unfair.")
    kefka(s, 'I hear one of your Espers got loose.')
    cid(s, "Three men are still in the infirmary. One of them's my assistant.")
    kefka(s, 'And the next time it gets loose?')
    s.move(CID, face(UP), rest(10), face(DOWN), rest(3))
    cid(s, '……I\'ll make the tubes stronger.')
    s.label('first question')
    s.ask(None, ('They\'re too dangerous!', 'too dangerous'), ('Then kill them all!', 'kill them'))
    s.label('kill them')
    kefka(s, 'Then kill them all!')
    refused(s, 'first question', 'Kill them!? After all the trouble we had catching them?')

    s.label('too dangerous')
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(UP), rest(2))
    kefka(s, 'Tubes! Chains! Why fool around with all that junk? Get hold of their MINDS!')
    cid(s, 'Their minds? Hmmm…')
    kefka(s, 'That cute little headband your pilots wear…')
    cid(s, 'It carries the pilot\'s orders to the Armor. That\'s all it does.')
    kefka(s, 'And that day it shorted out? The Armor threw up its arm, and so did the pilot!')
    s.move(CID, STARTS, face(DOWN), rest(2))
    cid(s, 'That was an accident! The current ran the wrong way.\fI had to pull the plug!')
    kefka(s, 'Presto! The machine gives the orders!\nPut a few jewels on it…')
    s.move(CID, face(UP), rest(10), face(DOWN), rest(4))
    cid(s, "Reverse the current…\nWhy, it wouldn't even be able to cry out!")
    s.label('second question')
    s.ask(None, ('Are chains any better?', 'any better'), ('Who cares?', 'who cares'))
    s.label('who cares')
    kefka(s, 'They\'re only Espers! Who cares?')
    refused(s, 'second question', 'I do! They\'re my life\'s work!')

    s.label('any better')
    kefka(s, 'Listen, Cid. What do you hear?')
    s.do(SOUND, CRASH, 0x58, 0xF6)
    s.quarters(2)
    s.do(0x58, 0)
    s.move(CID, face(LEFT), rest(8), face(RIGHT), rest(8), face(DOWN), rest(3))
    kefka(s, "No more chains. No more struggling. Isn't that what you want, Cid?")
    s.quarters(4)
    cid(s, "I could take the clamps off…")
    s.move(CID, rest(8), STARTS, face(DOWN), rest(2))
    cid(s, 'Wait. What about the girl?')
    kefka(s, 'What girl?')
    cid(s, 'You know perfectly well who! The girl the Emperor brought back.\f'
           'If the crown works on them, it\'ll work on her, too.')
    s.label('third question')
    s.ask(None, ('I\'d never harm her!', 'never harm her'), ('She\'s dangerous, too!', 'dangerous too'))
    s.label('dangerous too')
    kefka(s, 'Well, she\'s dangerous, too!')
    refused(s, 'third question', 'She\'s never hurt anybody!\nIf this is about her, the answer is no!')

    s.label('never harm her')
    s.move(LEADER, pose(SHOCKED), rest(5), face(UP), rest(2))
    kefka(s, 'Harm that sweet little girl? ME!? I\'d never touch a hair on her head!')
    s.move(CID, speed(1), walk(DOWN, 1), rest(4))
    cid(s, 'Swear it.')
    s.quarters(4)
    kefka(s, 'I swear!\nIt\'s only for the Espers!')
    s.quarters(3)
    cid(s, '……All right. I\'ll build it.')
    s.do(0x78, CID)
    s.move(CID, speed(2), walk(UP, 1), walk(RIGHT, 9), wait=False)
    s.quarters(8)
    s.move(LEADER, face(DOWN), rest(8))
    kefka(s, 'He wants it worse than I do!')
    s.move(LEADER, LAUGHS * 5, face(DOWN))
    fade_out(s)
    s.until_done(CID)


# ---- the making of it ----

def works(s, blows):
    """Cid at his work: hammer and sparks."""
    s.move(BUILDER, face(RIGHT), rest(3))
    for _ in range(blows):
        s.move(BUILDER, pose(STEPS_RIGHT[0]), rest(3))
        s.do(SOUND, HAMMER)
        flash(s)
        s.move(BUILDER, pose(STEPS_RIGHT[1]), rest(3), face(RIGHT), rest(3))


def later(s):
    fade_out(s)
    s.quarters(5)
    fade_in(s)


def making(s):
    s.label('making begins')
    s.map(FACTORY, 40, 32, DOWN, name=True)
    s.do(0x42, LEADER)
    fade_in(s)
    s.quarters(8)
    works(s, 3)
    cid(s, 'There! Now, if I reverse the current…')
    later(s)
    works(s, 2)
    s.do(SOUND, CRASH)
    flash(s, WHITE)
    s.move(BUILDER, STARTS, face(RIGHT), rest(3))
    cid(s, 'Too much! I\'ll ruin another…')
    later(s)
    works(s, 3)
    s.move(BUILDER, rest(6), face(DOWN), rest(8))
    cid(s, 'It\'s finished.')
    s.quarters(4)
    cid(s, '……Kefka…')
    s.move(LEADER, put(40, 28), face(DOWN), SHOW, rest(1))
    s.do(0x41, LEADER)
    s.move(LEADER, speed(3), walk(DOWN, 4), face(RIGHT), rest(2))
    s.move(BUILDER, face(LEFT), rest(3))
    kefka(s, 'Is that it?\nGive it to me!')
    s.move(BUILDER, speed(1), walk(LEFT, 1), rest(4))
    cid(s, 'Be careful with it! A child could lift it off.')
    kefka(s, 'And who would DARE?')
    cid(s, 'And, Kefka…\nRemember what you swore.')
    s.move(LEADER, face(UP), rest(8))
    kefka(s, 'Every word!')
    s.move(LEADER, speed(3), walk(UP, 4), HIDE, wait=False)
    s.quarters(5)
    s.move(BUILDER, face(DOWN), rest(12))
    fade_out(s)
    s.until_done(LEADER)
    s.below = False


# ---- the crown ----

def crowning(s, original):
    """In the palace's own room, with the original's people and moves."""
    s.label('crowning begins')
    s.do(0xF0, 0)
    s.map(PALACE_ITSELF, *CROWNING_PLACE, UP)
    s.do(0x42, LEADER, 0x45, 0x38, 0xF1, 0x1B, 0x40)
    s.do(original[CROWNING_OPENS:CROWNING_SPEAKS])
    s.move(TERRA_THERE, face(UP), rest(1))
    s.move(KEFKA_THERE, face(DOWN), rest(1))
    s.bare = True                       # as the original's words here
    s.do(0x59, 4, 0x5C)
    s.quarters(3)
    s.say('GIRL: What\'s that…?')
    kefka(s, 'A present!\nHold still, now…')
    s.move(TERRA_THERE, pose(SHOCKED), rest(4), face(UP), rest(2))
    s.say('GIRL: No… Please, don\'t!')
    s.bare = False
    s.move(TERRA_THERE, pose(BOWS), rest(6))
    s.do(original[CROWNING_SPEAKS + 3:CROWNING_ENDS], 0x5C, 0x39)


def first_infusion(s):
    s.flag(rig.CHAIR_OUT)
    s.flag(rig.DUMMY)
    arrive(s, LAB, 10, 15, DOWN)
    for who in range(0x10, CID + 1):
        s.do(0x42, who)
    s.do(0x41, SUBJECT)
    fade_in(s)
    s.below = True
    kefka(s, "Well, well! My old chair! And there's the dummy we used for target practice.")
    s.move(LEADER, face(RIGHT), rest(6), face(LEFT))
    kefka(s, "Now, my sweet, when I give the word, cast Fire.")
    s.label('old chair')
    s.ask(None, ("Reverse the current", 'reverse'), ("Read the chart", 'chart'),
          ("Examine the straps", 'straps'))
    s.label('chart')
    s.say("Magitek infusion No. 1\nSubject regained consciousness at 3:00 AM. Trials suspended.")
    s.go('old chair')
    s.label('straps')
    kefka(s, "Hee, hee… I remember THESE!\fI had to chew right through that one.")
    s.go('old chair')
    s.label('reverse')
    kefka(s, "Now, let's see you make a little fire.")
    s.quarters(3)
    s.move(SUBJECT, rest(10))
    kefka(s, "Oh, come now. Don't be stingy!")
    s.move(SUBJECT, pose(0x16), rest(6))
    rig.transfer(s, rig.FIRE)
    s.move(SUBJECT, pose(0x09))
    s.move(LEADER, face(RIGHT), rest(7), pose(0x16))
    s.flag(rig.TEST_FLAME)
    s.do(SOUND, 0x51, 0x55, 0x20)
    s.quarters(3)
    s.flag(rig.DUMMY, False)
    s.flag(rig.DUMMY_BURNT)
    s.quarters(2)
    s.flag(rig.TEST_FLAME, False)
    s.move(LEADER, face(RIGHT), rest(12), face(LEFT))
    kefka(s, "…Again!")
    fade_out(s)
    for flag in (rig.CHAIR_OUT, rig.DUMMY, rig.DUMMY_BURNT):
        s.flag(flag, False)
    s.below = False


# ---- the arena ----

def in_the_arena(s):
    s.label('arena begins')
    s.do(0x7F, TERRA, TERRA_NAME, 0x40, TERRA, TERRA, 0x3D, TERRA, 0x3F, TERRA, 1, 0x37, TERRA, IS_TERRA[0],
         0x43, TERRA, IS_TERRA[1], 0xA4, TERRA, arena.TERRA_LEVEL, 0x3C, KEFKA, TERRA, 0xFF, 0xFF, 0x46, 1, 0x45, 0x47)
    arrive(s, YARD, 16, 14, LEFT, name=True)
    fade_in(s)
    s.quarters(9)
    s.below = True                      # the Emperor stands at the top
    s.say('SOLDIER: Sir Kefka!\nThe men want to know if this is a drill.')
    kefka(s, 'Of course it is!\nDon\'t spoil it for them!')
    s.move(SOLDIERS[0], pose(BOWS), rest(6), face(RIGHT))
    s.say('SOLDIER: ……Yes, Sir.')
    s.do(0x78, CID_HERE)
    s.move(CID_HERE, SHOW, speed(3), walk(LEFT, 3), rest(1))
    s.do(0x41, CID_HERE)
    cid(s, 'Kefka! That\'s the girl!\nYou swore to me!')
    s.move(LEADER, face(RIGHT), rest(3))
    kefka(s, 'I swore it was only for the Espers. And what do you think SHE is?')
    s.move(CID_HERE, STARTS, face(LEFT), rest(4))
    cid(s, 'Get that thing off her!\nKefka!!')
    kefka(s, 'Get him out of here!')
    s.do(0x41, GUARD_1, 0x41, GUARD_2, 0x78, GUARD_1, 0x78, GUARD_2)
    s.move(GUARD_2, put(20, 14), speed(3), walk(LEFT, 2), rest(2), wait=False)
    s.move(GUARD_1, speed(3), walk(LEFT, 2), face(DOWN), rest(4))
    s.move(GUARD_1, speed(2), walk(RIGHT, 3), HIDE, wait=False)
    s.move(GUARD_2, speed(2), walk(RIGHT, 2), HIDE, wait=False)
    s.move(CID_HERE, speed(2), walk(RIGHT, 3), HIDE)
    s.quarters(3)
    s.move(LEADER, face(UP), rest(4))
    s.say('GESTAHL: Is she ready, Kefka?\nShow me!')
    kefka(s, 'Watch closely, my Emperor!')
    s.move(LEADER, rest(4))
    kefka(s, 'And YOU, my sweet!\nWhatever I do, you do!')
    # Let her copy the order before the first battle command.
    for direction in (DOWN, LEFT):
        s.move(LEADER, face(direction), rest(3))
        s.move(TERRA_HERE, face(direction), rest(5))
    s.move(SOLDIERS[0], pose(SHOCKED), rest(3), face(RIGHT), wait=False)
    s.do(0x69, 0, YARD_GROUND, struct.pack('<H', arena.ARENA))
    s.call(AFTER_A_BATTLE)
    for who in (KEFKA, TERRA):
        s.do(0x8B, who, 0x7F, 0x8C, who, 0x7F, 0x88, who, 0, 0)        # whole again


# ---- the Armor ----

def soldiers_gone(s):
    for soldier in SOLDIERS:
        s.do(0x42, soldier)


def the_armor(s, original):
    s.label('armor begins')
    arrive(s, YARD, 16, 14, UP)
    soldiers_gone(s)
    fade_in(s)
    s.quarters(4)
    s.say('GESTAHL: Extraordinary! She didn\'t even blink!')
    kefka(s, 'And that\'s without the Armor!')
    s.move(LEADER, face(RIGHT), rest(3))
    kefka(s, 'Bring it in!')
    s.do(0x44, ARMOR, IN_ARMOR, 0x78, ARMOR)
    s.move(ARMOR, SHOW, speed(2), walk(LEFT, 2), rest(4))
    s.do(0x41, ARMOR, 0x78, GUARD_1)
    s.do(0x44, ARMOR, EMPTY_ARMOR)
    s.do(SOUND, HAMMER)
    s.move(TERRA_HERE, face(RIGHT), rest(4))
    kefka(s, 'A little something to go with your crown, my dear!')
    s.move(TERRA_HERE, rest(8))
    kefka(s, 'What are you waiting for?\nGet in!')
    s.do(0x78, TERRA_HERE)
    s.move(TERRA_HERE, speed(1), walk(UP, 1), walk(RIGHT, 3), face(DOWN), rest(4), walk(DOWN, 1))
    s.do(0x42, ARMOR, 0x44, TERRA_HERE, IN_ARMOR, SOUND, HAMMER)
    s.move(TERRA_HERE, face(LEFT), rest(8))
    s.move(LEADER, face(UP), rest(4))
    kefka(s, 'Now, how about a little competition?')
    s.say('GESTAHL: Against my Magitek troops?')
    kefka(s, 'Oh, give the poor fellows a break!\nMake it fifty against one!')
    s.quarters(5)
    s.move(GUARD_LEFT, face(RIGHT), rest(6), wait=False)
    s.move(GUARD_RIGHT, face(LEFT), rest(6), wait=False)
    s.say('GESTAHL: Very well. Let\'s see how she fares against the Imperial Guard!')
    fade_out(s)
    s.do(original[BURNING:BURNING_ENDS])
    s.do(0x3F, KEFKA, 1, 0x3C, KEFKA, TERRA, 0xFF, 0xFF, 0x45, 0x47)


# ---- to Narshe ----

def march_away(s):
    """The two men lead and Terra follows, off by the stairs on the left; Kefka stays and laughs."""
    down_the_stairs = walk(DOWN, 4), walk(LEFT, 2), DOWN_LEFT * 2, walk(DOWN, 2)
    s.move(TERRA_HERE, speed(2), walk(UP, 1), walk(LEFT, 3), walk(DOWN, 1), walk(LEFT, 5), *down_the_stairs, wait=False)
    s.move(LEADER, face(UP), rest(10), face(LEFT), wait=False)
    s.move(VICKS, face(LEFT), wait=False)
    s.move(WEDGE, face(LEFT), wait=False)
    for _ in range(4):
        s.do(SOUND, ARMOR_STEP)
        s.frames(20)
    s.move(VICKS, speed(2), walk(LEFT, 1), *down_the_stairs, wait=False)
    s.move(WEDGE, speed(2), walk(LEFT, 3), *down_the_stairs, wait=False)
    s.do(0xF2, 0x40)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 14)
    s.move(LEADER, LAUGHS * 8, wait=False)
    fade_out(s)
    for who in (LEADER, TERRA_HERE, VICKS, WEDGE):
        s.until_done(who)
    s.below = False
    s.quarters(2)


def to_narshe(s, original):
    s.label('narshe begins')
    arrive(s, YARD, 16, 14, UP)
    soldiers_gone(s)
    for rider in (TERRA_HERE, VICKS, WEDGE):
        s.do(0x44, rider, IN_ARMOR, 0x78, rider)
    s.move(TERRA_HERE, put(18, 14), face(LEFT), rest(1))
    s.do(0x41, VICKS, 0x41, WEDGE)
    fade_in(s)
    s.quarters(5)
    s.say('GESTAHL: …All fifty!?')
    s.move(LEADER, LAUGHS * 4, face(UP))
    s.say('GESTAHL: There is a frozen Esper in Narshe. She will bring it to me.')
    kefka(s, 'Narshe? Brrr!\nI\'ll warm the place up a bit!')
    s.say('GESTAHL: Not you, Kefka.\nYou stay here.')
    s.move(LEADER, pose(SHOCKED), rest(8), face(UP), rest(2))
    s.say('GESTAHL: Two men will be enough to point her the right way.')
    s.do(SOUND, ARMOR_STEP)
    s.move(VICKS, speed(2), walk(RIGHT, 2), wait=False)
    s.move(WEDGE, speed(2), walk(RIGHT, 2), rest(2))
    s.move(LEADER, face(LEFT), rest(4))
    s.say('WEDGE: Reporting for duty, Sir!')
    s.move(LEADER, rest(4))
    s.say('VICKS: Is…that her, Sir?')
    kefka(s, 'What did you expect? A parade?')
    s.say('WEDGE: And what if the crown comes off, Sir?')
    s.move(LEADER, pose(SHOCKED), rest(4), face(LEFT), rest(2))
    kefka(s, 'Then so does your head!')
    s.move(LEADER, face(RIGHT), rest(6))
    kefka(s, 'Off you go, my sweet little magic user! Bring me back something nice!')
    march_away(s)

    # the game begins
    story_choice.nobody(s)
    s.do(original[NEW_PARTY:NEW_PARTY_ENDS])
    s.call(ON_THE_CLIFF)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')
