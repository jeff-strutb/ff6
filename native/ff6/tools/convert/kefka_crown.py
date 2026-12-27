"""kefka_crown.py: the first chapter of Kefka's story: how he talks Cid into building the Slave Crown, finds out in one of
the Esper tubes what Terra is, has Cid run it out of her and into him, puts the crown on her, and teaches her to
kill in the arena.

Until he lies down in Cid's chair he is ambitious, cold and in his right mind: no laughter, no shouting. Cid has refused
him: Celes was given magic in her cradle, but for a grown man the process is not perfected (the original's message 1343).
What gets up is the Kefka that the game knows. The original's crowning, where he cackles, comes after it.

Cid is no monster and no friend of the Espers either: he is taken up with his work, and that it hurts them has never
occurred to him. So he worries here about his results, until he has seen what becomes of Kefka: that is the last time he
puts magic into anybody, and the beginning of the doubts that the original's own Magitek Factory makes an end of.

The crown is a machine and no magic: the headband of a Magitek Armor's pilot with its current turned round. The crowning
and the burning of the soldiers are the original's own scenes, which Terra remembers later, and the chapter ends as the
game's own opening movie does: Kefka gives the three suits of Armor their power, and the gate opens before them. They
leave for Narshe, where the game begins. Its maps are the research facility and the roof of the Imperial
castle once more, with other people on them, the bay with the gate (kefka_bay.py), and Cid's workroom and the room where
he injects (kefka_workrooms.py).
"""
import struct

from . import (kefka_arena as arena, kefka_bay as bay, kefka_infusion as rig, kefka_trials as trials,
               kefka_workrooms as rooms, story_choice)
from .event_writer import (CAMERA, DOWN, DOWN_LEFT, HIDE, LEADER, LEFT, RIGHT, SHOW, UP, UP_LEFT, UP_RIGHT, face,
                           pose, put, rest, speed, walk)
from .kefka_common import (AFTER_A_BATTLE, BAY, BAY_FLAGS, BOWS, BOWS_AWAY, CABLES_OFF, COLUMN_LIT, DAYLIGHT,
                           FAMOUS_LAUGH, GATE_OPEN, IS_CID, IS_FIRE, IS_GESTAHL, IS_GUARD,
                           IS_KEFKA, IS_SOLDIER, IS_TERRA, KEFKA, KEFKAS_THEME, KNEELS, LAB, LAUGHS, LIES, NO_DASH, NOTHING,
                           PALACE_ITSELF, SHOCKED, SONG,
                           SONG_DIES_AWAY, SONG_HELD, SOUND, INJECTION, WORKROOM, YARD, arrive, fade_in, fade_out)

CHAPTER = 1                             # its number for story_choice.CHAPTERS

TERRA, TERRA_NAME = 0x00, 0x00
KEFKA_NAME = 0x29
HAMMER, ARMOR_STEP, CRASH = 0x99, 0x99, 0xBB
WHITE, BLUE = 0xE0, 0x80                # flashes
ARMS_OUT = 0x16
RED_LIGHT, GREEN_LIGHT = 0x0F, 0x17     # through her colours: what is left without the others (kefka_room.py)
# Cid's pictures have no other poses than his steps.
STEPS_RIGHT, STEPS_UP = (0x46, 0x48), 0x03
STARTS = face(LEFT) + rest(1) + face(RIGHT) + rest(1) + face(LEFT) + rest(1) + face(RIGHT) + rest(2)
YARD_GROUND = 20

# ---- the original's own scripts, by their places ----

CROWNING_OPENS, CROWNING_SPEAKS, CROWNING_ENDS = 0x2A44F, 0x2A464, 0x2A4B2
BURNING, BURNING_ENDS = 0x2A4B3, 0x2A4DB
ESPERS_MOVE, ESPERS_MOVE_ENDS = 0x27A1D, 0x27A5F
CROWNING_PLACE = 112, 49
KEFKA_THERE, TERRA_THERE = 0x1A, 0x1D

# ---- the research facility: its first twelve are the original's, the Espers and the glass before them ----

ESPERS = 6
CID = 0x10 + 2 * ESPERS
SUBJECT = CID + 1
# Fires: the first are about her tube, the others lead from it to where he stands.
FIRE_PLACES = (5, 14), (3, 14), (4, 16), (6, 15), (8, 15), (9, 16)
FIRES = range(SUBJECT + 1, SUBJECT + 1 + len(FIRE_PLACES))
LAB_PEOPLE = ((10, 16, IS_CID, UP, NOTHING), (4, 14, IS_TERRA, DOWN, NOTHING),
              *((x, y, IS_FIRE, LEFT, NOTHING) for x, y in FIRE_PLACES))
AS_ESPER, ESPER_COLOURS, FIRE_COLOURS = (0x12, 5), 8, 6     # her other form, as in the original; sets of colours

# ---- Cid's workroom, and an Armor whose headband he has taken ----

BUILDER, WITHOUT_ITS_HEADBAND = 0x10, 0x11
WORKROOM_PEOPLE = ((rooms.BENCH_AT[0] - 1, rooms.BENCH_AT[1], IS_CID, RIGHT, NOTHING),
                   (16, 17, IS_SOLDIER, DOWN, NOTHING))

# ---- the room where he injects: the switches of the machine are on the wall, to the right of Kefka's chair ----

(CID_THERE, GIVES, BY_HER, BY_THE_SWITCHES, BY_HIM) = range(0x10, 0x15)
FLAMES = range(BY_HIM + 1, BY_HIM + 4)
AT_THE_SWITCHES = 18, 11
BY_HER_PLACE, BY_THE_SWITCHES_PLACE, BY_HIM_PLACE = (10, 11), (19, 11), (14, 12)
# From beside the switches to her glass, behind the chair and between the dead.
TO_HER = walk(DOWN, 1) + walk(LEFT, 1) + UP_LEFT + walk(LEFT, 5) + DOWN_LEFT + walk(LEFT, 1)
INJECTION_PEOPLE = ((*AT_THE_SWITCHES, IS_CID, UP, NOTHING), (*rooms.HER_CHAMBER, IS_TERRA, DOWN, NOTHING),
                 *((*place, IS_SOLDIER, DOWN, NOTHING) for place in (BY_HER_PLACE, BY_THE_SWITCHES_PLACE, BY_HIM_PLACE)),
                 *((*place, IS_FIRE, LEFT, NOTHING) for place in (BY_HER_PLACE, BY_THE_SWITCHES_PLACE, BY_HIM_PLACE)))

