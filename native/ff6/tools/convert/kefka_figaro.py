"""kefka_figaro.py: the second chapter: Figaro Castle, between Kefka's visit to King Edgar and the flight of the heroes.

The visit, the fire and the flight are the original's, command for command. In between he goes from door to door and
catches Edgar's people in their lies, and at night he lights the castle at three places. The battles are in
kefka_figaro_battles.py.
"""
import struct

from . import kefka_figaro_battles as fights, kefka_infusion as rig, kefka_room, kefka_slots, kefka_trials as trials, story_choice
from .event_writer import CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, IS_FIRE, IS_KEFKA, IS_SOLDIER, KEFKA, KNEELS, LAUGHS, NO_DASH, NO_SONG,
                           NOTHING, PRESENT, SONG, SONG_DIES_AWAY, SONG_HELD, SOUND, STARTS, arrive, ask_known, fade_in,
                           fade_out, play_on)
from .kefka_gate import (ALL_MAGIC_POINTS, DEFEAT_LEADS_TO, EDGAR, FIGHT, KEFKA_NAME, LEVEL, LOCKE, TERRA,
                         flags, heroes)

SLOT = kefka_slots.FIGARO
CHAPTER = story_choice.FIGARO

# ---- maps ----

THRONE, CASTLE, TOWER, INSIDE, LIBRARY = 58, 55, 57, 59, 60     # the original's
OWN_CASTLE, OWN_TOWER, OWN_INSIDE, OWN_LIBRARY, BY_NIGHT = SLOT.maps[:5]
OWN = {CASTLE: OWN_CASTLE, TOWER: OWN_TOWER, INSIDE: OWN_INSIDE, LIBRARY: OWN_LIBRARY}
# Doors as the original has them: from where to where, and which way he looks. Left out are the throne room, the engine
# room and the tower in which Terra is: somebody stands before each of these.
DOORS = (
    (CASTLE, 28, 38, INSIDE, 12, 49, UP), (CASTLE, 28, 32, INSIDE, 12, 43, DOWN), (CASTLE, 28, 13, INSIDE, 27, 28, UP),
    (CASTLE, 28, 7, INSIDE, 123, 9, DOWN), (CASTLE, 23, 24, INSIDE, 47, 60, UP), (CASTLE, 12, 26, TOWER, 67, 27, UP),
    (CASTLE, 12, 19, TOWER, 64, 14, LEFT), (CASTLE, 33, 24, LIBRARY, 103, 29, UP), (CASTLE, 23, 31, INSIDE, 66, 49, UP),
    (CASTLE, 33, 31, INSIDE, 80, 17, UP),
    (TOWER, 65, 13, CASTLE, 13, 19, RIGHT), (TOWER, 67, 28, CASTLE, 12, 28, DOWN),
    (INSIDE, 12, 41, CASTLE, 28, 31, UP), (INSIDE, 12, 50, CASTLE, 28, 40, DOWN), (INSIDE, 27, 29, CASTLE, 28, 15, DOWN),
    (INSIDE, 23, 9, INSIDE, 120, 14, UP), (INSIDE, 31, 9, INSIDE, 126, 14, UP), (INSIDE, 22, 21, INSIDE, 10, 18, UP),
    (INSIDE, 32, 21, INSIDE, 44, 18, UP), (INSIDE, 120, 15, INSIDE, 23, 10, DOWN), (INSIDE, 126, 15, INSIDE, 31, 10, DOWN),
    (INSIDE, 123, 8, CASTLE, 29, 7, RIGHT), (INSIDE, 50, 60, INSIDE, 65, 43, RIGHT), (INSIDE, 47, 61, CASTLE, 23, 26, DOWN),
    (INSIDE, 10, 19, INSIDE, 22, 23, DOWN), (INSIDE, 44, 19, INSIDE, 32, 23, DOWN), (INSIDE, 64, 42, INSIDE, 49, 59, LEFT),
    (INSIDE, 66, 50, CASTLE, 23, 33, DOWN), (INSIDE, 82, 10, LIBRARY, 97, 25, RIGHT), (INSIDE, 80, 18, CASTLE, 33, 33, DOWN),
    (LIBRARY, 96, 26, INSIDE, 81, 11, LEFT), (LIBRARY, 103, 30, CASTLE, 33, 26, DOWN),
)
DESERT_TOP, DESERT_SIDES, DESERT_END = 2, (2, 61), 47
EDGES = ((*((x, DESERT_END, 'edge below') for x in range(*DESERT_SIDES)),
          *((x, DESERT_TOP, 'edge above') for x in range(*DESERT_SIDES)),
          *((DESERT_SIDES[0], y, 'edge on the left') for y in range(DESERT_TOP + 1, DESERT_END)),
          *((DESERT_SIDES[1] - 1, y, 'edge on the right') for y in range(DESERT_TOP + 1, DESERT_END))))


def door_label(n):
    return 'figaro door %d' % n


def doors_of(original):
    return tuple((x, y, door_label(n)) for n, (here, x, y, *_) in enumerate(DOORS) if here == original)


# ---- people ----

IS_GUARD, IS_MATRON, IS_GIRL, IS_PRIESTESS, IS_MERCHANT, IS_ENGINEER, IS_SCHOLAR = (
    (0x3B, 2), (0x24, 4), (0x27, 1), (0x25, 0), (0x36, 1), (0x31, 3), (0x1B, 1))

(GATE_GUARD, SOLDIER_1, SOLDIER_2, YARD_GUARD_1, YARD_GUARD_2, ENGINEER, WATCH,
 GUARD_BY_THE_TOWER) = range(0x10, 0x18)
TOWER_DOOR = 44, 28
CASTLE_PEOPLE = (
    (29, 40, IS_GUARD, LEFT, 'gate guard'), (27, 44, IS_SOLDIER, RIGHT, 'soldier with a plan'),
    (29, 44, IS_SOLDIER, LEFT, 'soldier with a brush'), (24, 26, IS_GUARD, DOWN, 'yard guard'),
    (32, 26, IS_GUARD, DOWN, 'yard guard'), (*TOWER_DOOR, IS_ENGINEER, DOWN, 'engineer'),
    (50, 33, IS_GUARD, LEFT, 'guard on watch'), (41, 32, IS_GUARD, RIGHT, 'guard on watch'),
    # At the other tower the same, so that they give nothing away.
    (6, 33, IS_GUARD, RIGHT, 'guard on watch'), (15, 32, IS_GUARD, LEFT, 'guard on watch'),
)
MATRON, GIRL, GUARD_IN_THE_TOWER = range(0x10, 0x13)
TOWER_PEOPLE = ((58, 21, IS_MATRON, DOWN, 'matron'), (64, 19, IS_GIRL, DOWN, 'girl'),
                (62, 22, IS_GUARD, LEFT, 'guard on watch'))
