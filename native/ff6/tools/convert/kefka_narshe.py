"""kefka_narshe.py: the Battle of Narshe, from below.

One of his men brings Kefka what Cid drew from Shiva, and in his own chamber he gives himself the ice that he has there in
the original. Then the Empire cometh: that scene is the original's. On the snowfield the player has the other side of the
original's battle: three columns, changed with the same button as the heroes' three parties are, and pairs of heroes who
come down to them (src/field/kefka_narshe.c). In the battles of the columns the soldiers have the menu, and the heroes go
by scripts. When one column stands in sight of Banon, the heroes come down on Kefka himself, and he loses, as he does there.
"""
import struct

from . import kefka_battles as fights, kefka_infusion as rig, kefka_room, kefka_slots, kefka_study as study, \
    kefka_trials as trials, story_choice
from .bonus_words import menu_codes
from .event_writer import (CAMERA, DOWN, HIDE, JUMP, LEADER, LEFT, RIGHT, SHOW, UP, UP_RIGHT, face, pose, put, rest, speed,
                           walk)
from .kefka_common import (BOWS, DARK, FROM_LEFT, IS_KEFKA, IS_SOLDIER, KEFKA, KNEELS, LAUGHS, EMPTIES,
                           NO_BATTLES, NO_DASH, NO_MENU, NO_SONG, NOTHING, OVERLOAD, PRESENT, SHOCKED, SONG, SONG_DIES_AWAY,
                           SONG_HELD, SOUND, STUDY, arrive, fade_in, fade_out, play_on)
from .kefka_gate import DEFEAT_LEADS_TO, FIGHT, KEFKA_NAME, LEVEL, flags
from .kefka_trials import BATTLE, END, PART_END, PAUSE, one_of

SLOT = kefka_slots.NARSHE
CHAPTER = story_choice.NARSHE
HIS_LEVEL = 18                          # as the original has him there
THEIR_LEVEL = 13                        # his soldiers'

# ---- who is there ----

TERRA, LOCKE, CYAN, EDGAR, SABIN, CELES, GAU, BANON = 0, 1, 2, 4, 5, 6, 0x0B, 0x0E      # the original's numbers
PICTURES = {TERRA: (0, 2), LOCKE: (1, 1), CYAN: (2, 4), EDGAR: (4, 0), SABIN: (5, 0), CELES: (6, 0), GAU: (0x0B, 3),
            BANON: (0x11, 3)}
PAIRS = (TERRA, EDGAR), (CELES, LOCKE), (CYAN, SABIN)       # who hold the three ways; the first of each is seen
RIDER, TROOP = 34, 35                   # names that are empty in the original
NAMES = {RIDER: 'RIDER', TROOP: 'TROOP'}
FIRST_SOLDIER = 0x30                    # of six characters with the figures of the two who rode to Narshe with Terra
COLUMNS = (3, 7), (8, 9), (0x0A, 0x0C)  # whose places in the game are theirs: the first of each rides, and leads
MAGITEK = 0x08                          # the state of who rides in an Armor
POTION, TINCTURE, FENIX_DOWN = trials.POTION, trials.TINCTURE, 0xF0

# ---- maps ----

OWN_ROOM, SNOWFIELD, BELOW = SLOT.maps[:3]
THE_SNOWFIELD, THE_HOUSE = 22, 30       # the original's
MARCH = 0x2B7D7, 0x2B900                # "Emergency!!", and the army on its way
ITS_CELES, HE_LAUGHED = 0x2C731, 0x2C74E    # what he says on the snowfield, up to his laugh
ACK, HE_TURNS = 0x2BCB1, 0x2BCCF        # "Aack!!"
OF_THE_HOUSE, OF_THE_MARCH = 0x603, 0x611       # event flags: people of the original's maps
# How they stand there when the news comes, and what the picture shows the middle of.
IN_THE_HOUSE = ((TERRA, 108, 20, UP), (EDGAR, 110, 22, UP), (BANON, 108, 18, DOWN), (SABIN, 110, 20, LEFT),
                (CYAN, 109, 20, RIGHT), (GAU, 106, 20, RIGHT), (LOCKE, 111, 20, DOWN), (CELES, 112, 20, DOWN))
MIDDLE_OF_THE_HOUSE = 111, 23
ARVIS, WHO_BRINGS_NEWS = 0x11, 0x1A     # among the map's objects

MAN = 0x10                              # in his room
PAIR, BANON_THERE, KEFKA_THERE, MESSENGER, ESPER = 0x10, 0x13, 0x14, 0x15, 0x16         # on the snowfield
(KEFKA_BELOW, TERRA_BELOW, CELES_BELOW, CYAN_BELOW, LOCKE_BELOW, EDGAR_BELOW, SABIN_BELOW, GAU_BELOW, BANON_ABOVE,
 SOLDIER_1, SOLDIER_2, SOLDIER_3) = range(0x10, 0x1C)
ESPER_OF_THE_ORIGINAL = 0x16            # among the map's objects


def the_esper(pack, row):
    """In the ice, as the original has it."""
    first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * THE_SNOWFIELD)[0]
    one = row.unpack_from(pack.data('map_objects'), (first + ESPER_OF_THE_ORIGINAL) * row.size)
    return NOTHING, PRESENT, *one[2:]