# ---- the roof of the castle ----

(GESTAHL, GUARD_LEFT, GUARD_RIGHT, FIRST_SOLDIER, *_, TERRA_HERE, CID_HERE, PILOT, ARMOR
 ) = range(0x10, 0x1C)
SOLDIERS = range(FIRST_SOLDIER, TERRA_HERE)
SOLDIER_PLACES = tuple((x, 13) for x in range(13, 8, -1))       # the row before them is the way to the stairs
# The only way off the roof: the stairs on the left, and on until nothing of him is to be seen. From and to (10, 14).
# The stairs themselves go from (7, 18) down to (5, 20); one steps off them to the left and goes round their foot.
BELOW = 5, 23
TO_THE_STAIRS, ON_THE_STAIRS = walk(DOWN, 4), walk(LEFT, 3) + DOWN_LEFT * 2 + walk(LEFT, 1)
FROM_THEIR_FOOT = walk(DOWN, 1) + walk(RIGHT, 1) + walk(DOWN, 2)
DOWN_THE_STAIRS = TO_THE_STAIRS + ON_THE_STAIRS + FROM_THEIR_FOOT
TO_THEIR_FOOT, UP_THEM = walk(UP, 2) + walk(LEFT, 1) + walk(UP, 1), walk(RIGHT, 1) + UP_RIGHT * 2 + walk(RIGHT, 3)
UP_THE_STAIRS = TO_THEIR_FOOT + UP_THEM + walk(UP, 4)
# An Armor is wider than the stairs: the rail behind it and the landing would be drawn over it.
IN_FRONT, BY_THE_GROUND = b'\xC8\x04', b'\xC8\x00'
ARMOR_UP = TO_THEIR_FOOT + IN_FRONT + UP_THEM + BY_THE_GROUND + walk(UP, 4)
YARD_PEOPLE = (
    (15, 10, IS_GESTAHL, DOWN, NOTHING), (14, 10, IS_GUARD, DOWN, NOTHING), (16, 10, IS_GUARD, DOWN, NOTHING),
    *((x, y, IS_SOLDIER, RIGHT, NOTHING) for x, y in SOLDIER_PLACES),
    (15, 14, IS_TERRA, LEFT, NOTHING), (*BELOW, IS_CID, UP, NOTHING),
    (18, 14, IS_SOLDIER, LEFT, NOTHING), (*BELOW, IS_SOLDIER, UP, NOTHING),
)
IN_ARMOR, EMPTY_ARMOR = 0xC0, 0x40

# ---- the bay with the gate ----

HER, VICKS, WEDGE, LEFT_HAND, RIGHT_HAND = range(0x10, 0x15)
RIDERS_ROW = 19
BAY_PEOPLE = ((15, RIDERS_ROW, IS_TERRA, DOWN, NOTHING), (11, RIDERS_ROW, IS_SOLDIER, DOWN, NOTHING),
              (19, RIDERS_ROW, IS_SOLDIER, DOWN, NOTHING),
              (13, bay.BRIDGE, IS_SOLDIER, DOWN, NOTHING), (17, bay.BRIDGE, IS_SOLDIER, DOWN, NOTHING))
STEAM_COLOURS = 24                      # a set of the original's


def flash(s, colour=BLUE):
    s.do(0x55, colour)


def kefka(s, text):
    s.say('KEFKA: ' + text)


def cid(s, text):
    s.say('CID: ' + text)


def beginning(s, original):
    s.label('crown')
    story_choice.introduce(s, "Deep beneath Vector, Cid studies the power of the Espers…\nKefka wants it for himself.")
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(0xA4, KEFKA, arena.KEFKA_LEVEL)
    for _ in range(arena.POTIONS):
        s.do(0x80, trials.POTION)
    s.do(0x68, KEFKA, arena.KNIFE)
    s.flag(SONG_HELD, False)
    s.flag(NO_DASH, False)
    s.do(0xA5)
    s.to('back to the choice')
    talk_with_cid(s)
    making(s)
    experiment(s)
    procedure(s)
    crowning(s, original)
    in_the_arena(s)
    the_armor(s, original)
    to_narshe(s)
    into_the_light(s)

    s.label('lab opens')
    for who in (SUBJECT, *FIRES):
        s.do(0x42, who)
    s.do(0x60, 0x0E, 0x0C)
    for esper in range(0x10, 0x10 + ESPERS):
        s.do(0x78, esper, 0x42, esper + ESPERS)         # the magicite it is to become is not there yet
    s.do(original[ESPERS_MOVE:ESPERS_MOVE_ENDS])
    s.back()
    s.label('workroom opens')
    s.do(0x44, WITHOUT_ITS_HEADBAND, EMPTY_ARMOR)
    s.back()
    s.label('injection opens')
    for who in (BY_HIM, *FLAMES):
        s.do(0x42, who)
    s.do(0x60, 0x08 + IS_FIRE[1], FIRE_COLOURS)
    s.back()
    s.label('yard opens')
    s.do(0x42, CID_HERE, 0x42, PILOT, 0x42, ARMOR)
    s.back()
    s.label('bay opens')
    s.do(0x60, 0x0E, STEAM_COLOURS)
    s.back()


# ---- the promise ----

def refused(s, there, *words):
    """Cid turns away, and Kefka tries once more from the same question on."""
    for text in words:
        cid(s, text)
    s.move(CID, face(UP), rest(8))
    s.move(LEADER, face(DOWN), rest(6))
    kefka(s, 'Hmph! I\'ll have to be a little sweeter…')
    s.move(LEADER, rest(4), face(UP), rest(4))
    s.move(CID, face(DOWN), rest(3))
    s.go(there)