PRIESTESS, MERCHANT = 0x10, 0x11
THRONE_GUARD, LAUNDRY_GUARD, POTATO_GUARD, GUARD_IN_THE_SHOP = 0x13, 0x16, 0x17, 0x18
INSIDE_PEOPLE = (
    (50, 47, IS_PRIESTESS, DOWN, 'priestess'), (10, 13, IS_MERCHANT, DOWN, 'merchant'),
    (44, 13, IS_MERCHANT, DOWN, 'other merchant'), (27, 15, IS_GUARD, DOWN, 'throne guard'),
    (25, 15, IS_GUARD, DOWN, 'hall guard'), (29, 15, IS_GUARD, DOWN, 'hall guard'),
    (11, 47, IS_GUARD, RIGHT, 'laundry guard'), (13, 47, IS_GUARD, LEFT, 'potato guard'),  # at the head of the stairs
    (11, 16, IS_GUARD, LEFT, 'guard on watch'),
)
LIBRARY_PEOPLE = (100, 12, IS_SCHOLAR, UP, 'scholar'), (104, 16, IS_SCHOLAR, LEFT, 'other scholar')

NIGHT_1, NIGHT_2, FLAME = range(0x10, 0x13)
WEST_GUARDS, EAST_GUARDS, GATE_GUARDS = range(0x13, 0x15), range(0x15, 0x18), range(0x18, 0x1B)
NIGHT_PEOPLE = (
    (10, 45, IS_SOLDIER, UP, NOTHING), (12, 45, IS_SOLDIER, UP, NOTHING), (13, 43, IS_FIRE, UP, NOTHING),
    (23, 35, IS_GUARD, DOWN, NOTHING), (22, 35, IS_GUARD, DOWN, NOTHING),
    (33, 35, IS_GUARD, DOWN, NOTHING), (34, 35, IS_GUARD, DOWN, NOTHING), (35, 35, IS_GUARD, DOWN, NOTHING),
    (28, 41, IS_GUARD, DOWN, NOTHING), (27, 41, IS_GUARD, DOWN, NOTHING), (29, 41, IS_GUARD, DOWN, NOTHING),
)
# About each place, so that he cannot come to it without being seen.
NIGHT_SQUARES = (*((x, 37, 'west fire') for x in range(19, 24)), *((19, y, 'west fire') for y in range(34, 37)),
                 *((x, 37, 'east fire') for x in range(33, 38)), *((37, y, 'east fire') for y in range(34, 37)),
                 *((x, 43, 'gate fire') for x in range(26, 31)), *EDGES)

MAPS = (
    kefka_slots.Map(OWN_CASTLE, CASTLE, 'figaro opens', CASTLE_PEOPLE,
                    (*doors_of(CASTLE), (28, 40, 'figaro gate'), (*TOWER_DOOR, 'tower door'), *EDGES)),
    kefka_slots.Map(OWN_TOWER, TOWER, NOTHING, TOWER_PEOPLE, doors_of(TOWER)),
    kefka_slots.Map(OWN_INSIDE, INSIDE, NOTHING, INSIDE_PEOPLE, doors_of(INSIDE)),
    kefka_slots.Map(OWN_LIBRARY, LIBRARY, NOTHING, LIBRARY_PEOPLE, doors_of(LIBRARY)),
    kefka_slots.Map(BY_NIGHT, CASTLE, 'figaro by night', NIGHT_PEOPLE, NIGHT_SQUARES),
)

# ---- what he knows ----

(LET_IN, PLATES, FASTS, SOLD_NOTHING, CLOAK, SHUT, LIGHT, TRAY, FOR_A_GIRL, NOT_EMPTY, FOUND,
 WEST_BURNS, EAST_BURNS, GATE_BURNS) = CHAPTER_FLAGS = SLOT.flags[:14]
FACTS = ((FASTS, 'The priestess is fasting', 'fasts'), (CLOAK, 'The King bought a cloak', 'cloak'),
         (LIGHT, 'A light in the tower', 'light'))
LIES = TRAY, FOR_A_GIRL, NOT_EMPTY      # those he has caught

# ---- music ----

EDGAR_AND_SABIN, THE_EMPEROR, LOCKES_SONG = 0x0A, 0x1B, 0x0D
CHANGES, SONG_VOLUME, SOFT, FULL = 0xF6, 0x81, 0x50, 0xFF


def plays(s, song):
    """From its beginning, also when it is the one that died away last."""
    s.do(SONG, NO_SONG, SONG, song)


def softly(s):
    s.do(CHANGES, SONG_VOLUME, 0x30, SOFT)


def as_before(s):
    s.do(CHANGES, SONG_VOLUME, 0x60, FULL)


# ---- the party ----

DRAKE, CUSTER = 0x0D, 0x0E              # his two soldiers, by the names of the game's own list
KEFKAS_LEVEL = 10
HEROES_LEVEL = 19                       # so that the one in the Armor has to use its Heal Force
SOLDIERS = (DRAKE, fights.DRAKE_NAME, fights.DRAKE_FIGURES), (CUSTER, fights.CUSTER_NAME, fights.CUSTER_FIGURES)


def soldier(s, who, name, figures):
    s.do(0x7F, who, name, 0x40, who, figures, LEVEL, who, KEFKAS_LEVEL)


def kefka_leads(s, with_soldiers=False):
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(LEVEL, KEFKA, KEFKAS_LEVEL)
    if with_soldiers:
        for one in SOLDIERS:
            soldier(s, *one)
            s.do(0x3D, one[0], 0x3F, one[0], 1, 0x37, one[0], IS_SOLDIER[0], 0x43, one[0], IS_SOLDIER[1])
        s.do(0x3C, KEFKA, DRAKE, CUSTER, 0xFF, 0x46, 1, 0x45, 0x47)
    s.do(ALL_MAGIC_POINTS, KEFKA)


def fight(s, battle, lost):
    """The picture is dark afterwards."""
    for who in (KEFKA, DRAKE, CUSTER):
        s.do(0x88, who, 0, 0, 0x8B, who, 0x7F, 0x8C, who, 0x7F)
    s.do(DEFEAT_LEADS_TO)
    s.to(lost)
    s.do(FIGHT, 0, fights.IN_THE_DESERT, struct.pack('<H', battle))
    s.call(AFTER_A_BATTLE)