SEEN_FROM_BELOW = {(18, 12), (19, 12), (20, 12), (21, 12), (22, 12), (23, 12), (24, 12)}
MAPS = (
    kefka_slots.Map(OWN_ROOM, STUDY, NOTHING, ((*study.DOOR, IS_SOLDIER, UP, NOTHING),)),
    kefka_slots.Map(SNOWFIELD, THE_SNOWFIELD, NOTHING, (
        (18, 10, PICTURES[TERRA], DOWN, 'meets 0'), (20, 9, PICTURES[CELES], DOWN, 'meets 1'),
        (22, 9, PICTURES[CYAN], DOWN, 'meets 2'), (20, 7, PICTURES[BANON], DOWN, NOTHING),
        (20, 36, IS_KEFKA, UP, 'kefka waits'), (18, 27, IS_SOLDIER, DOWN, NOTHING), the_esper),
                    tuple((x, y, 'in sight') for x, y in sorted(SEEN_FROM_BELOW))),
    kefka_slots.Map(BELOW, THE_SNOWFIELD, NOTHING, (
        (19, 45, IS_KEFKA, UP, NOTHING), (20, 9, PICTURES[TERRA], DOWN, NOTHING), (19, 11, PICTURES[CELES], DOWN, NOTHING),
        (20, 11, PICTURES[CYAN], DOWN, NOTHING), (18, 10, PICTURES[LOCKE], DOWN, NOTHING),
        (21, 11, PICTURES[EDGAR], DOWN, NOTHING), (22, 10, PICTURES[SABIN], DOWN, NOTHING),
        (23, 11, PICTURES[GAU], DOWN, NOTHING), (20, 7, PICTURES[BANON], DOWN, NOTHING),
        (18, 14, IS_SOLDIER, UP, NOTHING), (18, 15, IS_SOLDIER, UP, NOTHING), (18, 16, IS_SOLDIER, UP, NOTHING), the_esper)),
)

# ---- event flags ----

FLASK_IS_OUT, FLASK_IS_HIS, MET, _, _, LOST, _, _, SPOKEN, _, _, BRIEFED, HELD_BACK = SLOT.flags[:13]     # the first two: infusion.c
CAN_SWITCH = 0x1CE
PARTY_GOES_TO = 0x7E

# ---- songs ----

GESTAHL, SAVE_THEM, TROOPS_MARCH_ON, WIND = 0x1B, 0x1A, 0x1C, 0x39
MINES_OF_NARSHE, DECISIVE_BATTLE = 0x17, 0x14
PLAY_AT, FADE_IN_SONG = 0xEF, 0xF1

# ---- battles, and the numbers of names and scripts ----

FIRST_BATTLE, WITH_CELES = SLOT.battles[0], SLOT.battles[9]             # three for each column; src/battle/kefka_narshe.h
FIRST_PEOPLE, PEOPLE_BELOW = SLOT.people[0], SLOT.people[9]
IN_PAIRS = dict(zip((TERRA, EDGAR, CELES, LOCKE, CYAN, SABIN), SLOT.monsters))
IN_THREE = dict(zip((TERRA, CELES, CYAN), SLOT.monsters[6:]))

(HOLD_THE_WAYS, FALL_BACK, STAND_STILL, WHO_WAS_MET, NEXT_COLUMN) = range(5)    # src/field/kefka_narshe.h


def order(s, n, value=0):
    s.do(*kefka_slots.order(SLOT, n, value))


# ---- the scenes ----

def beginning(s, original):
    s.label('narshe chapter')
    story_choice.introduce(s, "Doma is no more. Far to the north, in Narshe, an Esper has been found in the ice.\f"
                              "The Emperor wants it, and he has chosen the man who is to fetch it…")
    prepare(s)
    a_flask(s)
    the_empire_cometh(s, original)
    snowfield(s)
    he_is_beaten(s, original)


def prepare(s):
    """He has what the Esper behind his desk taught him. The maps' own songs are not played: the snowfield has one."""
    kefka_leads(s)
    for spell in (trials.FIRE, trials.CURE, trials.BOLT, trials.POISON, trials.BIO):
        kefka_room.teach(s, spell)
    flags(s, on=(NO_MENU, NO_BATTLES, SONG_HELD), off=(NO_DASH, CAN_SWITCH, *rig.FLAGS, *SLOT.flags))
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')


def kefka_leads(s):
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(LEVEL, KEFKA, HIS_LEVEL)