def talk_with_cid(s):
    s.below = True                      # they stand high in the picture
    arrive(s, LAB, 10, 23, UP, name=True)
    fade_in(s)
    s.quarters(9)                       # the place's name has the window for as long
    s.move(LEADER, speed(2), walk(UP, 5), rest(3))
    s.move(CID, rest(2), face(DOWN), rest(3))
    cid(s, 'Kefka! Who let you down here?')
    kefka(s, 'I\'ve waited long enough, Cid! When do I get my magic?')
    cid(s, 'You were examined like all the others. I had to turn you down!')
    kefka(s, 'You gave it to Celes! She was only a baby!')
    cid(s, 'And she grew up with it. I\'ve never tried it on a grown man. The process isn\'t perfected yet!')
    s.move(LEADER, rest(10))
    kefka(s, 'And that girl? The one who was BORN with magic?')
    s.move(CID, STARTS, face(DOWN), rest(2))
    cid(s, 'Where did you hear about her!?')
    kefka(s, 'Oh, I hear things…')
    s.move(LEADER, face(LEFT), rest(9), face(UP))
    kefka(s, 'I also hear you\'ve had a bit of trouble down here.')
    cid(s, 'A clamp gave way, and one of the Espers got loose! Three weeks of work…ruined!\f…Oh, and three men '
           'were hurt.')
    kefka(s, 'How awful! And what if it happens again?')
    s.move(CID, face(UP), rest(10), face(DOWN), rest(3))
    cid(s, '……I\'ll make the tubes stronger.')
    s.label('first question')
    s.ask(None, ('They\'re too dangerous!', 'too dangerous'), ('Then kill them all!', 'kill them'))
    s.label('kill them')
    kefka(s, 'Then kill them all!')
    refused(s, 'first question', 'Kill them!? Do you know what we went through to catch them?')

    s.label('too dangerous')
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(UP), rest(2))
    kefka(s, 'Tubes won\'t hold them. Neither will chains! It\'s their MINDS you have to control!')
    cid(s, 'Their minds? Hmmm…')
    kefka(s, 'Those headbands your pilots wear…')
    cid(s, 'They only carry the pilot\'s orders to the Armor.')
    kefka(s, 'And the day one of them shorted out? The Armor raised its arm…and so did the pilot!')
    s.move(CID, STARTS, face(DOWN), rest(2))
    cid(s, 'That was an accident! The current ran backward! I had to pull the plug!')
    kefka(s, 'So MAKE it run backward! Then they\'ll do whatever we say!')
    s.move(CID, face(UP), rest(10), face(DOWN), rest(4))
    cid(s, 'Reverse the current…? Hmmm… That could wipe out their memories! They might never get them back.')
    kefka(s, 'And what have they got to remember? The inside of a tube?')
    s.move(CID, face(UP), rest(8), face(DOWN), rest(3))
    cid(s, '……But what if it damages them?')
    s.label('second question')
    s.ask(None, ('Are chains any better?', 'any better'), ('Who cares?', 'who cares'))
    s.label('who cares')
    kefka(s, 'Who cares? They\'re only Espers!')
    refused(s, 'second question', 'I care! They\'re my life\'s work!')

    s.label('any better')
    kefka(s, 'Just listen to them, Cid!')
    s.do(SOUND, CRASH, 0x58, 0xF6)
    s.quarters(2)
    s.do(0x58, 0)
    s.move(CID, face(LEFT), rest(8), face(RIGHT), rest(8), face(DOWN), rest(3))
    kefka(s, 'With a crown on their heads there\'d be no more chains. No more struggling!')
    s.quarters(4)
    cid(s, 'And no more of that awful noise! They can\'t feel anything, you know, but it makes it so hard to work.')
    s.move(LEADER, rest(10))
    kefka(s, 'Poor Professor! Then what are you waiting for?')
    cid(s, 'I could even take off the clamps…')
    s.move(CID, rest(8), STARTS, face(DOWN), rest(2))
    cid(s, 'Wait! What about the girl?')
    kefka(s, 'Girl? What girl?')
    cid(s, 'You know very well what girl! The one the Emperor brought back!\fIf it works on Espers, it\'ll work '
           'on her, too.')
    s.label('third question')
    s.ask(None, ('I\'d never harm her!', 'never harm her'), ('She\'s dangerous, too!', 'dangerous too'))
    s.label('dangerous too')
    kefka(s, 'She\'s dangerous, too!')
    refused(s, 'third question', 'There\'s nobody else like her! If that\'s what you\'re after, forget it!')

    s.label('never harm her')
    s.move(LEADER, face(DOWN), rest(6), face(UP), rest(2))
    kefka(s, 'Harm a sweet little girl? Me? I wouldn\'t dream of it!')
    s.move(CID, speed(1), walk(DOWN, 1), rest(4))
    cid(s, 'I need her just the way she is. Swear you won\'t use it on her!')
    s.quarters(4)
    kefka(s, 'I swear!\nIt\'s only for the Espers.')
    s.quarters(3)
    cid(s, 'All right… I\'ll start tonight!')
    s.do(0x78, CID)
    s.move(CID, speed(2), walk(LEFT, 1), walk(DOWN, 2), walk(RIGHT, 1), walk(DOWN, 6), wait=False)
    s.move(LEADER, face(LEFT), rest(10), face(DOWN), rest(26))
    kefka(s, 'What a blockhead! And all I had to do was loosen one clamp…')
    s.move(LEADER, rest(8))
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
    s.map(WORKROOM, rooms.MIDDLE, 12, DOWN, name=True)
    s.do(0x42, LEADER, 0x38)
    fade_in(s)
    s.quarters(8)
    works(s, 3)
    cid(s, 'There! Now, to reverse the current…')
    later(s)
    works(s, 2)
    s.do(SOUND, CRASH)
    flash(s, WHITE)
    s.move(BUILDER, STARTS, face(RIGHT), rest(3))
    cid(s, 'Too much! There goes another one…')
    later(s)
    works(s, 3)
    s.move(BUILDER, rest(6), face(DOWN), rest(8))
    cid(s, 'It\'s finished!')
    s.quarters(4)
    cid(s, 'Kefka! It\'s ready!')
    s.move(LEADER, put(rooms.WORKROOM_DOOR, 10), face(DOWN), SHOW, rest(1))
    s.do(0x41, LEADER)
    s.move(LEADER, speed(3), walk(DOWN, 3), walk(RIGHT, 1), rest(2))
    s.move(BUILDER, face(LEFT), rest(3))
    kefka(s, 'So this is it! What a pretty little thing…')
    s.move(BUILDER, speed(1), walk(LEFT, 1), rest(4))
    cid(s, 'Be careful with it! Even a child could take it off.')
    kefka(s, 'But not whoever\'s wearing it!')
    cid(s, 'Remember, Kefka…you swore!')
    s.move(LEADER, face(UP), rest(8))
    kefka(s, 'Yes, yes. How could I forget?')
    s.move(LEADER, speed(3), walk(LEFT, 1), walk(UP, 3), HIDE, wait=False)
    s.quarters(5)
    s.move(BUILDER, face(DOWN), rest(12))
    fade_out(s)
    s.until_done(LEADER)
    s.do(0x39)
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
    s.say('GIRL: What\'s that…?\nPlease…no more…')
    kefka(s, 'It\'s a present! Now, hold still…')
    s.move(TERRA_THERE, pose(SHOCKED), rest(4), face(UP), rest(2))
    s.say('GIRL: No… Please, don\'t!')
    s.bare = False
    s.move(TERRA_THERE, pose(BOWS), rest(6))
    s.do(original[CROWNING_SPEAKS + 3:CROWNING_ENDS], 0x5C, 0x39)