# ---- the chapter ----

def beginning(s, original):
    s.label('figaro chapter')
    story_choice.introduce(s, "The girl has slipped out of the Empire's hands. Her trail leads across the desert, "
                              "to Figaro Castle…")
    announced(s, original)
    he_is_still_here(s)
    everybody(s)
    doors(s)
    the_tower(s)
    blocks = blocks_of(original)
    s.label('here at night')
    night(s, blocks)
    fires(s, blocks)
    barbecue(s, original)


def announced(s, original):
    """The original's scene, up to his way out of the castle: there it looks away from him."""
    heroes(s, TERRA)
    s.do(0x7F, EDGAR, EDGAR, 0x7F, LOCKE, LOCKE)
    flags(s, on=(0x308, 0x309, 0x300, 0x30E, 0x30F, 0x310), off=(0x30D, PRESENT, SONG_HELD, NO_DASH))
    arrive(s, THRONE, 101, 45, UP)
    fade_in(s)
    s.quarters(6)
    s.do(original[0x6D66:0x6EE2])
    s.move(EDGAR, speed(1), walk(DOWN, 4), rest(2), face(LEFT))
    s.say(113)
    s.move(EDGAR, face(RIGHT))
    s.say(123)
    s.move(EDGAR, walk(DOWN, 1))
    s.do(original[0x6F10:0x6F54])
    s.quarters(4)
    fade_out(s)


def he_is_still_here(s):
    s.label('here')
    flags(s, on=(PRESENT,), off=CHAPTER_FLAGS)
    kefka_leads(s)
    kefka_room.teach(s, trials.FIRE)
    kefka_room.teach(s, trials.CURE)
    for item, count in ((trials.POTION, 6), (trials.TINCTURE, 2)):
        for _ in range(count):
            s.do(0x80, item)
    arrive(s, OWN_CASTLE, 28, 43, UP)
    plays(s, EDGAR_AND_SABIN)
    s.move(SOLDIER_1, face(UP), wait=False)
    s.move(SOLDIER_2, face(UP), wait=False)
    fade_in(s)
    s.quarters(3)
    s.below = True
    s.say("SOLDIER: Back to Vector, Sir?")
    s.move(LEADER, rest(4), face(LEFT), rest(2))
    s.say("KEFKA: Grains of sand, he says! Does that pinhead take me for a fool!?")
    s.move(LEADER, face(UP), rest(4))
    s.say("KEFKA: She's in there somewhere. And not one of them will tell me so to my face!")
    s.move(SOLDIER_2, face(LEFT))
    s.say("SOLDIER: Shall we search the castle, Sir?")
    s.move(LEADER, face(RIGHT))
    s.say("KEFKA: The three of us? There's a guard behind every door, you nitwit!")
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: But when people tell lies, they ought to tell the SAME one…\f"
          "KEFKA: I'll go and ask them all where she is, one after another!")
    s.move(SOLDIER_1, face(RIGHT))
    s.say("SOLDIER: And if they won't let you in, Sir?")
    s.move(LEADER, pose(KNEELS), rest(6), face(UP))
    s.say("KEFKA: With all this SAND in my boots? Where else am I to shake it out!?")
    s.below = False
    play_on(s)

    s.label('figaro opens')
    s.when(FOUND, 'the tower is free')
    s.back()
    s.label('the tower is free')
    s.move(ENGINEER, put(47, 31), face(DOWN), wait=False)
    s.back()

    s.label('figaro gate')
    s.when(LET_IN, NOTHING)
    s.flag(LET_IN)
    s.move(LEADER, face(RIGHT))
    s.move(GATE_GUARD, STARTS, face(LEFT))
    s.say("GUARD: Sir Kefka!? I thought you'd left!")
    s.say("KEFKA: With my boots full of SAND? You'd let a guest walk home like THAT?")
    s.move(GATE_GUARD, rest(6), face(DOWN), rest(3), face(LEFT))
    s.say("GUARD: N…no, Sir! Please, come in. The King's in council, but do make yourself at home…")
    s.say("KEFKA: How very KIND of you!")
    s.back()

    for way, back in (('below', UP), ('above', DOWN), ('on the left', RIGHT), ('on the right', LEFT)):
        s.label('edge ' + way)
        s.move(LEADER, face(back), rest(2))
        s.say("KEFKA: Back through all that sand, and without the girl? Never!")
        s.move(LEADER, speed(2), walk(back, 1))
        s.back()


# ---- those who have nothing to tell, and what he makes of it all ----