def a_flask(s):
    s.label('narshe opens')
    arrive(s, OWN_ROOM, *study.STANDS_AT, UP)
    s.do(0x42, MAN)
    s.do(PLAY_AT, GESTAHL, 0x70)
    fade_in(s)
    s.quarters(4)
    s.move(LEADER, rest(6), face(LEFT), rest(8), face(UP), rest(6))
    s.say("KEFKA: Empty! And whose fault is that? That Esper could have lasted a little longer!")
    s.do(0x41, MAN)
    s.move(MAN, speed(2), walk(UP, 2))
    s.move(LEADER, face(DOWN), rest(3))
    s.say("SOLDIER: Sir Kefka! I got it, Sir…")
    s.say("KEFKA: Did Cid see you?")
    s.say("SOLDIER: No, Sir. He'd fallen asleep over his notes.")
    s.move(LEADER, speed(2), walk(DOWN, 1), rest(3))
    s.flag(FLASK_IS_OUT)
    s.do(SOUND, 0x15)
    s.move(MAN, pose(0x16), rest(8))
    s.say("SOLDIER: They drew it from the one they call Shiva. It's so cold I can hardly hold it!")
    s.say("KEFKA: Then give it HERE!")
    s.flag(FLASK_IS_HIS)
    s.move(MAN, face(UP), rest(2))
    s.move(LEADER, face(RIGHT), rest(8), face(DOWN), rest(4))
    s.say("KEFKA: One flask!? I sent you for ALL of it!")
    s.move(MAN, pose(BOWS), rest(8), face(UP))
    s.say("SOLDIER: Cid keeps the rest under lock and key, Sir. This one was still on his desk…")
    s.move(LEADER, rest(4), face(LEFT), rest(8))
    s.say("KEFKA: Locked away! From ME! What does he think he's saving it for!?")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: …Cid can wait. The Emperor wants his Esper, and I'm not going up that mountain with nothing but a "
          "little poison!")
    s.do(SONG_DIES_AWAY, 0x60)
    s.move(LEADER, speed(2), walk(UP, 1), walk(RIGHT, 3), walk(UP, 2), face(UP), rest(6))
    pours(s)
    x, y = study.AT_THE_SWITCH
    chair_x, chair_y = study.CHAIR
    s.move(LEADER, speed(2), walk(RIGHT, x - 17), walk(UP, 14 - y), rest(5))
    study.throws(s, True)
    s.do(SOUND, 0x15)
    s.move(LEADER, rest(3), speed(3), walk(DOWN, chair_y - y), walk(LEFT, x - chair_x), face(LEFT), rest(5))
    the_ice(s)
    gets_up(s)
    tries_it(s)


def pours(s):
    """Into the machine that the captive was in, by the foot of the glass."""
    s.move(LEADER, face(LEFT), rest(5))
    s.do(SOUND, 0x50)
    s.flag(EMPTIES)
    s.move(LEADER, rest(16))
    s.quarters(2)
    s.flag(EMPTIES, False)
    s.flag(FLASK_IS_OUT, False)
    s.move(LEADER, rest(4))


BLUE_LIGHT, PURPLE_LIGHT = 0x18, 0x0B   # what is taken away of the other colours (kefka_room.LIGHTS)


def the_ice(s):
    s.flag(FROM_LEFT)
    s.do(SOUND, 0x50)
    s.quarters(5)
    s.do(0x55, rig.BLUE, SOUND, 0x8D)
    s.move(LEADER, pose(SHOCKED), rest(8))
    kefka_room.light_through(s, IS_KEFKA[1], BLUE_LIGHT, 2)
    s.move(LEADER, pose(KNEELS), rest(10), pose(SHOCKED), rest(3), pose(KNEELS), rest(8))
    s.say("KEFKA: C…c…COLD!! I can feel it going all the way up my arm…!")
    s.do(SOUND, kefka_room.LEARNS)
    rig.learns(s, rig.ICE)
    s.move(MAN, speed(2), walk(UP, 1), rest(3))
    s.say("SOLDIER: Sir! Your lips are blue! Shouldn't I shut it off?")
    s.move(LEADER, face(DOWN), rest(3))
    s.say("KEFKA: Touch that switch and I'll have your HANDS off! There's more…!")
    s.flag(OVERLOAD)
    s.do(0x58, 0xF3, SOUND, 0x51, 0x55, rig.BLUE)
    kefka_room.light_through(s, IS_KEFKA[1], BLUE_LIGHT, 3)
    s.move(LEADER, pose(SHOCKED), rest(10))
    s.do(0x55, rig.WHITE, SOUND, kefka_room.LEARNS, 0x58, 0)
    s.flag(OVERLOAD, False)
    rig.learns(s, rig.ICE2)
    s.quarters(3)
    s.flag(DARK)
    s.do(SOUND, 0x50, 0x55, rig.PURPLE)
    kefka_room.light_through(s, IS_KEFKA[1], PURPLE_LIGHT, 3)
    s.move(LEADER, pose(KNEELS), rest(14))
    s.say("KEFKA: What's THIS? There's something at the bottom of it… Something HUNGRY!")
    s.do(SOUND, kefka_room.LEARNS, 0x55, rig.PURPLE)
    rig.learns(s, rig.DRAIN, rig.MUDDLE)


def gets_up(s):
    x, y = study.AT_THE_SWITCH
    chair_x, chair_y = study.CHAIR
    s.move(LEADER, speed(1), walk(RIGHT, x - chair_x), speed(2), walk(UP, chair_y - y), rest(3))
    study.throws(s, False)
    s.do(SOUND, 0x15)
    s.flag(FROM_LEFT, False)
    s.move(LEADER, speed(1), walk(DOWN, study.STANDS_AT[1] - y), walk(LEFT, 3), pose(KNEELS), rest(12))
    s.flag(DARK, False)