# ---- what she is ----

def girl(s, text):
    s.say('GIRL: ' + text)


def looks(s, picture):
    """She changes in one frame: hidden while she is given other pictures and colours."""
    s.do(0x42, SUBJECT, 0x37, SUBJECT, picture[0], 0x43, SUBJECT, picture[1], 0x41, SUBJECT)


def glows(s, palette):
    """Three waves of light through her colours, with their sound: what the original does where she changes."""
    colours = palette << 4 | 1, palette << 4 | 15
    for lights, fades in ((0x93, 0xD3), (0x8B, 0xCB), (0x87, 0xC7)):
        s.do(0xB0, 9, 0x53, lights, *colours, 0xB1, SOUND, 0x40, 0x92, 0xB0, 9, 0x53, fades, *colours, 0xB1)


def flickers(s, *lengths):
    """Back and forth between the two, so many frames each; the Esper first."""
    for n, frames in enumerate(lengths):
        s.do(0x55, WHITE)
        looks(s, IS_TERRA if n % 2 else AS_ESPER)
        s.frames(frames)


def current(s, on):
    """He works the engine, and what it makes runs down the wire into her tube."""
    if on:
        throws_the_switch(s)
    s.flag(rig.BACKWARD, on)
    s.flag(rig.FROM_LEFT, on)
    s.do(SOUND, 0x50 if on else 0x15)


def throws_the_switch(s):
    s.move(LEADER, face(UP), rest(4), pose(STEPS_UP), rest(2))
    s.do(SOUND, 0x15)
    s.move(LEADER, face(UP), rest(4))


def burns(s, fires):
    s.do(0x55, rig.RED, SOUND, 0x51, 0x58, 0xF3)
    for fire in fires:
        s.do(0x41, fire)
    s.quarters(3)
    s.do(0x58, 0)


def experiment(s):
    """What frightens her out of herself is what he is after."""
    arrive(s, LAB, 10, 20, UP)
    for who in range(0x10, CID + 1):
        s.do(0x42, who)
    s.do(0x60, 0x08 + AS_ESPER[1], ESPER_COLOURS, 0x60, 0x08 + IS_FIRE[1], FIRE_COLOURS)
    s.do(0x41, SUBJECT, 0x78, LEADER)
    s.move(SUBJECT, pose(KNEELS), rest(1))
    s.below = True
    fade_in(s)
    s.quarters(3)
    s.move(LEADER, speed(2), walk(UP, 4), rest(5), face(LEFT), rest(6))
    s.move(SUBJECT, rest(4), face(DOWN), rest(6), face(LEFT), rest(5), face(RIGHT), rest(4))
    girl(s, 'Where am I…?\nLet me out! Please!')
    kefka(s, 'The Emperor says you\'re half Esper. So let\'s see some magic!')
    s.move(SUBJECT, pose(SHOCKED), rest(6), face(RIGHT))
    girl(s, 'I…I can\'t! I don\'t know how!')
    kefka(s, 'Then we\'ll have to get it out of you!')
    current(s, True)
    s.quarters(1)
    s.move(LEADER, face(LEFT))
    s.quarters(2)
    s.do(0x58, 0xF1)
    s.move(SUBJECT, pose(SHOCKED), rest(10), pose(KNEELS), rest(10))
    s.do(0x58, 0)
    girl(s, 'It hurts!\nPlease, make it stop!')
    s.move(LEADER, rest(8))
    kefka(s, 'This is where Cid always gives up. No wonder he never found anything!')
    throws_the_switch(s)
    s.flag(rig.OVERLOAD)
    s.do(SOUND, 0x50, 0x58, 0xF2)
    s.move(LEADER, face(LEFT))
    s.move(SUBJECT, pose(SHOCKED), rest(6), pose(BOWS), rest(4), pose(SHOCKED), rest(6))
    s.do(0x58, 0)
    girl(s, 'Something\'s…inside me… It\'s coming out…!')

    # The first time it comes slowly, and she does not know what it is.
    current(s, False)
    s.flag(rig.OVERLOAD, False)
    glows(s, IS_TERRA[1])
    looks(s, AS_ESPER)
    glows(s, AS_ESPER[1])
    s.move(SUBJECT, pose(ARMS_OUT), rest(8))
    burns(s, FIRES[:3])
    s.move(LEADER, pose(SHOCKED), rest(6), face(LEFT))
    s.quarters(2)
    flickers(s, 6, 6, 4, 4)
    for fire in FIRES[:3]:
        s.do(0x42, fire)
    s.move(SUBJECT, pose(KNEELS), rest(14))
    s.quarters(3)
    girl(s, 'What…what was that…? What\'s happening to me!?')
    kefka(s, 'Fire! So you had it in you all along!')
    s.move(LEADER, face(DOWN), rest(6), face(LEFT), rest(3))
    kefka(s, 'Now, do it again!')
    s.move(SUBJECT, face(RIGHT), rest(4))
    girl(s, 'No! Please! I\'ll do anything you say!')
    s.move(LEADER, rest(10))
    kefka(s, 'I know you will!')

    # The second time it comes at once, and at him.
    current(s, True)
    s.flag(rig.OVERLOAD)
    s.do(0x58, 0xF2)
    s.move(LEADER, face(LEFT))
    s.move(SUBJECT, pose(SHOCKED), rest(8))
    flickers(s, 5, 9, 5, 7, 5, 5, 4, 4)
    s.do(0x58, 0)
    girl(s, 'STOP IT!!!')
    current(s, False)
    s.flag(rig.OVERLOAD, False)
    s.do(0x55, WHITE)
    looks(s, AS_ESPER)
    s.move(SUBJECT, pose(ARMS_OUT), rest(3))
    burns(s, FIRES[:3])
    for fire in FIRES[3:]:
        s.do(0x55, rig.RED, SOUND, 0x51, 0x41, fire)
        s.frames(10)
    s.move(LEADER, pose(SHOCKED), rest(8), pose(KNEELS), rest(10))
    s.quarters(3)
    flickers(s, 5, 5, 4, 6)
    for fire in FIRES:
        s.do(0x42, fire)
        s.frames(5)
    s.move(SUBJECT, pose(KNEELS), rest(12), face(RIGHT), rest(6))
    girl(s, 'You\'re burned… I\'m sorry! I didn\'t mean to…!')
    s.move(SUBJECT, pose(ARMS_OUT), rest(8))
    s.do(0x55, rig.GREEN, SOUND, 0x8D)
    s.quarters(4)
    s.move(SUBJECT, face(RIGHT), rest(4))
    s.move(LEADER, face(LEFT), rest(10), face(DOWN), rest(8), face(LEFT), rest(4))
    kefka(s, 'Well, well… Cure, too!')
    s.quarters(3)
    kefka(s, 'All that power, and you\'re SORRY!? What a waste!\fI\'ll put it to much better use.')
    s.move(SUBJECT, pose(KNEELS), rest(8))
    girl(s, 'Please…let me go…')
    s.below = False
    fade_out(s)
    s.quarters(4)