def everybody(s):
    s.label('gate guard')
    s.say("GUARD: I hope you're enjoying your stay, Sir!")
    s.back()

    # The first of these that he has not done yet is what he has in mind.
    s.label('soldier with a plan')
    s.say("SOLDIER: Any luck, Sir?")
    hints = (
        (PLATES, "KEFKA: Wherever she is, she has to EAT. There's always a kitchen in one of those towers. I'll start there!"),
        (FASTS, "KEFKA: The old woman says the priestess eats with her. Then I'll go and ask the priestess!"),
        (TRAY, "KEFKA: So the priestess hasn't had a crumb! I wonder what the old woman in the tower will say to THAT!"),
        (CLOAK, "KEFKA: The little girl in the tower knows something. Children never could keep their mouths shut!"),
        (SOLD_NOTHING, "KEFKA: A cloak! Somebody SOLD him that cloak. There must be a shop near the throne room!"),
        (FOR_A_GIRL, "KEFKA: So the merchant hasn't sold a thing! And who sold the King a cloak, hmm? I'll ask him THAT!"),
        (SHUT, "KEFKA: There's a tower on the left and a tower on the right. I've only been in the one!"),
        (LIGHT, "KEFKA: An empty tower? Hah! That little girl sits by her window all day. I'll ask her again!"),
        (NOT_EMPTY, "KEFKA: A light, in a tower where nobody lives! Let's hear that engineer explain THAT!"),
    )
    s.when(FOUND, 'he knows the door')
    for n, (flag, text) in enumerate(hints):
        s.when(flag, 'plan %d' % n)
        s.say(text)
        s.back()
        s.label('plan %d' % n)
    s.label('he knows the door')
    s.say(CLUES)
    s.back()

    s.label('soldier with a brush')
    s.say("SOLDIER: Shall I brush the left boot again, Sir?")
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: …Yes!")
    s.back()

    s.label('yard guard')
    s.say("GUARD: Are you looking for somebody, Sir? There's nobody here but us!")
    s.back()
    s.label('guard on watch')
    s.say("GUARD: Can I help you, Sir? The way to the GATE, perhaps?")
    s.back()
    s.label('throne guard')
    s.say("GUARD: The King's in council with the Chancellor, Sir. He's not to be disturbed!")
    s.ask(None, ("She's in THERE, isn't she!?", 'throne door'), ("(Never mind)", 'enough of the King'))
    s.label('enough of the King')
    s.say("KEFKA: Don't trouble yourself! I've seen quite enough of the KING!")
    s.back()
    s.label('hall guard')
    s.say("GUARD: Girls, Sir? There're more of them here than grains of sand!")
    s.move(LEADER, face(DOWN), rest(3))
    s.say("KEFKA: So I HEARD!")
    s.back()
    s.label('laundry guard')
    s.say("GUARD: You can't go down there, Sir! It's only the…laundry.")
    s.ask(None, ("She's down THERE, isn't she!?", 'laundry door'), ("(Never mind)", NOTHING))
    s.label('potato guard')
    s.say("GUARD: Nothing down there but potatoes, Sir!")
    s.ask(None, ("She's down THERE, isn't she!?", 'potato door'), ("(Never mind)", 'enough potatoes'))
    s.label('enough potatoes')
    s.say("KEFKA: Potatoes! Who CARES what they keep in their cellar? I want the GIRL!")
    s.back()
    s.label('other merchant')
    s.say("MERCHANT: Friends of the King get a discount, Sir! For the Empire it's…the full price.")
    s.say("KEFKA: Full PRICE!?")
    s.back()
    s.label('scholar')
    s.say("SCHOLAR: Sir Kefka! Is it true what they say? That the Empire has brought back…MAGIC?")
    s.say("KEFKA: Magic? What a SILLY idea!")
    s.back()
    s.label('other scholar')
    s.say("SCHOLAR: Some of these books are a thousand years old! Please, don't bring any lamps in here!")
    s.move(LEADER, face(LEFT), rest(3), face(RIGHT), rest(3))
    s.say("KEFKA: Do they burn THAT easily? How interesting…")
    s.back()

    matron(s)
    girl(s)
    priestess(s)
    merchant(s)
    engineer(s)
    thrown_out(s)
    third(s)


CLUES = ("KEFKA: Her supper goes out on a tray, her cloak went out by the front gate, and there's a lamp where nobody "
         "lives!\fKEFKA: There's only ONE door for a girl like that!")


# ---- the five who lie ----

def holds_up(s, name, right):
    """What he has heard elsewhere, held up against what he has just been told."""
    s.label(name + ' is asked')
    known = s.own_label()
    for flag, _, _ in FACTS:
        s.when(flag, known)
    s.back()
    s.label(known)
    ask_known(s, (*((flag, text, 'caught ' + name if fact == right else '%s and %s' % (name, fact))
                    for flag, text, fact in FACTS), (None, '(Never mind)', NOTHING)))


def wrong(s, name, fact, *lines):
    s.label('%s and %s' % (name, fact))
    for line in lines:
        s.say(line)
    s.go('out with him from the ' + name)


def matron(s):
    s.label('matron')
    s.when(TRAY, 'matron knows no more')
    s.say("KEFKA: Two plates! My, what an appetite you must have!")
    s.move(MATRON, STARTS, face(DOWN))
    s.say("MATRON: Oh! You gave me a turn, Sir! The other one's for the priestess. She always eats up here with me.")
    s.say("KEFKA: Does she?")
    s.flag(PLATES)
    holds_up(s, 'matron', 'fasts')
    s.label('matron knows no more')
    s.say("MATRON: I only do the cooking, Sir! Please, don't ask me any more!")
    s.back()
    wrong(s, 'matron', 'cloak', "KEFKA: And what about the CLOAK, hmm?",
          "MATRON: What cloak, Sir? I've had this apron for twenty years!")
    wrong(s, 'matron', 'light', "KEFKA: And who sits in the other tower with a lamp?",
          "MATRON: In the other…? I can't see that far, Sir. Not without my glasses!")

    s.label('caught matron')
    softly(s)
    s.say("KEFKA: How strange! The priestess tells me she hasn't had a crumb since yesterday!")
    s.move(MATRON, rest(4), face(RIGHT), rest(4), face(LEFT), rest(4), face(DOWN), rest(2))
    s.say("MATRON: She…! Oh, dear… It's for a guest, Sir. Some poor thing who isn't feeling well.")
    s.say("KEFKA: A GUEST! And where does she eat, this guest?")
    s.say("MATRON: Not here, Sir! They come and fetch the tray, and that's all I know!")
    s.flag(TRAY)
    s.go('one lie less')


def girl(s):
    s.label('girl')
    s.when(LIGHT, 'girl has told all')
    s.when(CLOAK, 'girl tells more')
    s.say("GIRL: There isn't any new lady here! None at all!")
    s.say("KEFKA: Who said anything about a lady?")
    s.move(GIRL, STARTS, face(DOWN))
    s.say("GIRL: Oh… I'm not supposed to tell!")
    s.say("KEFKA: Of course not! And WHAT aren't you supposed to tell?")
    s.say("GIRL: That the King bought her a cloak! A pretty one, with a hood!")
    s.flag(CLOAK)
    s.back()
    s.label('girl tells more')
    s.say("GIRL: I'm not supposed to tell about the light, either!")
    s.say("KEFKA: Then don't tell anybody! Except ME.")
    s.say("GIRL: It's in the other tower! They say nobody lives there. But I can see it from my window!")
    s.flag(LIGHT)
    s.say("KEFKA: What a clever little girl you are!")
    s.back()
    s.label('girl has told all')
    s.say("GIRL: You won't tell the King I told, will you? I'm going to MARRY him!")
    s.back()


def priestess(s):
    s.label('priestess')
    s.say("PRIESTESS: Forgive me if I don't get up, Sir. I'm fasting. Not a crumb since yesterday!")
    s.flag(FASTS)
    s.when(PLATES, 'priestess has a plate')
    s.say("KEFKA: Not ONE little crumb?")
    s.say("PRIESTESS: Not one, Sir. And if you're looking for a lady, there's nobody here but me.")
    s.back()
    s.label('priestess has a plate')
    s.when(TRAY, 'priestess is alone')
    s.say("KEFKA: How odd! There's a place set for you in the tower!")
    s.say("PRIESTESS: For me? She must have forgotten, Sir…")
    s.move(LEADER, face(DOWN), rest(4))
    s.say("KEFKA: Somebody's lying! I think I'll go and tell the old woman about this…")
    s.back()
    s.label('priestess is alone')
    s.say("KEFKA: Then you won't miss your supper!")
    s.back()