def tries_it(s):
    """On the first one he sees."""
    s.move(MAN, face(RIGHT), rest(4))
    s.say("SOLDIER: Are you all right, Sir?")
    s.move(LEADER, face(LEFT), rest(8))
    s.say("KEFKA: A little weak in the knees. But YOU look healthy enough!")
    s.move(LEADER, pose(0x10), rest(5))
    s.do(SOUND, 0x50, 0x55, rig.PURPLE)
    s.move(MAN, pose(SHOCKED), rest(4))
    kefka_room.light_through(s, IS_SOLDIER[1], PURPLE_LIGHT, 2)
    s.move(MAN, pose(KNEELS), rest(10))
    s.say("SOLDIER: Ugh… My legs…")
    s.move(LEADER, face(LEFT), rest(5), LAUGHS * 3, face(LEFT), rest(3))
    s.say("KEFKA: Much better! Drain, they call it. I took that out of YOU!")
    s.say("KEFKA: One more, and you can go.")
    s.move(LEADER, pose(0x10), rest(5))
    s.do(SOUND, 0x51, 0x55, rig.YELLOW)
    s.move(MAN, pose(SHOCKED), rest(5), *(face(way) + rest(1) for way in (UP, LEFT, DOWN, RIGHT) * 2), face(LEFT), rest(3))
    s.say("KEFKA: Well? The door's behind you!")
    s.say("SOLDIER: Yes, Sir! Right away, Sir!")
    s.move(MAN, speed(2), walk(LEFT, 1), walk(UP, 2), face(UP), rest(2))
    s.do(SOUND, 0xBB)
    s.move(MAN, pose(SHOCKED), rest(4), face(UP), rest(2))
    s.move(MAN, speed(1), walk(DOWN, 1), face(LEFT), rest(4), face(UP), rest(3), face(RIGHT), wait=False)
    s.say("SOLDIER: …Somebody's moved the door, Sir…")
    s.move(LEADER, LAUGHS * 4, face(DOWN), rest(6))
    s.say("KEFKA: Hee, hee! He can't tell his left from his right!")
    s.move(LEADER, rest(6), face(UP), rest(10))
    s.quarters(3)
    s.say("KEFKA: Narshe is all snow and ice, they say… How FITTING!")
    fade_out(s)
    s.quarters(4)


def the_empire_cometh(s, original):
    """The original's own: the house of the elder, and the march."""
    s.do(SONG, NO_SONG)
    story_choice.nobody(s)
    heroes_are_known(s, IN_THE_HOUSE)
    s.do(0x3F, TERRA, 1, 0x3C, TERRA, 0xFF, 0xFF, 0xFF, 0x46, 1, 0x45, 0x47)
    flags(s, on=(OF_THE_HOUSE,), off=(0x602, OF_THE_MARCH))
    s.map(THE_HOUSE, *MIDDLE_OF_THE_HOUSE, UP)
    s.do(0x38, SONG, MINES_OF_NARSHE)
    for who, x, y, facing in IN_THE_HOUSE:
        s.do(0x3D, who, 0x41, who)
        s.move(who, put(x, y), face(facing))
    s.move(ARVIS, put(107, 19), face(RIGHT))
    s.do(0x42, WHO_BRINGS_NEWS)
    fade_in(s)
    s.quarters(4)
    s.do(original[MARCH[0]:MARCH[1]])
    flags(s, off=(OF_THE_HOUSE, OF_THE_MARCH))


def heroes_are_known(s, those):
    for who, *_ in those:
        picture, palette = PICTURES[who]
        s.do(0x7F, who, who, 0x40, who, who, LEVEL, who, HIS_LEVEL, 0x37, who, picture, 0x43, who, palette)


# ---- the snowfield ----

STAND_AT = (18, 34), (20, 34), (22, 34)     # the columns, when they have come up
FIRST_WORDS = (
    ("EDGAR: The Empire breaks treaties faster than it signs them!", "TERRA: Go back! Please!"),
    ("CELES: I know how you fight. I TAUGHT half of you!", "LOCKE: You're not getting past us!"),
    ("CYAN: Imperial dogs! Remember Doma!", "SABIN: You want the Esper? Go through ME!"),
)
NUMBERS = 'first', 'second', 'third'


def columns_form(s):
    """Three parties of two soldiers each. Who rides leads."""
    story_choice.nobody(s)
    heroes_are_known(s, [(one,) for pair in PAIRS for one in pair])
    for n, column in enumerate(COLUMNS):
        for rides, who in zip((True, False), column):
            s.do(0x7F, who, RIDER if rides else TROOP, 0x40, who, FIRST_SOLDIER + 2 * n + (not rides), LEVEL, who, THEIR_LEVEL,
                 0x3D, who, 0x3F, who, n + 1, 0x37, who, IS_SOLDIER[0], 0x43, who, IS_SOLDIER[1], 0x88, who, 0, 0)
            if rides:
                s.do(0x89, who, MAGITEK, 0)
    s.do(0x3C, COLUMNS[0][0], 0xFF, 0xFF, 0xFF, 0x46, 1, 0x45, 0x47)
    flags(s, on=(NO_BATTLES,), off=(*SLOT.flags[2:8], CAN_SWITCH, NO_DASH, NO_MENU))