def runs(s, light, quarters):
    """From her chamber to his chair: he throws the switch, and the colour of it goes through her while it runs."""
    colours = IS_TERRA[1] << 4 | 1, IS_TERRA[1] << 4 | 15
    s.move(CID_THERE, face(UP), rest(5))
    rooms.throws(s, True)
    s.do(SOUND, 0x15)
    s.quarters(1)
    s.flag(rig.FROM_LEFT)
    s.do(SOUND, 0x50)
    for _ in range(quarters):
        s.do(0xB0, 9, 0x53, 0x80 | light, *colours, 0xB1, 0x92, 0xB0, 9, 0x53, 0xC0 | light, *colours, 0xB1, 0x92)


def shuts_off(s):
    rooms.throws(s, False)
    s.do(SOUND, 0x15)
    s.flag(rig.FROM_LEFT, False)


def burns_down(s, man, fire, place):
    """One of the soldiers: the fire is on him before he can run."""
    s.move(fire, put(*place), SHOW, rest(1))
    s.do(0x55, rig.RED, SOUND, 0x51, 0x41, fire)
    s.move(man, pose(SHOCKED), rest(5), pose(KNEELS), rest(5), pose(LIES), rest(2))


def sits_there(s):
    """She in the chamber, he in the chair, and the whole room to be seen."""
    s.map(INJECTION, rooms.MIDDLE, 13, DOWN)
    s.do(0x38, 0x41, LEADER, 0x78, LEADER)
    s.move(LEADER, put(*rooms.HIS_CHAIR), face(LEFT), rest(1))