def merchant(s):
    s.label('merchant')
    s.when(FOR_A_GIRL, 'merchant is sold out')
    s.say("MERCHANT: Good day, S… Oh. It's you, Sir. I haven't sold a thing all day!")
    s.say("KEFKA: Not a THING?")
    s.say("MERCHANT: Not so much as a button!")
    s.flag(SOLD_NOTHING)
    holds_up(s, 'merchant', 'cloak')
    s.label('merchant is sold out')
    s.say("MERCHANT: We're closed, Sir! Closed for the day!")
    s.back()
    wrong(s, 'merchant', 'fasts', "KEFKA: And did you know that the priestess isn't eating?",
          "MERCHANT: I sell armor, Sir. Not sandwiches…")
    wrong(s, 'merchant', 'light', "KEFKA: And who buys oil for a lamp in an empty tower?",
          "MERCHANT: Oil, Sir? The castle has its own. You could ask anybody!")

    s.label('caught merchant')
    softly(s)
    s.say("KEFKA: Not so much as a button! But the King bought a CLOAK, didn't he?")
    s.move(MERCHANT, STARTS, face(DOWN))
    s.say("MERCHANT: Oh, THAT cloak! That was…for his mother!")
    s.say("KEFKA: His mother's DEAD, you nitwit!")
    s.move(MERCHANT, face(UP), rest(6), face(DOWN), rest(2))
    s.say("MERCHANT: …It was a very small one, Sir. For a girl. The King's man took it out by the front gate!")
    s.say("KEFKA: OUT by the gate? Then she isn't in the castle itself…")
    s.flag(FOR_A_GIRL)
    s.go('one lie less')


def engineer(s):
    s.label('engineer')
    s.when(NOT_EMPTY, 'engineer has gone pale')
    s.say("ENGINEER: Mind your head, Sir! The stairs in here are broken. It's been shut up for a week!")
    s.say("KEFKA: And there's nobody inside?")
    s.say("ENGINEER: Not a soul, Sir!")
    s.flag(SHUT)
    holds_up(s, 'engineer', 'light')
    s.label('engineer has gone pale')
    s.say("ENGINEER: You won't tell the King it was me, will you, Sir?")
    s.back()
    wrong(s, 'engineer', 'fasts', "KEFKA: And the priestess? What does SHE live on?",
          "ENGINEER: The priestess? I fix stairs, Sir. I wouldn't know…")
    wrong(s, 'engineer', 'cloak', "KEFKA: So that new cloak of the King's isn't in there?",
          "ENGINEER: A cloak, Sir? With all this dust? That'd be a shame!")

    s.label('caught engineer')
    softly(s)
    s.say("KEFKA: Not a soul! Then who burns a lamp up there?")
    s.move(ENGINEER, STARTS, face(DOWN))
    s.say("ENGINEER: A lamp? Oh, that! It's only the sun, Sir. On the window…")
    s.move(LEADER, face(LEFT), rest(4), face(UP), rest(2))
    s.say("KEFKA: The sun's on the OTHER side!")
    s.move(ENGINEER, face(LEFT), rest(3), face(RIGHT), rest(3), face(DOWN), rest(2))
    s.say("ENGINEER: ……\fENGINEER: Please, Sir. I've got a family…")
    s.flag(NOT_EMPTY)
    s.call('one lie less')
    s.when(FOUND, NOTHING, False)
    s.move(LEADER, speed(2), walk(DOWN, 2), walk(LEFT, 1), face(RIGHT))
    s.move(ENGINEER, speed(2), walk(DOWN, 3), walk(RIGHT, 3), face(DOWN))
    s.back()


def thrown_out(s):
    """The wrong lie or the wrong door, and somebody has had enough of him. He keeps what he has learnt."""
    for name, on_watch, looks in (('matron', GUARD_IN_THE_TOWER, LEFT), ('merchant', GUARD_IN_THE_SHOP, UP),
                                  ('engineer', GUARD_BY_THE_TOWER, RIGHT)):
        s.label('out with him from the ' + name)
        s.move(on_watch, STARTS, face(looks))
        s.say("GUARD: Is anything the matter? …Sir Kefka, allow me to show you to the gate.")
        fade_out(s)
        s.call('shown out')
        s.go('hint for the ' + name)

    for name, guard, does, answer, text in (
        ('throne', THRONE_GUARD, STARTS + face(DOWN), "GUARD: In…with the King, Sir!? Allow me to show you to the gate.",
         "KEFKA: People run in and out of that throne room all day long. He'd never hide her THERE!"),
        ('laundry', LAUNDRY_GUARD, STARTS + face(RIGHT), "GUARD: Down there, Sir? With the washing!? Allow me to show you to the gate.",
         "KEFKA: Laundry! Edgar's a fool for a pretty face. He'd never put a lady down there with his dirty SHIRTS!"),
        ('potato', POTATO_GUARD, rest(4), "GUARD: A girl, Sir? Among the potatoes!? Allow me to show you to the gate.",
         "KEFKA: Potatoes! And he looked me straight in the eye. It's the ones who CAN'T that I ought to be talking to!"),
    ):
        s.label(name + ' door')
        s.move(guard, does)
        s.say(answer)
        fade_out(s)
        s.call('shown out')
        s.say(text)
        play_on(s)

    s.label('shown out')
    arrive(s, OWN_CASTLE, 28, 42, DOWN)
    s.move(GATE_GUARD, put(28, 40), face(DOWN), wait=False)
    fade_in(s)
    s.say("GUARD: A safe journey, Sir!")
    s.move(GATE_GUARD, speed(2), walk(RIGHT, 1), face(LEFT))
    s.move(LEADER, rest(4), face(UP), rest(4), face(DOWN))
    s.say("KEFKA: Shown to the door! And so POLITELY! I hate it when they're polite!")
    s.back()

    for name, flag, before, after in (
        ('matron', FASTS, "KEFKA: That old woman and her plates… Has anybody asked the priestess what she had for dinner?",
         "KEFKA: That old woman said something about the PRIESTESS. It's a plate I have to ask her about!"),
        ('merchant', CLOAK, "KEFKA: He hasn't sold a thing, he says. Somebody must have seen something NEW in the castle!",
         "KEFKA: He hasn't sold a thing, he says! Then where did the King get that CLOAK?"),
        ('engineer', LIGHT, "KEFKA: Nobody in that tower… Somebody must have seen something. Somebody with a WINDOW!",
         "KEFKA: Nobody in that tower? Then he can explain that LIGHT to me!"),
    ):
        s.label('hint for the ' + name)
        s.when(flag, 'better hint for the ' + name)
        s.say(before)
        play_on(s)
        s.label('better hint for the ' + name)
        s.say(after)
        play_on(s)