def snowfield(s):
    s.label('snowfield begins')
    for item, count in ((POTION, 8), (FENIX_DOWN, 2)):
        for _ in range(count):
            s.do(0x80, item)
    s.call('columns form')
    s.do(0x42, KEFKA_THERE, 0x42, MESSENGER)
    s.do(0x3D, KEFKA_THERE, 0x78, KEFKA_THERE)
    s.move(KEFKA_THERE, put(19, 42), face(UP))
    s.do(0x41, KEFKA_THERE)
    fade_in(s)
    s.move(KEFKA_THERE, speed(2), walk(UP, 6), walk(RIGHT, 1), face(UP), rest(4))
    s.call('columns come up')
    s.move(KEFKA_THERE, face(LEFT), rest(6), face(UP), rest(4))
    s.say("KEFKA: There! Up on that ledge! The Esper… and all those insects crawling around it!")
    s.move(COLUMNS[0][0], face(DOWN), rest(3))
    s.say("SOLDIER: There are three ways up, Sir. And they're watching every one of them!")
    s.move(KEFKA_THERE, face(DOWN), rest(5), face(UP), rest(3))
    s.say("KEFKA: Then make them look the OTHER way! They'll come running down at the first column they see.\f"
          "And while they're busy, another one goes up!")
    s.say("SOLDIER: But, Sir… What about the first one?")
    s.say("KEFKA: What ABOUT it?")
    s.move(COLUMNS[0][0], pose(BOWS), rest(8), face(UP))
    s.say("You lead 3 columns. Use the Y Button to switch between them.\nBring one of them up to where the Esper is!")
    s.move(KEFKA_THERE, pose(0x16), rest(3))
    s.say(876)                          # "Go!! Get those vile insects!"
    s.move(KEFKA_THERE, face(UP))
    s.label('snowfield goes on')
    flags(s, on=(CAN_SWITCH, NO_DASH))
    s.do(0x82, 0xEE)
    s.to('kefka waits')
    order(s, HOLD_THE_WAYS, PAIR)
    play_on(s)

    s.label('columns form')
    columns_form(s)
    s.map(SNOWFIELD, *STAND_AT[0], UP)
    s.do(0x38)
    for n, (who, _) in enumerate(COLUMNS):
        s.do(0x79, n + 1, struct.pack('<H', SNOWFIELD), 0x78, who)
        s.move(who, put(19, 44 + n), face(UP))
        s.do(0x41, who)
    s.back()

    s.label('columns come up')
    for (who, _), (x, y) in zip(COLUMNS, STAND_AT):
        aside = walk(RIGHT, x - 19) if x > 19 else walk(LEFT, 19 - x)
        at = 44 + COLUMNS.index((who, _))
        s.move(who, speed(3), walk(UP, at - y), aside, face(UP), wait=who == COLUMNS[-1][0])
    s.back()

    s.label('kefka waits')
    s.when(HELD_BACK, 'waits again')
    s.flag(HELD_BACK)
    s.say("KEFKA: What are you standing around for!? The Esper's up THERE!")
    s.back()
    s.label('waits again')
    s.flag(HELD_BACK, False)
    s.say("KEFKA: They come down at whoever is CLOSEST!\f"
          "So let ONE column get them out of the way, and march ANOTHER one past them!")
    s.back()

    for n, pair in enumerate(PAIRS):
        meets(s, n)
    for n in range(len(COLUMNS)):
        column_lost(s, n)
    all_lost(s)

    s.label('in sight')
    order(s, STAND_STILL)
    flags(s, off=(CAN_SWITCH,))
    s.move(LEADER, face(UP), rest(3))
    s.say("SOLDIER: There it is!\nWe've got the Esper!")
    s.do(SONG_DIES_AWAY, 0x80)
    fade_out(s)
    s.do(0xEE)
    s.to(NOTHING)
    s.do(SONG, NO_SONG)
    s.go('they are coming')


def meets(s, n):
    s.label('meets %d' % n)
    order(s, WHO_WAS_MET, MET)
    known = s.own_label()
    s.when(SPOKEN + n, known)
    s.flag(SPOKEN + n)
    s.below = True                      # they may have met further up on the screen
    for line in FIRST_WORDS[n]:
        s.say(line)
    s.below = False
    s.label(known)
    for column in range(len(COLUMNS)):
        s.when(MET + column, 'battle %d %d' % (column, n))
    s.back()
    for column in range(len(COLUMNS)):
        s.label('battle %d %d' % (column, n))
        s.do(FIGHT, 0, 0x3F, struct.pack('<H', FIRST_BATTLE + column * len(PAIRS) + n))
        s.do(0xB7, 0x40)
        s.to('falls back %d' % n)
        s.go('column lost %d' % column)
    s.label('falls back %d' % n)
    order(s, FALL_BACK, n)
    fade_in(s)
    order(s, NEXT_COLUMN)
    s.back()


DOWN_THE_MIDDLE = walk(DOWN, 1), walk(LEFT, 1), walk(DOWN, 1), walk(LEFT, 1)  # from (20, 26), between the rocks


def reports(s, said):
    """A man comes running to Kefka, whom the picture shows for as long."""
    s.do(0x3D, MESSENGER, 0x78, MESSENGER)
    s.move(MESSENGER, put(20, 26), face(DOWN))
    s.do(0x41, MESSENGER)
    fade_in(s)
    s.move(MESSENGER, speed(3), *DOWN_THE_MIDDLE, walk(DOWN, 5), walk(RIGHT, 1), walk(DOWN, 3), face(RIGHT),
           rest(2))
    s.move(KEFKA_THERE, face(LEFT))
    s.say(said)


def column_lost(s, n):
    s.label('column lost %d' % n)
    s.flag(LOST + n)
    s.do(0x42, COLUMNS[n][0], PARTY_GOES_TO, 19, 34, 0x38)      # and the picture with it
    for who in COLUMNS[n]:
        s.do(0x42, who, 0x3E, who, 0x3F, who, 0)
    left = [other for other in range(len(COLUMNS)) if other != n]
    for other in left:
        s.when(LOST + other, 'one is left %d' % n)
    reports(s, "SOLDIER: Sir! The %s column's gone!" % NUMBERS[n])
    s.move(KEFKA_THERE, pose(0x16), rest(3), face(LEFT))
    s.say("KEFKA: What do you think I brought THREE for!?")
    s.go('the next one')
    s.label('one is left %d' % n)
    for one, other in (left, left[::-1]):
        here = s.own_label()
        s.when(LOST + one, here, False)
        s.when(LOST + other, 'all lost')
        s.label(here)
    reports(s, "SOLDIER: The %s column's gone, too, Sir! There's only one left!" % NUMBERS[n])
    s.move(KEFKA_THERE, pose(0x16), rest(3), face(LEFT))
    s.say("KEFKA: One is all I NEED! Send it up before those insects catch their breath!")
    s.go('the next one')