def procedure(s):
    """Cid lets what she has run into Kefka, who sleeps. The second time it goes wrong."""
    for flag in rig.FLAGS:
        s.flag(flag, False)
    sits_there(s)
    s.do(0x42, CID_THERE)
    for who in range(CID_THERE, FLAMES.stop):
        s.do(0x78, who)
    s.move(GIVES, pose(KNEELS), rest(1))
    s.below = True
    fade_in(s)
    s.quarters(5)
    door = rooms.DOOR_AT, 10
    s.move(CID_THERE, put(*door), face(DOWN), SHOW, rest(1))
    s.do(0x41, CID_THERE)
    s.move(CID_THERE, speed(2), walk(DOWN, 1), walk(RIGHT, 2), walk(DOWN, 1), face(LEFT), wait=False)
    s.frames(40)
    s.move(BY_HIM, put(*door), face(DOWN), SHOW, rest(1))
    s.do(0x41, BY_HIM)
    s.move(BY_HIM, speed(2), walk(DOWN, 1), walk(LEFT, 2), walk(DOWN, 1), face(RIGHT), rest(2))
    s.move(LEADER, face(UP), rest(3), face(RIGHT))
    cid(s, 'Kefka! What\'s the meaning of this!? It\'s the middle of the night!')
    s.move(CID_THERE, face(LEFT), rest(5), STARTS, face(LEFT), rest(3))
    cid(s, 'What\'s SHE doing in there!? I never authorized this!')
    kefka(s, 'She can use Fire, Cid. And Cure! You\'ve had her all this time, and you missed it!')
    s.move(CID_THERE, rest(3))
    cid(s, 'Fire!? But that\'s…that\'s incredible! I\'ve got to write this down!')
    kefka(s, 'Later! First you\'re going to put her magic into ME.')
    cid(s, 'Into YOU!? I turned you down, remember? It could destroy your mind!')
    kefka(s, 'There\'s nothing wrong with my mind! Now get started!')
    s.quarters(3)
    cid(s, 'No! It isn\'t ready!')
    s.move(LEADER, face(UP), rest(6), face(RIGHT), rest(2))
    kefka(s, 'Then my men will do it. They\'ve never even touched that machine before…\fI do hope they don\'t '
             'break anything…!')
    s.move(BY_THE_SWITCHES, face(LEFT), rest(3), speed(1), walk(LEFT, 1), face(UP), wait=False)
    s.move(CID_THERE, face(UP), rest(4), STARTS, face(UP), rest(12))
    s.quarters(3)
    cid(s, 'Don\'t let them near it! …All right. I\'ll do it.')
    s.move(BY_THE_SWITCHES, speed(2), walk(RIGHT, 1), face(DOWN), rest(2))
    s.move(CID_THERE, face(LEFT), rest(3))
    kefka(s, 'I knew you\'d see it my way!')
    s.move(LEADER, face(DOWN), rest(8))
    kefka(s, 'Gestahl has his armies. He has his Espers. But when I have magic of my own…\fI won\'t need '
             'Gestahl, or anyone else!')
    cid(s, 'You\'ll be asleep. You won\'t feel a thing.')
    s.move(LEADER, rest(8), pose(BOWS), rest(12))
    s.quarters(3)

    # The first goes as it should.
    s.move(CID_THERE, speed(2), walk(UP, 1), rest(4))
    s.move(GIVES, face(RIGHT), rest(4))
    girl(s, 'Please… It hurts…')
    s.move(CID_THERE, face(LEFT), rest(3))
    cid(s, 'Nonsense! You can\'t feel this. Now, hold still!')
    s.flag(rig.GENTLE)
    runs(s, GREEN_LIGHT, 3)
    s.do(0x55, rig.GREEN, SOUND, 0x8D)
    s.quarters(3)
    shuts_off(s)
    s.quarters(5)
    s.flag(rig.GENTLE, False)
    rig.learns(s, rig.CURE)
    s.move(CID_THERE, speed(2), walk(DOWN, 1), face(LEFT), rest(6))
    cid(s, 'His pulse is steady! He\'s taking it better than I expected!')

    # The second is what she is afraid of herself.
    s.move(CID_THERE, walk(UP, 1), rest(4))
    s.move(GIVES, pose(SHOCKED), rest(4), face(RIGHT), rest(2))
    girl(s, 'No…! Not that one! Don\'t let it out…!')
    s.move(CID_THERE, face(LEFT), rest(3))
    cid(s, 'She knows which one it is? How fascinating!')
    s.move(CID_THERE, rest(6))
    s.say('SOLDIER: Sir Kefka said ALL of it! Keep going!')
    s.move(GIVES, pose(SHOCKED), rest(3), wait=False)
    runs(s, RED_LIGHT, 3)
    s.move(CID_THERE, speed(2), walk(DOWN, 1), face(LEFT), rest(4))
    s.move(LEADER, pose(KNEELS), rest(5), pose(BOWS), rest(8), pose(SHOCKED), rest(2), pose(BOWS), rest(4))
    cid(s, 'That\'s strange… It should have stopped by now.')
    # It has only been waiting: now all the rest of it comes.
    s.flag(rig.OVERLOAD)
    s.do(0x55, rig.RED, SOUND, 0x51, 0x58, 0xF2)
    s.move(GIVES, pose(ARMS_OUT), wait=False)
    s.move(LEADER, pose(SHOCKED), rest(6), pose(KNEELS), rest(3), pose(SHOCKED), rest(6))
    s.do(SOUND, 0x50, 0x58, 0xF3)
    s.move(CID_THERE, STARTS, face(LEFT), rest(2))
    s.quarters(3)
    cid(s, 'It\'s going in too fast! It\'s too much for him!')
    s.do(0x55, rig.RED, SOUND, 0x50)
    s.move(LEADER, pose(KNEELS), rest(2), pose(SHOCKED), rest(3))
    s.move(CID_THERE, face(UP), rest(1))
    cid(s, 'Shut it off! SHUT IT OFF!!')
    s.move(BY_THE_SWITCHES, speed(3), walk(LEFT, 1), face(UP), rest(3), STARTS, face(UP))
    s.say('SOLDIER: I…I don\'t know how, Sir!')
    s.do(0x58, 0xF6)
    s.move(BY_THE_SWITCHES, speed(3), walk(RIGHT, 1), face(LEFT), wait=False)
    s.move(CID_THERE, speed(3), walk(UP, 1), rest(3), wait=False)
    for colour in (rig.RED, WHITE, rig.RED):
        s.do(0x55, colour, SOUND, 0x50)
        s.move(LEADER, pose(SHOCKED), rest(2), pose(KNEELS), rest(2))
    s.until_done(CID_THERE)
    s.do(0xF2, 0x10, 0x55, WHITE, SOUND, CRASH)
    s.flag(rig.DARK)
    s.flag(rig.OVERLOAD, False)
    shuts_off(s)
    s.move(GIVES, pose(KNEELS), rest(3), pose(LIES), wait=False)            # and there she stays
    s.move(LEADER, pose(BOWS), rest(1))
    s.do(0x58, 0)
    s.quarters(8)
    s.move(CID_THERE, face(LEFT), rest(6))
    cid(s, '…Kefka?')
    s.quarters(5)
    s.move(CID_THERE, speed(1), walk(DOWN, 1), face(LEFT), rest(6))
    cid(s, 'Kefka! Can you hear me!?')
    s.quarters(8)
    wakes(s)