def third(s):
    s.label('one lie less')
    for flag in LIES:
        s.when(flag, 'more lies', False)
    s.do(SONG_DIES_AWAY, 0x80)
    s.flag(SONG_HELD)
    s.flag(FOUND)
    s.quarters(8)
    s.move(LEADER, face(DOWN), rest(10))
    s.say("KEFKA: Somebody who has her supper carried to her. Somebody who needs a cloak. And a lamp in an empty tower…")
    s.quarters(4)
    s.move(LEADER, face(UP), rest(4), face(DOWN))
    s.say("KEFKA: There's only ONE door in this castle where all of that belongs!")
    s.back()
    s.label('more lies')
    s.say("KEFKA: One lie less!")
    as_before(s)
    s.back()


# ---- doors ----

def doors(s):
    for n, (_, _, _, there, x, y, facing) in enumerate(DOORS):
        s.label(door_label(n))
        fade_out(s)
        arrive(s, OWN[there], x, y, facing)
        fade_in(s)
        play_on(s)


# ---- the tower ----

def the_tower(s):
    s.label('tower door')
    s.when(FOUND, NOTHING, False)
    s.do(0x38)
    s.move(LEADER, face(UP))
    s.quarters(3)
    s.move(CAMERA, speed(2), walk(UP, 4))
    s.quarters(5)
    s.below = True
    s.say(140)
    s.quarters(5)
    s.move(LEADER, rest(3), face(DOWN))
    s.say("KEFKA: Which way is right? Why, MY way, of course!")
    s.move(LEADER, face(UP), rest(4))
    s.move(CAMERA, speed(2), walk(DOWN, 4))
    s.move(WATCH, speed(2), walk(LEFT, 5), walk(UP, 1), wait=False)
    s.move(GUARD_BY_THE_TOWER, speed(2), walk(RIGHT, 3), walk(UP, 1))
    s.until_done(WATCH)
    s.below = False
    s.move(LEADER, face(DOWN))
    s.say("GUARD: Sir Kefka? This tower's closed to visitors.")
    s.move(LEADER, face(LEFT), rest(5), face(DOWN))
    s.say("KEFKA: I was only admiring the masonry!")
    s.say("GUARD: The gate's this way, Sir. After you!")
    fade_out(s)
    s.do(0x39)

    arrive(s, OWN_CASTLE, 28, 42, DOWN)
    s.move(GATE_GUARD, put(28, 40), face(DOWN), wait=False)
    s.move(SOLDIER_1, face(UP), wait=False)
    s.move(SOLDIER_2, face(UP), wait=False)
    fade_in(s)
    s.say("GUARD: A safe journey, Sir!")
    s.move(LEADER, speed(2), walk(DOWN, 2), rest(2), face(UP), wait=False)
    s.move(GATE_GUARD, speed(2), walk(RIGHT, 1), face(LEFT))
    s.until_done(LEADER)
    s.move(SOLDIER_1, face(RIGHT))
    s.move(SOLDIER_2, face(LEFT))
    s.below = True
    s.say("SOLDIER: Did you find her, Sir?")
    s.say("KEFKA: She's in the tower. And there are guards all over the place!")
    s.say("SOLDIER: Then…shall we report to the Emperor, Sir?")
    s.move(LEADER, rest(6), face(RIGHT), rest(2))
    s.say("KEFKA: And come back with nothing? NO! Edgar's going to bring her out to me himself!")
    s.say("SOLDIER: Why would he do that, Sir?")
    s.move(LEADER, face(UP), rest(8))
    s.say("KEFKA: When a house is on fire, everybody comes running out.")
    s.move(SOLDIER_1, STARTS, face(RIGHT))
    s.say("SOLDIER: But, Sir! There're people in there!")
    s.move(LEADER, face(LEFT))
    s.say("KEFKA: Well, I should HOPE so!")
    s.quarters(3)
    s.below = False
    fade_out(s)


# ---- the night ----

STARTS_AT = 11, 43                      # well out of the guards' sight
# What burns at each place: some of the changes of the map's tiles that the original makes for the fire.
PASSES_THROUGH = 0x78
DARKENS_GROUND, DARKENS_PEOPLE = 0x50, 0x52     # the commands; what they do is in the operand
LESS_RED, LESS_GREEN, LESS_BLUE, BACK_TO_DAY = 0x93, 0x8B, 0x87, 6 << 5     # one step down to none, or up again
BLOCKS = 14                             # so many changes, one after another
ALL_FIRES = 0xD4AA
WEST_BLOCKS, EAST_BLOCKS, GATE_BLOCKS = (2, 3, 4, 9), (5, 6, 7, 8, 11), (0, 1, 10, 12, 13)


def blocks_of(original):
    out, at = [], ALL_FIRES
    while len(out) < BLOCKS:
        while original[at] == 0x75:     # what was changed is drawn
            at += 1
        if original[at] not in (0x73, 0x74):
            raise ValueError('the fire of Figaro is not what it was')
        length = 5 + original[at + 3] * original[at + 4]
        out.append(bytes((0x74,)) + original[at + 1:at + length])
        at += length
    return out


# And the same flames at the two side doors, where the original has none: up a wall, and at the foot of a door.
UPPER = 0x80                            # of a row: the changes are to the layer in front
UP_A_WALL, AT_A_DOOR = (1, 2, 0x41, 0x04), (1, 2, 0x42, 0x45)
AT_THE_SIDE = ((22, 31, UP_A_WALL), (23, 32, AT_A_DOOR), (26, 36, UP_A_WALL))
AT_THE_LIBRARY = ((34, 31, UP_A_WALL), (33, 32, AT_A_DOOR), (30, 36, UP_A_WALL))


def lights(s, blocks, which):
    for n in which:
        s.do(blocks[n])
    for x, y, flames in {WEST_BLOCKS: AT_THE_SIDE, EAST_BLOCKS: AT_THE_LIBRARY}.get(which, ()):
        s.do(0x74, x, y | UPPER, *flames)
    s.do(0x75)


def gets_dark(s):
    """Most of the red goes, and little of the blue."""
    for part, on_the_ground, on_people in ((LESS_RED, 12, 9), (LESS_GREEN, 8, 6), (LESS_BLUE, 2, 1)):
        s.do(0xB0, on_the_ground, DARKENS_GROUND, part, 0xB1)
        s.do(0xB0, on_people, DARKENS_PEOPLE, part, 0xB1)