def all_lost(s):
    s.label('the next one')
    s.move(MESSENGER, pose(BOWS), rest(4))
    fade_out(s)
    s.do(0x42, MESSENGER)
    s.move(KEFKA_THERE, face(UP))
    s.do(0x39)
    order(s, NEXT_COLUMN)
    s.quarters(2)
    fade_in(s)
    play_on(s)

    s.label('all lost')
    order(s, STAND_STILL)
    reports(s, "SOLDIER: That was the last of them, Sir…")
    s.move(KEFKA_THERE, pose(SHOCKED), rest(5), JUMP, rest(6), pose(0x16), rest(3), face(LEFT))
    s.say("KEFKA: Not all the same way, you fools! Keep them BUSY!")
    s.move(MESSENGER, pose(BOWS), rest(6), face(RIGHT))
    s.say("SOLDIER: There are three more columns down at the gate, Sir…")
    s.say("KEFKA: Then what are you waiting for!? Let ONE draw them off, and send ANOTHER up the hill!")
    s.move(MESSENGER, speed(3), walk(DOWN, 8), HIDE)
    fade_out(s)
    s.do(0x80, POTION, 0x80, POTION, 0x80, POTION, 0x80, FENIX_DOWN)
    s.call('columns form')
    s.do(0x42, MESSENGER)
    fade_in(s)
    s.call('columns come up')
    s.go('snowfield goes on')


# ---- "It's General CELES, the traitor!" ----

def he_is_beaten(s, original):
    s.label('they are coming')
    kefka_leads(s)
    for spell in rig.NARSHE:
        kefka_room.teach(s, spell)
    heroes_are_known(s, ((TERRA,), (CELES,), (CYAN,)))
    flags(s, on=(NO_MENU, NO_BATTLES), off=(CAN_SWITCH,))
    s.do(*(0x80, POTION) * 4, *(0x80, TINCTURE) * 2)
    s.map(BELOW, 20, 10, DOWN)
    s.do(0x42, LEADER, 0x42, KEFKA_BELOW, 0x38)
    for n in range(KEFKA_BELOW, SOLDIER_3 + 1):
        s.do(0x78, n)
    soldiers = SOLDIER_1, SOLDIER_2, SOLDIER_3
    fade_in(s)
    for n, one in enumerate(soldiers):
        s.move(one, speed(2), walk(UP, 1), wait=n == 2)
    s.say(873)                          # "They're coming!"
    s.do(SONG, SAVE_THEM)
    for one in (TERRA_BELOW, CELES_BELOW, CYAN_BELOW, LOCKE_BELOW, EDGAR_BELOW, SABIN_BELOW, GAU_BELOW):
        s.move(one, JUMP, pose(0x0A), rest(8), wait=one == GAU_BELOW)
    s.move(CELES_BELOW, speed(3), walk(DOWN, 1), face(LEFT), wait=False)
    for n, one in enumerate(soldiers):
        s.move(one, pose(SHOCKED), rest(4 + 2 * (2 - n)), face(DOWN), speed(3), walk(DOWN, 4 - n), walk(LEFT, 1),
               walk(DOWN, 3), HIDE, wait=n == 0)
    for one in (LOCKE_BELOW, EDGAR_BELOW, SABIN_BELOW, GAU_BELOW, TERRA_BELOW, CYAN_BELOW):
        s.move(one, face(DOWN), wait=False)
    s.move(CAMERA, speed(4), walk(DOWN, 24))
    s.do(0x3D, KEFKA_BELOW)
    s.move(KEFKA_BELOW, put(19, 43), face(UP))
    s.do(0x41, KEFKA_BELOW)
    s.move(KEFKA_BELOW, speed(2), walk(UP, 6), UP_RIGHT, walk(UP, 3))
    s.do(SONG, DECISIVE_BATTLE)
    s.do(original[ITS_CELES:HE_LAUGHED])
    s.move(KEFKA_BELOW, face(UP), rest(4))
    for n, one in enumerate(soldiers):
        s.move(one, put(20, 26 - n), SHOW, speed(3), walk(DOWN, n), *DOWN_THE_MIDDLE, walk(DOWN, 6), walk(RIGHT, 1),
               walk(DOWN, 12), HIDE, wait=False)
    s.move(KEFKA_BELOW, rest(8), face(LEFT), rest(3))
    s.say("SOLDIER: They're right behind us, Sir! Run!")
    s.say("KEFKA: Come BACK here! That's an ORDER!")
    s.do(0x35, SOLDIER_3)
    for one, x, y in ((CYAN_BELOW, 20, 25), (CELES_BELOW, 20, 26), (TERRA_BELOW, 23, 26)):
        s.do(0x42, one)
        s.move(one, put(x, y), face(DOWN))
        s.do(0x41, one)
    s.move(KEFKA_BELOW, face(UP), rest(3), speed(2), walk(DOWN, 2), face(UP), wait=False)
    s.move(CELES_BELOW, speed(3), *DOWN_THE_MIDDLE, walk(DOWN, 5), walk(RIGHT, 2), face(DOWN), wait=False)
    s.move(TERRA_BELOW, speed(3), rest(2), walk(DOWN, 1), walk(LEFT, 1), walk(DOWN, 6), face(DOWN), wait=False)
    s.move(CYAN_BELOW, speed(3), walk(DOWN, 1), *DOWN_THE_MIDDLE, walk(DOWN, 5), face(DOWN), rest(2))
    s.do(0x35, CELES_BELOW, 0x35, TERRA_BELOW)
    s.say("CELES: You're all alone, Kefka! Where's your army now?")
    s.move(CYAN_BELOW, face(DOWN), pose(0x16), rest(4))
    s.say("CYAN: 'Tis thee! The fiend who poisoned Doma!")
    s.move(KEFKA_BELOW, face(LEFT), rest(5))
    s.say("KEFKA: Doma? Oh, THAT! You must be the one who was out!")
    s.move(CYAN_BELOW, face(DOWN), rest(3))
    s.say("CYAN: Thou shalt answer for every last one of them!")
    s.move(TERRA_BELOW, rest(4), face(LEFT), rest(8), face(DOWN), rest(4))
    s.say("TERRA: That laugh… I know that laugh…")
    s.move(KEFKA_BELOW, face(RIGHT), rest(5))
    s.say("KEFKA: Of course you do, my little toy! Now, come over here and burn these two for me!")
    s.move(TERRA_BELOW, rest(10))
    s.say("TERRA: No!")
    s.move(KEFKA_BELOW, pose(SHOCKED), rest(5), face(UP), rest(3))
    s.say("KEFKA: Then I'll do it MYSELF!!")
    s.do(FIGHT, 0, 0x3F, struct.pack('<H', WITH_CELES))
    s.do(0x42, LEADER)
    s.do(original[ACK:HE_TURNS])
    s.do(SOUND, 0x2D)
    s.move(KEFKA_BELOW, speed(4), walk(DOWN, 1), walk(LEFT, 1), walk(DOWN, 12), HIDE)
    s.do(FADE_IN_SONG, WIND, 0xF0)
    s.move(CYAN_BELOW, speed(3), walk(RIGHT, 1), walk(DOWN, 2), face(DOWN), rest(4))
    s.say("CYAN: Come back and fight, thou coward!")
    s.quarters(4)
    s.move(CELES_BELOW, face(LEFT), rest(6), face(DOWN), rest(6))
    s.say("CELES: He'll be back…")
    s.quarters(6)
    s.do(0x5A, 4, 0x5C)
    s.quarters(8)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')