def wakes(s):
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 4, wait=False)
    s.move(CID_THERE, speed(3), walk(RIGHT, 1), face(LEFT), rest(1))
    s.flag(rig.DARK, False)
    s.do(SONG, KEFKAS_THEME)
    s.move(LEADER, LAUGHS * 10, face(DOWN), rest(10))
    s.move(BY_HIM, face(RIGHT), rest(4))
    s.say('SOLDIER: Sir Kefka…?\nAre you all right, Sir?')
    s.move(LEADER, rest(6), face(LEFT), rest(10))
    kefka(s, 'I can feel it… It\'s INSIDE me!\nHow utterly delightful!')
    s.move(LEADER, pose(ARMS_OUT), rest(3))
    burns_down(s, BY_HIM, FLAMES[0], BY_HIM_PLACE)
    s.move(BY_THE_SWITCHES, STARTS, wait=False)
    s.move(BY_HER, face(RIGHT), rest(2), pose(SHOCKED), rest(6))
    s.move(LEADER, LAUGHS * 3, face(LEFT), rest(4))
    s.say('SOLDIER: Sir! Don\'t! It\'s us!')
    s.move(LEADER, pose(ARMS_OUT), rest(1))
    burns_down(s, BY_HER, FLAMES[1], BY_HER_PLACE)
    s.move(BY_THE_SWITCHES, speed(3), walk(LEFT, 1), wait=False)
    s.move(LEADER, face(RIGHT), rest(3), pose(ARMS_OUT), rest(1))
    s.until_done(BY_THE_SWITCHES)
    burns_down(s, BY_THE_SWITCHES, FLAMES[2], AT_THE_SWITCHES)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, face(DOWN), LAUGHS * 10, face(DOWN), rest(6))
    for fire in FLAMES:
        s.do(0x42, fire)
        s.frames(20)
    s.quarters(4)
    rig.learns(s, rig.FIRE)
    s.quarters(3)

    # Only Cid is left.
    s.move(LEADER, face(RIGHT), rest(8))
    s.move(CID_THERE, STARTS, face(LEFT), rest(2))
    cid(s, 'Kefka… Don\'t…!')
    s.move(LEADER, speed(1), walk(DOWN, 1), walk(RIGHT, 1), rest(10))
    kefka(s, 'Burn YOU, Cid? Don\'t be silly! Who\'d give me more?')
    s.move(LEADER, face(DOWN), rest(8))
    kefka(s, 'Ahem…there\'s ASH on my boots!')
    s.move(LEADER, face(LEFT), rest(6))
    kefka(s, 'You there! Wipe it off!')
    s.quarters(6)
    kefka(s, 'Are you deaf!? I\'m WAITING!')
    s.quarters(4)
    cid(s, 'They\'re dead, Kefka… You killed them all…')
    s.quarters(4)
    s.move(LEADER, face(DOWN), rest(14), face(RIGHT), rest(10))
    kefka(s, 'Then who\'s that laughing?')
    s.quarters(5)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, face(DOWN), LAUGHS * 12, face(DOWN), rest(4))
    cid_wonders(s)
    s.do(0x39)
    s.below = False


def cid_wonders(s):
    """He runs to her past the dead. What he has always said of the Espers he no longer believes. The other one only
    laughs at it and goes, and leaves him there."""
    s.do(SOUND, CRASH, 0x58, 0xF6)      # one of the Espers next door, as when Kefka told him to listen
    s.quarters(2)
    s.do(0x58, 0)
    s.move(CID_THERE, STARTS, face(UP), rest(4), face(LEFT), rest(3))
    s.move(CID_THERE, speed(3), TO_HER, face(LEFT), wait=False)
    s.move(LEADER, rest(5), face(UP), rest(3), face(LEFT))
    s.until_done(CID_THERE)
    s.move(CID_THERE, rest(8), STARTS, face(LEFT), rest(6))
    cid(s, 'They can\'t feel anything… They can\'t…')
    s.move(CID_THERE, face(DOWN), rest(4), face(RIGHT), rest(4), face(LEFT), rest(10))
    s.quarters(3)
    cid(s, '……Can they?')
    s.quarters(4)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, face(DOWN), LAUGHS * 8)
    s.do(SONG_DIES_AWAY, 0x80)
    s.move(LEADER, speed(2), walk(UP, 3), walk(LEFT, 1), walk(UP, 1), HIDE)     # out by the door
    s.quarters(6)
    s.move(CID_THERE, face(RIGHT), rest(14), face(LEFT), rest(8))
    s.quarters(8)
    fade_out(s)
    s.quarters(4)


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
    s.do(0x78, CID_HERE, 0x41, CID_HERE)
    s.move(CID_HERE, speed(2), UP_THE_STAIRS, walk(RIGHT, 2), speed(1), walk(RIGHT, 2), rest(4))
    cid(s, 'Kefka… You put it on the girl… You swore…!')
    s.move(LEADER, face(LEFT), rest(3))
    kefka(s, 'I swore it was only for Espers! And what do you think SHE is?')
    s.move(CID_HERE, rest(12))
    cid(s, '……Does it hurt her?')
    s.move(LEADER, face(DOWN), rest(6), face(LEFT), rest(4))
    kefka(s, 'Why don\'t you ASK her?')
    s.move(CID_HERE, STARTS, face(RIGHT), rest(8))
    cid(s, 'Can you hear me…? Please…say something…')
    s.quarters(8)                       # she stands there
    s.move(LEADER, LAUGHS * 4, face(LEFT), rest(2))
    s.move(CID_HERE, speed(1), walk(LEFT, 1), rest(10), face(RIGHT), rest(14))
    # The window would hide the stairs: nothing is said until he is gone.
    s.move(CID_HERE, walk(LEFT, 1), speed(2), walk(LEFT, 2), DOWN_THE_STAIRS, HIDE)
    s.quarters(2)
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
    s.move(LEADER, face(LEFT), rest(3))
    kefka(s, 'Bring it in!')
    s.do(0x44, ARMOR, IN_ARMOR, 0x78, ARMOR, 0x41, ARMOR)
    s.move(ARMOR, speed(2), ARMOR_UP, walk(RIGHT, 3), walk(UP, 1), walk(RIGHT, 5), walk(DOWN, 1), face(LEFT), rest(4),
           wait=False)
    for _ in range(14):
        s.do(SOUND, ARMOR_STEP)
        s.frames(26)
    s.move(LEADER, face(UP), rest(6), face(RIGHT), wait=False)
    s.move(TERRA_HERE, face(UP), rest(6), face(RIGHT), wait=False)
    s.until_done(ARMOR)
    # Its pilot climbs out and makes himself scarce.
    s.do(0x44, ARMOR, EMPTY_ARMOR, 0x78, PILOT, 0x41, PILOT, SOUND, HAMMER)
    s.move(PILOT, speed(2), walk(UP, 1), face(LEFT), rest(3), speed(3), walk(LEFT, 5), walk(DOWN, 1), walk(LEFT, 3),
           DOWN_THE_STAIRS, HIDE)
    kefka(s, 'A little something to go with your crown, my dear!')
    s.move(TERRA_HERE, rest(8))
    kefka(s, 'In you go!')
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