def night(s, blocks):
    story_choice.narrate(s, "Night falls over the desert. One after another the lamps of Figaro Castle go out…")
    flags(s, on=(SONG_HELD,))
    plays(s, THE_EMPEROR)
    kefka_leads(s, with_soldiers=True)
    s.map(BY_NIGHT, *STARTS_AT, UP)
    s.do(0x41, LEADER, 0x41, NIGHT_1, 0x41, NIGHT_2)
    fade_in(s)
    s.quarters(3)
    s.below = True
    s.move(NIGHT_1, face(RIGHT))
    s.say("SOLDIER: We've brought the torches, Sir.")
    s.move(LEADER, face(LEFT), rest(2))
    s.say("KEFKA: Torches? What would I want with a TORCH?")
    s.move(LEADER, face(RIGHT), rest(3), pose(0x10), rest(3))
    s.do(0x55, rig.RED, SOUND, 0x51, 0x41, FLAME)
    s.move(NIGHT_2, face(DOWN), rest(1), face(RIGHT), wait=False)
    s.move(NIGHT_1, face(RIGHT))
    s.quarters(6)
    s.say("SOLDIERS: ……!!")
    s.move(LEADER, face(UP))
    s.say("KEFKA: The little door on the left first. Then the library, on the right!\f"
          "KEFKA: And the front gate LAST! Then they'll all have to run to the courtyard. And who'll be waiting there? ME!")
    s.do(0x42, FLAME)
    join_him(s)
    s.below = False
    play_on(s)

    s.label('figaro by night')
    s.do(0x42, NIGHT_1, 0x42, NIGHT_2, 0x42, FLAME)
    s.when(WEST_BURNS, 'light enough')
    s.when(EAST_BURNS, 'light enough')
    gets_dark(s)
    s.label('light enough')
    for burns, guards, which in ((WEST_BURNS, WEST_GUARDS, WEST_BLOCKS), (EAST_BURNS, EAST_GUARDS, EAST_BLOCKS),
                                 (GATE_BURNS, GATE_GUARDS, ())):
        not_yet = s.own_label()
        s.when(burns, not_yet, False)
        for one in guards:
            s.do(0x42, one)
        if which:
            lights(s, blocks, which)
        s.label(not_yet)
    s.back()


def join_him(s):
    """From behind him, to where he stands: the party is shown as one."""
    s.do(PASSES_THROUGH, NIGHT_1, PASSES_THROUGH, NIGHT_2)
    s.move(NIGHT_2, speed(2), walk(UP, 2), walk(LEFT, 1), HIDE, wait=False)
    s.move(NIGHT_1, speed(2), walk(UP, 2), walk(RIGHT, 1), HIDE)
    s.until_done(NIGHT_2)


def come_out(s, at, first, second):
    """The two soldiers, out of the party that is shown as one."""
    s.appears(NIGHT_1, NIGHT_2)
    s.do(PASSES_THROUGH, NIGHT_1, PASSES_THROUGH, NIGHT_2)
    s.move(NIGHT_1, put(*at))
    s.move(NIGHT_2, put(*at))
    s.move(NIGHT_1, speed(2), walk(*first), face(UP), wait=False)
    s.move(NIGHT_2, speed(2), walk(*second), face(UP))
    s.until_done(NIGHT_1)


def go_back_in(s, first, second):
    s.move(NIGHT_1, speed(2), walk(*first), HIDE, wait=False)
    s.move(NIGHT_2, speed(2), walk(*second), HIDE)
    s.until_done(NIGHT_1)


def gets_light(s):
    """The first fire takes the darkness away."""
    s.do(0xB0, 14, DARKENS_GROUND, BACK_TO_DAY, DARKENS_PEOPLE, BACK_TO_DAY)
    s.frames(3)
    s.do(0xB1)


def casts_fire(s, blocks, which):
    s.move(LEADER, face(UP), rest(2), pose(0x10), rest(3))
    s.do(0x55, rig.RED, SOUND, 0x51)
    lights(s, blocks, which)
    gets_light(s)
    s.quarters(3)
    s.do(0x55, rig.RED, SOUND, 0x51)
    s.quarters(5)


def begins_fight(s, battle, lost):
    fight(s, battle, lost)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')