# ---- what is said in the battles ----

TEXTS = []


def line(*lines):
    TEXTS.append(lines)
    return kefka_slots.text(SLOT, len(TEXTS) - 1)


def is_set(bit):
    return 0xFC, 0x14, 0, bit


def sets(bit, on=True):
    return 0xF9, 1 if on else 2, 0, bit


def once_says(bit, said, *conditions):
    asked, noted = trials.once(bit)
    return asked, *conditions, noted, said, PART_END


NONE, RUNIC, STEAL = 0xFE, 0x0B, 0x05
FLASH, PUMMEL, AURA_BOLT, DISPATCH = 0x7E, 0x5D, 0x5E, 0x55
WAITS = one_of(NONE, NONE, NONE)
HARD_PRESSED = trials.nearly_down(2)    # of about 550 points; kefkas_side.c holds the three at a quarter of theirs
ENDS_PLAINLY = fights.ENDS_PLAINLY


def one_of_a_pair(me, other, turns, falls_back):
    """Who is down on his knees does nothing more. When the second one is, both go."""
    return ((is_set(me), WAITS, PART_END, *turns, END),
            (trials.nearly_down(1), is_set(other), falls_back, ENDS_PLAINLY, PART_END,
             trials.nearly_down(1), trials.not_yet(me), sets(me), PART_END, END))


SCRIPTS = {
    IN_PAIRS[TERRA]: one_of_a_pair(1, 2, (one_of(BATTLE, trials.FIRE, trials.FIRE), PAUSE, (BATTLE,), PAUSE,
                                          one_of(BATTLE, trials.FIRE, NONE)), line('EDGAR: Terra! Back up the hill!')),
    IN_PAIRS[EDGAR]: one_of_a_pair(2, 1, ((BATTLE,), PAUSE, one_of(BATTLE, FLASH, BATTLE), PAUSE, one_of(BATTLE, BATTLE, NONE)),
                                   line('EDGAR: There are too many!', 'Fall back!')),
    IN_PAIRS[CELES]: one_of_a_pair(1, 2, (one_of(BATTLE, rig.ICE, rig.ICE), PAUSE, (BATTLE,), PAUSE,
                                          one_of(BATTLE, rig.ICE, NONE)), line("LOCKE: Celes! Let's get", 'out of here!')),
    IN_PAIRS[LOCKE]: one_of_a_pair(2, 1, ((BATTLE,), PAUSE, one_of(BATTLE, BATTLE, NONE)),
                                   line("CELES: It's no use!", 'Back to Banon!')),
    IN_PAIRS[CYAN]: one_of_a_pair(1, 2, ((BATTLE,), PAUSE, one_of(BATTLE, DISPATCH, BATTLE), PAUSE, one_of(BATTLE, BATTLE, NONE)),
                                  line('SABIN: Come on, Cyan!', "We'll get another shot at them!")),
    IN_PAIRS[SABIN]: one_of_a_pair(2, 1, (one_of(BATTLE, PUMMEL, BATTLE), PAUSE, (BATTLE,), PAUSE, one_of(BATTLE, AURA_BOLT, NONE)),
                                   line('CYAN: We must withdraw!')),
    IN_THREE[CELES]: (
        (*once_says(0, line('CELES: Leave his magic to me!')),
         (0xF4, RUNIC, RUNIC, RUNIC), PAUSE, one_of(BATTLE, BATTLE, NONE), PAUSE,
         (0xF4, RUNIC, RUNIC, RUNIC), PAUSE, one_of(BATTLE, NONE, NONE), END),
        (is_set(5), trials.not_yet(6), sets(6), sets(5, False), line('KEFKA: Hey! That was MY spell!'), PART_END,
         is_set(5), trials.not_yet(7), sets(7), sets(5, False),
         line('KEFKA: She only gets ONE at a', "time! So I'll throw TWO!"), PART_END,
         HARD_PRESSED, trials.not_yet(1), sets(1), PART_END, END)),
}