def to_narshe(s):
    s.label('narshe begins')
    arrive(s, YARD, 16, 14, UP)
    soldiers_gone(s)
    s.do(0x44, TERRA_HERE, IN_ARMOR, 0x78, TERRA_HERE)
    s.move(TERRA_HERE, put(18, 14), face(LEFT), rest(1))
    fade_in(s)
    s.quarters(5)
    s.say('GESTAHL: …All fifty!?')
    s.move(LEADER, LAUGHS * 4, face(UP))
    s.say('GESTAHL: An Esper has been found in Narshe, frozen in ice! She will bring it to me!')
    kefka(s, 'Narshe? Brrr!\nI\'ll warm the place up a bit!')
    s.say('GESTAHL: Not you, Kefka.\nYou stay here.')
    s.move(LEADER, pose(SHOCKED), rest(8), face(UP), rest(2))
    s.say('GESTAHL: Two men will be enough to point her the right way. Have the Armor made ready!')
    s.move(LEADER, pose(BOWS_AWAY), rest(8), face(UP), rest(2))
    kefka(s, '…As you wish, my Emperor.')
    s.move(LEADER, face(RIGHT), rest(10))
    fade_out(s)
    s.below = False
    s.quarters(4)


# ---- the gate: what the opening movie shows ----

def surge(s):
    s.do(0x55, rig.RED, 0x58, 0xF3, SOUND, 0x51)
    s.quarters(3)


def marches(s, who, *way):
    """Under the bridge and out by the gate, where the light takes them."""
    s.move(who, speed(2), *way, walk(UP, RIDERS_ROW - bay.FLOOR + 1), HIDE, wait=False)


def into_the_light(s):
    s.label('bay begins')
    for flag in (*rig.FLAGS, *BAY_FLAGS):
        s.flag(flag, False)
    arrive(s, BAY, bay.MIDDLE, bay.BRIDGE, DOWN, name=True)
    for rider in (HER, VICKS, WEDGE):
        s.do(0x44, rider, IN_ARMOR, 0x78, rider)
    fade_in(s)
    s.quarters(9)
    s.do(0x38)
    s.move(CAMERA, speed(1), walk(DOWN, 1))
    s.say('WEDGE: Reporting for duty, Sir!')
    s.move(VICKS, face(RIGHT), rest(8))
    s.say('VICKS: Is…that her, Sir?')
    kefka(s, 'Who else would it be, you pinhead?')
    s.move(VICKS, face(DOWN), rest(3))
    s.say('WEDGE: And what if the crown comes off, Sir?')
    s.move(LEADER, pose(SHOCKED), rest(4), face(DOWN), rest(2))
    kefka(s, 'Then so does your head!')
    s.quarters(2)
    s.move(LEFT_HAND, face(RIGHT), rest(4))
    s.say('SOLDIER: The Armor is on its cables, Sir. Shall I send for Cid?')
    s.move(LEADER, face(LEFT), rest(4))
    kefka(s, 'Cid? He\'s gone soft!\nI\'ll do it myself!')
    s.move(LEFT_HAND, face(DOWN), rest(2))
    s.flag(rig.FILLS)
    s.move(LEADER, face(DOWN), rest(8))
    kefka(s, 'An Armor\'s no different from a man. Put a little magic in it, and it does as it\'s told!')

    s.flag(rig.FILLS, False)
    s.move(LEADER, face(UP), rest(6))
    s.flag(rig.EMPTIES)
    s.do(SOUND, 0x15)
    s.quarters(4)
    s.flag(rig.EMPTIES, False)
    s.flag(rig.DARK)
    s.flag(COLUMN_LIT)
    s.do(SOUND, 0x50, 0x58, 0xF1)
    s.move(LEFT_HAND, face(RIGHT), wait=False)
    s.move(RIGHT_HAND, face(LEFT), wait=False)
    s.quarters(6)
    s.move(LEADER, face(DOWN), rest(4))
    s.flag(rig.FROM_LEFT)
    s.do(SOUND, 0x50)
    s.quarters(6)
    surge(s)
    s.do(0x58, 0xF1)
    s.say('VICKS: It\'s burning up in here, Sir!')
    kefka(s, 'Good! That means it\'s working!')
    s.flag(rig.OVERLOAD)
    for _ in range(3):
        surge(s)
    s.flag(rig.OVERLOAD, False)
    s.flag(rig.FROM_LEFT, False)
    s.do(0x58, 0, 0x55, rig.WHITE, SOUND, CRASH)
    s.flag(CABLES_OFF)
    s.flag(rig.DARK, False)
    s.quarters(6)
    s.move(LEFT_HAND, face(DOWN), wait=False)
    s.move(RIGHT_HAND, face(DOWN), wait=False)
    # She comes forward, as in the movie.
    s.do(SOUND, ARMOR_STEP)
    s.move(HER, speed(1), walk(DOWN, 1), rest(6))
    s.move(LEADER, LAUGHS * 4, face(DOWN), rest(3))
    kefka(s, 'Off you go, my sweet little magic user!\fAnd when you find that Esper… bring it to ME!')

    s.flag(GATE_OPEN)
    s.do(SOUND, CRASH, 0x58, 0xF2)
    x, y, columns, rows = bay.GATE
    bay.gate_opens(s, y + 1, 1)
    s.quarters(3)
    bay.gate_opens(s, y, rows)
    s.quarters(2)
    s.do(0x58, 0)
    for rider in (VICKS, WEDGE, HER):
        s.move(rider, face(UP), rest(2), wait=False)
    s.quarters(3)
    marches(s, HER, walk(UP, 1))
    for _ in range(3):
        s.do(SOUND, ARMOR_STEP)
        s.frames(26)
    marches(s, VICKS, walk(RIGHT, 4))
    for _ in range(4):
        s.do(SOUND, ARMOR_STEP)
        s.frames(26)
    marches(s, WEDGE, walk(LEFT, 4))
    s.move(LEADER, LAUGHS * 10, wait=False)
    s.flag(DAYLIGHT)
    for _ in range(5):
        s.do(SOUND, ARMOR_STEP)
        s.frames(26)
    s.do(0xF2, 0x40, SOUND, FAMOUS_LAUGH)
    for who in (HER, VICKS, WEDGE, LEADER):
        s.until_done(who)
    s.quarters(8)
    fade_out(s)
    s.quarters(2)
    for flag in BAY_FLAGS:
        s.flag(flag, False)
    s.do(0x39)

    s.do(0x76, CHAPTER)
    s.go('back to the choice')