def fires(s, blocks):
    s.label('west fire')
    s.when(WEST_BURNS, NOTHING)
    s.move(WEST_GUARDS[0], face(DOWN))
    s.say("GUARD: Halt! Who's there? …Sir Kefka? At this hour?")
    s.say("KEFKA: I forgot something!")
    s.say("GUARD: Forgot what, Sir?")
    s.move(LEADER, *([LAUGHS] * 3))
    s.say("KEFKA: To say GOODBYE!")
    begins_fight(s, fights.AT_THE_SIDE, 'lost at the side')
    s.map(BY_NIGHT, 22, 38, UP)
    for one in WEST_GUARDS:
        s.do(0x42, one)
    s.do(0x41, LEADER)
    fade_in(s)
    come_out(s, (22, 38), (LEFT, 1), (RIGHT, 1))
    casts_fire(s, blocks, WEST_BLOCKS)
    s.flag(WEST_BURNS)
    s.say("SOLDIER: It's catching, Sir! The whole wing!")
    s.move(GATE_GUARDS[0], STARTS, face(LEFT))
    s.say("CAPTAIN: Fire! …Nobody leaves the gate! That's an order!")
    s.say("KEFKA: Burn! Burn, you miserable heap of STONES!")
    s.go('one more fire')

    s.label('east fire')
    s.when(EAST_BURNS, NOTHING)
    s.move(EAST_GUARDS[0], face(DOWN))
    s.say("GUARD: Keep back! That's the library! Those books are a thousand years old!")
    s.move(LEADER, rest(4))
    s.say("KEFKA: Then they'll be nice and DRY!")
    begins_fight(s, fights.AT_THE_LIBRARY, 'lost at the library')
    s.map(BY_NIGHT, 34, 38, UP)
    for one in EAST_GUARDS:
        s.do(0x42, one)
    s.do(0x41, LEADER)
    fade_in(s)
    come_out(s, (34, 38), (LEFT, 1), (RIGHT, 1))
    casts_fire(s, blocks, EAST_BLOCKS)
    s.flag(EAST_BURNS)
    s.move(GATE_GUARDS[0], face(RIGHT))
    s.say("SOLDIER: All those books, Sir…")
    s.say("KEFKA: Did YOU want to read them?")
    s.go('one more fire')

    s.label('one more fire')
    s.when(WEST_BURNS, 'one side to go', False)
    s.when(EAST_BURNS, 'one side to go', False)
    s.say("KEFKA: And now the front gate!")
    s.do(SONG_DIES_AWAY, 0xC0)
    s.label('one side to go')
    go_back_in(s, (RIGHT, 1), (LEFT, 1))
    play_on(s)

    s.label('gate fire')
    s.when(GATE_BURNS, NOTHING)
    s.when(WEST_BURNS, 'not the gate yet', False)
    s.when(EAST_BURNS, 'not the gate yet', False)
    s.move(GATE_GUARDS[0], face(DOWN))
    s.say("CAPTAIN: Kefka!! You were a guest in this castle!")
    s.move(LEADER, rest(3), face(UP))
    s.say("KEFKA: And nobody so much as brushed my BOOTS!")
    s.say("CAPTAIN: Guards! To me! He doesn't get through this gate!")
    begins_fight(s, fights.AT_THE_GATE, 'lost at the gate')
    s.do(SONG, NO_SONG)
    s.map(BY_NIGHT, 28, 43, UP)
    for one in GATE_GUARDS:
        s.do(0x42, one)
    s.do(0x41, LEADER)
    fade_in(s)
    come_out(s, (28, 43), (LEFT, 1), (RIGHT, 1))
    casts_fire(s, blocks, GATE_BLOCKS)
    s.flag(GATE_BURNS)
    s.move(LEADER, face(DOWN), rest(4))
    s.say("KEFKA: Listen to them! They're all running to the courtyard!")
    s.move(LEADER, face(UP), rest(3))
    s.say("KEFKA: Let's go and say hello to the KING!")
    s.move(NIGHT_1, speed(2), walk(DOWN, 1), face(UP), wait=False)
    s.move(NIGHT_2, speed(2), walk(DOWN, 1), face(UP), wait=False)
    s.move(LEADER, speed(2), walk(UP, 3))
    fade_out(s)
    s.go('barbecue')

    s.label('not the gate yet')
    s.move(LEADER, face(DOWN), rest(3))
    s.say("KEFKA: Not the front gate! If I light it first, they'll all slip out by the side doors!")
    s.move(LEADER, speed(2), walk(DOWN, 1))
    s.back()

    for name, text in (
        ('side', "KEFKA: Ouch! They've got SPEARS! …What am I poking at them for? I've got FIRE!"),
        ('library', "KEFKA: One down, and two still standing… Next time ALL of us go for the SAME one!\f"
                    "KEFKA: And I'll Cure myself before I fall on my face!"),
        ('gate', "KEFKA: As long as that captain's got Potions, they won't let up! Get HIM first! The others are nobody!"),
    ):
        s.label('lost at the ' + name)
        s.do(SONG, NO_SONG, 0x80, trials.POTION, 0x80, trials.POTION)       # for those he has drunk
        kefka_leads(s, with_soldiers=True)
        s.map(BY_NIGHT, *STARTS_AT, UP)
        s.do(0x41, LEADER)
        s.move(NIGHT_1, face(RIGHT), wait=False)
        s.move(NIGHT_2, face(LEFT), wait=False)
        s.do(0x41, NIGHT_1, 0x41, NIGHT_2)
        s.move(LEADER, pose(KNEELS))
        fade_in(s)
        s.say("SOLDIER: Are you hurt, Sir?")
        s.move(LEADER, rest(6), face(DOWN), rest(3), face(UP))
        s.say(text)
        if name != 'gate':
            plays(s, THE_EMPEROR)
        join_him(s)
        play_on(s)


# ---- the original's again ----

SOLDIER_IN_THE_YARD, LIBRARY_DOOR_OPEN = 0x315, 0x1FF


def as_that_night(s):
    """The original's flags, as they stand when the fire breaks out."""
    flags(s, on=(PRESENT, SONG_HELD, 0x30E, SOLDIER_IN_THE_YARD, LIBRARY_DOOR_OPEN), off=(0x30D, 0x311, 0x313, NO_DASH))


def barbecue(s, original):
    s.label('barbecue')
    heroes(s, EDGAR)
    for one, palette in ((TERRA, 2), (LOCKE, 1)):
        s.do(0x7F, one, one, 0x40, one, one, 0x37, one, one, 0x43, one, palette)
    as_that_night(s)
    plays(s, THE_EMPEROR)
    s.do(original[0x70C4:0x714A])
    s.quarters(4)
    s.say(144)
    s.move(EDGAR, speed(2), walk(UP, 9))
    s.do(original[0x5FBA:0x62C4])
    s.label('armors')
    for one, level in ((TERRA, KEFKAS_LEVEL), (LOCKE, HEROES_LEVEL), (EDGAR, HEROES_LEVEL)):
        s.do(LEVEL, one, level, 0x88, one, 0, 0)
    soldier(s, *SOLDIERS[1])
    s.do(0x89, CUSTER, fights.IN_ARMOR, 0)
    s.do(0x38)                          # as in the original since the castle: the camera goes its own way
    s.do(original[0x62C4:0x6383])
    s.do(DEFEAT_LEADS_TO)
    s.to('armor lost')
    s.do(FIGHT, 0, fights.IN_THE_DESERT, struct.pack('<H', fights.THE_ARMORS))
    s.do(original[0x6386:0x641E])
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    s.do(0x88, CUSTER, 0, 0)
    fade_out(s)
    flags(s, off=(SOLDIER_IN_THE_YARD, LIBRARY_DOOR_OPEN, SONG_HELD, *CHAPTER_FLAGS))
    s.do(0x76, CHAPTER)
    s.go('back to the choice')

    s.label('armor lost')
    s.do(SONG, NO_SONG)
    s.map(CASTLE, 36, 50, DOWN)
    s.do(0x42, LEADER)
    s.move(0x14, put(36, 50), face(LEFT), wait=False)
    s.do(0x41, 0x14)
    fade_in(s)
    s.move(0x14, *([STARTS] * 2), face(DOWN))
    s.say("KEFKA: You're sitting in a suit of ARMOR! They're riding on BIRDS!")
    s.say("KEFKA: Get back in there! And if it's falling to pieces, use the HEAL FORCE!")
    fade_out(s)
    s.do(SONG, LOCKES_SONG)
    s.go('armors')


def battles_of_its_own(pack, english):
    """What it adds to the battles."""
    fights.build(pack, english)