def three_against_one():
    poisoned = line("CYAN: Poison!? Hast thou no", 'honor at all!?')
    cyan = ((one_of(BATTLE, BATTLE, NONE), PAUSE, one_of(BATTLE, NONE, NONE), PAUSE, one_of(DISPATCH, NONE, NONE), PAUSE, END),
            (*(step for spell in (trials.POISON, trials.BIO) for step in (
                trials.struck_by(spell), trials.not_yet(4), sets(4), poisoned, PART_END)),
             HARD_PRESSED, trials.not_yet(2), sets(2), PART_END, END))
    not_fair = line('KEFKA: Three against ONE!?', "That's not FAIR!")
    terra = ((is_set(1), is_set(2), is_set(3), not_fair, ENDS_PLAINLY, PART_END,
              (0xFC, 0x16, 180, 0), not_fair, ENDS_PLAINLY, PART_END,
              (0xFC, 0x16, 30, 0), (0xFC, 0x15, 1, 0), (0xF9, 1, 1, 0), line("TERRA: I won't be your toy!", 'Never again!'),
              PART_END,
              one_of(BATTLE, NONE, NONE), PAUSE, one_of(BATTLE, trials.FIRE, NONE), PAUSE, one_of(BATTLE, NONE, NONE), END),
             (HARD_PRESSED, trials.not_yet(3), sets(3), PART_END, END))
    return {IN_THREE[CYAN]: cyan, IN_THREE[TERRA]: terra}


SCRIPTS.update(three_against_one())


# ---- into the game's data ----

THEIR_NAMES = {TERRA: 'Terra', EDGAR: 'Edgar', CELES: 'Celes', LOCKE: 'Locke', CYAN: 'Cyan', SABIN: 'Sabin'}
LEFT_SIDE = (0xA8, 0x54), (0xB0, 0x76)  # where the two soldiers stand, and who comes at them
RIGHT_SIDE = (0x168, 0x50), (0x170, 0x72)
ALL_THREE = (0x168, 0x4A), (0x16C, 0x60), (0x170, 0x76)
HIS_PLACE = 0xB8, 0x60
VICKS_AND_WEDGE = 0x20, 0x21            # whose figures they have


def put_people(pack, number, those):
    record = bytes((1, 0, 0xFF, 0xFF, 0xFF, 0)) + b''.join(fights.GUEST.pack(*one) for one in those)
    pack.put('party_battles', number, record)


def put_battle(pack, number, people, song):
    fights.like_the_original(pack, number, fights.COLOSSEUM_SHADOW, people)
    record = bytearray(fights.element(pack, 'battle_records', number))
    record[10:12] = song is trials.SONG_GOES_ON, song or 0
    pack.put('battle_records', number, bytes(record))


def battles_of_its_own(pack, english):
    for number, name in NAMES.items():
        pack.put('character_names', number, menu_codes(name, 'us').ljust(pack.shape('character_names')[0], b'\xff'))
    for n in range(2 * len(COLUMNS)):
        pack.put('character_starts', FIRST_SOLDIER + n, fights.element(pack, 'character_starts', VICKS_AND_WEDGE[n % 2]))
    for column in range(len(COLUMNS)):
        for n, pair in enumerate(PAIRS):
            which = column * len(PAIRS) + n
            put_people(pack, FIRST_PEOPLE + which, [
                fights.guest(who, IN_PAIRS[who], at=at) for who, at in zip(pair, RIGHT_SIDE)] + [
                fights.guest(FIRST_SOLDIER + 2 * column + place, enemy=True, at=LEFT_SIDE[place]) for place in range(2)])
            put_battle(pack, FIRST_BATTLE + which, FIRST_PEOPLE + which, trials.SONG_GOES_ON)
    put_people(pack, PEOPLE_BELOW, [
        fights.guest(who, script, at=at) for (who, script), at in zip(IN_THREE.items(), ALL_THREE)] + [
        fights.guest(trials.KEFKA_FIGURES, enemy=True, picture=fights.KEFKAS_PICTURE, at=HIS_PLACE)])
    put_battle(pack, WITH_CELES, PEOPLE_BELOW, trials.STRONG_SONG)
    for number, scripts in SCRIPTS.items():
        trials.put_script(pack, number, scripts)
    kefka_slots.put_texts(pack, SLOT, [trials.said(lines) for lines in TEXTS])
    if english:
        for numbers in (IN_PAIRS, IN_THREE):
            for who, number in numbers.items():
                pack.put('monster_names', number, menu_codes(THEIR_NAMES[who], 'us').ljust(trials.NAME_LETTERS, b'\xff'))
