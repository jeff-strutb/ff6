"""kefka_chapter.py: a chapter of the story as Kefka lives it: how he comes by the poison, how he talks the Emperor into
calling General Leo away from Doma, and how the poison gets into the river.

It begins where the heroes' story looks away and ends where that looks back. What is said while they are there is the
game's own, message for message. Its two maps are the Imperial palace and the camp before Doma once more, with other
people on them; a third is the place where the player chooses whose story goes on (story_choice.py). Everything is run
by event scripts, which stand behind the others, and by those who watch and are overheard (src/field/field_watch.c). His
study is in kefka_study.py, what he learns there in kefka_room.py, and the battles in kefka_trials.py.

It is written in English only: with the game in Japanese a game that was won goes on as it always did.
"""
import struct

from . import (bonus_words as words, field_map, kefka_battles, kefka_bay, kefka_crown, kefka_factory, kefka_figaro, kefka_gate,
               kefka_judgment, kefka_narshe, kefka_room, kefka_ruse, kefka_slots, kefka_statues, kefka_study,
               kefka_trials as trials, kefka_workrooms, kefka_worldfall, story_choice, world_ground)
from .event_writer import (CAMERA, DOWN, DOWN_LEFT, HIDE, JUMP, JUMP_HIGH, LEADER, LEFT, RIGHT, SHOW, UP,
                           UP_RIGHT, Writer, face, over_again, pose, put, rest, speed, walk)
from .kefka_battles import WITH_SABIN
from .kefka_common import (AFTER_A_BATTLE, BAY, BOWS, BOWS_AWAY, BURNS, CAMP, CHOICE, FLOOR, RESEARCH, OFFICE, FAMOUS_LAUGH,
                           IS_FIRE, IS_FISH, IS_GESTAHL, IS_GUARD, IS_KEFKA, IS_LEO, IS_SABIN, IS_SOLDIER, KEFKA,
                           KEFKAS_THEME, KNEELS, LAB, LAUGHS, LIES, PRISON, UNUSED,
                           NO_DASH, NO_SONG, NOTHING, PALACE, PRESENT, SHOCKED, SONG, SONG_DIES_AWAY, SONG_HELD,
                           SOUND, STARTS, STUDY,
                           INJECTION, WORKROOM, YARD,
                           arrive, ask_known, fade_in, fade_out, play_on)
from .kefka_gate import AS_ON_THE_MAP, DEFEAT_LEADS_TO, FIGHT, LEVEL

OLD_MAPS, OLD_MESSAGES = 432, 3262
LATER = kefka_statues, kefka_worldfall, kefka_judgment, kefka_figaro, kefka_narshe
WITH_SLOTS = kefka_factory, kefka_gate, *LATER
ORIGINALS = {PALACE: 250, CAMP: 117, CHOICE: 9, LAB: 274, WORKROOM: 274, YARD: 243, FLOOR: 263, RESEARCH: 274, OFFICE: 250,
             PRISON: 250, UNUSED: 274, STUDY: 274, BAY: 274, INJECTION: 274}
TITLE = 20                              # of a map's properties
TITLES = {LAB: 51, WORKROOM: 62, FLOOR: 62, RESEARCH: 51, BAY: 62, INJECTION: 62}     # which the original shows on other maps
NEW_MESSAGES, SCRIPT_ROOM = 4096, 0x30000

DOMA = 121
CHAPTER = 0                             # its number among story_choice.CHAPTERS
# What follows the two menus where a saved game is chosen, before the opening and behind it: on to a new game, here, if
# none was, or else the loaded one begins. Both are now decided by story_choice.py.
AFTER_THE_MENUS = {0x5E24: 0x5E2C, 0x5EA0: 0x29A4F}

# ---- people and pictures ----

CYAN, SABIN_HIMSELF = 0x02, 0x05     # as characters, and not people of a map
NO_MAGIC_POINTS = 0xFD                  # CHANGE_TO_NONE (src/field/event_vitals.c)
KEFKA_NAME, CYAN_PALETTE = 0x29, 0x04
POURS = pose(0x10) + rest(3) + pose(0x11) + rest(3)

# ---- event flags ----

(KNOWS_LEO, KNOWS_CHEERS, KNOWS_FEAR, WAS_SEEN, _, JAR, WEAK, STRONGER, ALL_DEAD, LEO_LURED, LOST_JAR,
 CHASED, POURING, _, _, _, POURED, COMPLAINED) = range(0x20, 0x32)
KNOWS_HOW = 0x44                        # he has filled a vial: Poison first, then Bio

# ---- the palace ----

(GUARD, LOOKOUT_1, SPEAKER_1, LOOKOUT_2, SPEAKER_2, LOOKOUT_3, SPEAKER_3, GESTAHL, GUARD_LEFT, GUARD_RIGHT
 ) = range(0x10, 0x1A)
PALACE_PEOPLE = (
    (25, 31, IS_GUARD, DOWN, 'guard'),
    (15, 31, IS_SOLDIER, UP, 'hushed'), (17, 31, IS_SOLDIER, LEFT, 'hushed'),
    (21, 24, IS_SOLDIER, UP, 'hushed'), (20, 24, IS_SOLDIER, RIGHT, 'hushed'),
    (49, 33, IS_GUARD, UP, 'hushed'), (48, 33, IS_GUARD, RIGHT, 'hushed'),
    (54, 15, IS_GESTAHL, DOWN, NOTHING), (52, 13, IS_GUARD, DOWN, NOTHING), (56, 13, IS_GUARD, DOWN, NOTHING),
    *kefka_room.PEOPLE,
)
PALACE_SQUARES = (
    *((x, 12, 'to the throne') for x in (22, 23, 24)), *((x, 35, 'from the throne') for x in (53, 54, 55)),
    (53, 18, 'audience from the left'), (54, 18, 'audience'), (55, 18, 'audience from the right'),
    *kefka_room.SQUARES,
)

# ---- the camp ----

(CHEMIST, LEO, MESSENGER, PIGEON_SOLDIER, SABIN, HELPER_1, HELPER_2, HELPER_3, LAST_HELPER, FISH_1, FISH_2, FISH_3,
 WITNESS) = range(0x10, 0x1D)
HELPERS = HELPER_1, HELPER_2, HELPER_3
CAMP_PEOPLE = (
    (42, 22, IS_SOLDIER, RIGHT, 'chemist'), (41, 31, IS_LEO, LEFT, 'leo'), (45, 28, IS_SOLDIER, LEFT, 'messenger'),
    (30, 31, IS_SOLDIER, RIGHT, NOTHING), (39, 31, IS_SABIN, LEFT, NOTHING),
    (31, 30, IS_SOLDIER, DOWN, 'idler'), (26, 32, IS_SOLDIER, UP, 'idler'), (21, 30, IS_SOLDIER, DOWN, 'idler'),
    (16, 30, IS_SOLDIER, RIGHT, 'idler'),
    (48, 33, IS_FISH, RIGHT, NOTHING), (50, 35, IS_FISH, LEFT, NOTHING), (51, 32, IS_FISH, DOWN, NOTHING),
    (12, 29, IS_SOLDIER, LEFT, 'witness'),
)
RIVER_TILE = 0x51
RIGHT_EDGE, CAMP_COLUMNS = 18, 54       # of a map's properties; the original's camera stops short of the river
BEHIND_THE_WALL = (48, 18, 8, 14), (46, 42, 10, 3)      # where the original has one column over and over
# The river by the tent, and what leads from each square to where he empties the vial.
WATERSIDE = ((31, walk(DOWN, 2)), (32, walk(DOWN, 1)), (33, b''), (34, walk(UP, 1)), (35, walk(UP, 2)), (36, walk(UP, 3)),
             (37, walk(UP, 4)))
# The other bank: the last square before the water by row. From there, or from the one beside it, he goes along the water
# to where the river is wide.
BANK = {27: 1, 28: 1, 29: 1, 30: 1, 31: 2, 32: 3, 33: 3, 34: 3, 35: 4, 36: 4, 37: 5, 38: 6, 39: 6, 40: 6}
POURS_AT = 33


def along_the_bank(x, y):
    out = b''
    while y != POURS_AT:
        way = 1 if y < POURS_AT else -1
        there = max(BANK[y], BANK[y + way])         # one goes round a corner of the water, not across it
        out += walk(RIGHT, there - x) if there > x else walk(LEFT, x - there)
        out += walk(DOWN if way > 0 else UP, 1)
        x, y = there, y + way
    return out + walk(LEFT, x - BANK[y])


CAMP_SQUARES = (
    *((46, y, 'test from %d' % y) for y, _ in WATERSIDE),
    *((x + dx, y, 'pour from %d %d' % (x + dx, y)) for y, x in BANK.items() for dx in (0, 1)),
)
TENT_SCRIPTS = 0x10EED, 0x10EF8         # the light in the tents, by the original's squares


def beginning(s):
    s.label('kefka')
    story_choice.introduce(s, "General Leo lays siege to Doma.\nBack in Vector, Kefka has a plan to bring the castle to its knees…")
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, KEFKA_NAME, trials.KEFKA_FIGURES, IS_KEFKA)
    kefka_room.makes_kefka_a_fighter(s, KEFKA)
    for number in (SONG_HELD, NO_DASH):
        s.flag(number, False)
    s.do(0xA5)
    s.to('back to the choice')
    s.do(0xEE)
    s.to('what he knows')
    s.go('room begins')

    s.label('palace begins')
    fade_out(s)
    arrive(s, PALACE, 23, 34, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 3))
    s.move(GUARD, face(LEFT), rest(3))
    s.say('GUARD: Sir Kefka!\nThe Emperor didn\'t send for you.')
    s.move(LEADER, face(RIGHT), rest(4))
    s.say("KEFKA: So what? I have something to tell HIM!")
    s.say('GUARD: …He\'s on the throne, Sir.\nBut wait until he speaks to you!')
    s.move(GUARD, face(DOWN))
    s.move(LEADER, face(LEFT), rest(8), face(DOWN), rest(4))
    s.say("KEFKA: They always stop talking when I walk in! I'll have to sneak up on them…")
    play_on(s)


# ---- the palace ----

LOOKS = {                               # which way a lookout turns, and for how long
    1: ((UP, 14), (DOWN, 20), (RIGHT, 28), (LEFT, 24)),
    2: ((UP, 20), (LEFT, 20), (DOWN, 26)),
    3: ((UP, 26), (LEFT, 18), (RIGHT, 26), (DOWN, 16)),
}
TALKS = (
    (1, LOOKOUT_1, SPEAKER_1, 6, 4, LEFT, KNOWS_LEO,
     'SOLDIER: Still no news from Doma?\fSOLDIER: General Leo is waiting for them to surrender. '
     'He won\'t risk a single man if he doesn\'t have to.',
     'KEFKA: Won\'t risk them!? What does he think soldiers are FOR!?'),
    (2, LOOKOUT_2, SPEAKER_2, 5, 2, RIGHT, KNOWS_CHEERS,
     "SOLDIER: Did you hear them cheer when General Leo rode out?\fSOLDIER: The Emperor heard it, too. He didn't "
     "look very happy about it…",
     "KEFKA: Hmph! Nobody ever cheers for ME!"),
    (3, LOOKOUT_3, SPEAKER_3, 4, 2, RIGHT, KNOWS_FEAR,
     'GUARD: Another double watch? What\'s the Emperor so afraid of?\f'
     'GUARD: The Returners! He says he\'d sleep better with General Leo at his door.',
     'KEFKA: Leo again!? …But if the Emperor\'s that scared, I can use it!'),
)
GUARDS_TALK = 3,                        # which of them are guards, whose pictures have no other poses than their steps
WHEN_SEEN = {                           # how to get past each of them, by LOOKS
    1: 'That one by the wall keeps looking around! I\'ll back off, and creep in when he looks the other way.',
    2: 'He saw me coming! But he never looks to the right… I\'ll back off, and come in from that side.',
    3: 'Those guards have sharp eyes! I\'ll back off, and wait until that one turns his back.',
}


def palace(s, dark_tile):
    s.label('palace opens')
    s.do(0x73, 22, 29, 3, 2, 0x08, 0x09, 0x0A, 0x18, 0x19, 0x1A)       # the door stands open
    kefka_room.opens(s, dark_tile)
    for n, *_ in TALKS:
        s.call('lookout %d' % n)
    s.back()

    for n, lookout, speaker, sight, hearing, facing, knows, talk, answer in TALKS:
        s.label('lookout %d' % n)
        s.move(speaker, face(facing), wait=False)
        s.move(lookout, over_again(b''.join(face(way) + rest(turns) for way, turns in LOOKS[n])), wait=False)
        s.when(knows, 'known %d' % n)
        s.watch(lookout, sight, hearing, 'seen %d' % n, 'heard %d' % n)
        s.label('known %d' % n)
        s.back()

        s.label('seen %d' % n)
        startled, bowed = (STARTS, face(DOWN)) if n in GUARDS_TALK else (pose(SHOCKED) + rest(3), pose(BOWS))
        s.move(lookout, startled, bowed, rest(2), wait=False)
        s.move(speaker, face(DOWN), rest(3), bowed, rest(2))
        s.when(WAS_SEEN, 'seen again %d' % n)
        s.flag(WAS_SEEN)
        s.say('S…Sir Kefka!')
        s.say('KEFKA: Well, go on!\nWhat were you saying?')
        s.say('Nothing, Sir.\nNothing at all.')
        s.go('seen over %d' % n)
        s.label('seen again %d' % n)
        s.say('Sir Kefka!\n……')
        s.label('seen over %d' % n)
        s.say('KEFKA: Phooey! ' + WHEN_SEEN[n])
        s.call('lookout %d' % n)
        s.back()

        s.label('heard %d' % n)
        s.watch_ends(lookout)
        s.flag(knows)
        s.move(lookout, face((facing + 2) & 3), wait=False)
        s.move(LEADER, rest(3))
        s.say(talk)
        s.move(LEADER, face(DOWN), rest(6))
        s.say(answer)
        s.move(lookout, startled, bowed, wait=False)
        s.move(speaker, startled, bowed)
        s.back()

    s.label('hushed')
    s.say('……Sir!')
    s.back()
    s.label('guard')
    s.say("GUARD: Don't speak until the Emperor does, Sir. And he hates being told what to do!")
    s.back()

    s.label('what he knows')
    s.when(POURING, 'thinks of pouring')
    s.when(CHASED, 'nothing more')
    s.when(JAR, 'thinks of the river')
    for number in (WEAK, STRONGER, LOST_JAR):
        s.when(number, 'thinks of the jar')
    kefka_room.thoughts(s)
    known = ((KNOWS_LEO, 'Leo\'s just sitting there at Doma. He won\'t risk a single man.'),
             (KNOWS_CHEERS, 'The men cheer for Leo. The Emperor heard it, and he didn\'t like it!'),
             (KNOWS_FEAR, 'The Emperor\'s afraid of the Returners. He\'d sleep better with Leo at his door!'))
    for number, _ in known:
        s.when(number, 'knows something')
    s.say('KEFKA: If I can get behind those two…')
    s.back()
    s.label('knows something')
    for number, text in known:
        unknown = s.own_label()
        s.when(number, unknown, False)
        s.say('KEFKA: ' + text)
        s.label(unknown)
    s.back()
    s.label('thinks of pouring')
    s.say("KEFKA: The river's right there on the left! All I have to do is walk up to it…")
    s.back()
    s.label('thinks of the river')
    s.when(LEO_LURED, 'the way is clear')
    s.when(STRONGER, 'leo is in the way')
    s.label('the way is clear')
    s.say("KEFKA: The river's down there on the right. Let's see how the fish like it! But Leo mustn't see me…")
    s.back()
    s.label('leo is in the way')
    s.say("KEFKA: Leo never leaves that path! One of my soldiers will have to get rid of him…")
    s.back()
    s.label('thinks of the jar')
    s.say('KEFKA: Back to my tent.\nI need another empty vial!')
    s.label('nothing more')
    s.back()

    s.label('to the throne')
    fade_out(s)
    arrive(s, PALACE, 54, 33, UP)
    fade_in(s)
    play_on(s)
    s.label('from the throne')
    fade_out(s)
    arrive(s, PALACE, 23, 14, DOWN)
    fade_in(s)
    play_on(s)


def gestahl(s, text):
    s.say('GESTAHL: ' + text)


# What he says to himself when it went wrong: what he should have done, or, if he has not heard yet what he needed for it,
# where he can.
SPOKE_FIRST = 'He always has to speak first! Next time I\'ll hold my tongue until he does.'
ANSWERED = 'There are some questions you just don\'t answer! Next time I won\'t say a word.'
TOOK_CREDIT = 'He has to think of it HIMSELF! Next time I\'ll tell him how wise he is.'
ON_DOMA = ('I should have started with Doma. It still hasn\'t fallen, and that\'s Leo\'s fault!', KNOWS_LEO,
           'I need some dirt on Leo! Those soldiers to the left of the front doors are whispering about something…')
ON_CHEERS = ('He LIKES how Leo spoils the men! But he won\'t like who they\'re cheering for…', KNOWS_CHEERS,
             'I need some more dirt on Leo! Those two by the stairs in the great hall saw him ride out…')
ON_FEAR = ('He won\'t punish Leo. But he\'d call him home, if he was worried about his own neck…', KNOWS_FEAR,
           'He won\'t punish Leo. But he\'s worried about something! Those guards in the corner must know…')


def thrown_out(s, right, knows=None, where=None):
    below, s.below = s.below, False     # the window: down there he stands low on the screen
    s.call('thrown out')
    if knows is not None:
        not_yet = s.own_label()
        s.when(knows, not_yet, False)
    s.say('KEFKA: Phooey! ' + right)
    play_on(s)
    if knows is not None:
        s.label(not_yet)
        s.say('KEFKA: Phooey! ' + where)
        play_on(s)
    s.below = below


def audience(s):
    s.below = True                      # the throne is at the top of the picture
    s.label('audience from the left')
    s.move(LEADER, speed(1), walk(RIGHT, 1))
    s.go('audience')
    s.label('audience from the right')
    s.move(LEADER, speed(1), walk(LEFT, 1))
    s.label('audience')
    s.move(LEADER, speed(1), walk(UP, 1), rest(3), pose(BOWS_AWAY), rest(8))
    s.quarters(8)
    s.ask(None, ('(Speak.)', 'spoke first'), ('(Wait.)', 'waited'))
    s.label('spoke first')
    s.say("KEFKA: My Emperor! I…")
    gestahl(s, "Silence! I did not call for you!")
    thrown_out(s, SPOKE_FIRST)
    s.label('waited')
    s.move(GESTAHL, face(LEFT), rest(20), face(DOWN), rest(10))
    s.quarters(6)
    s.ask(None, ('(Speak.)', 'spoke first'), ('(Wait.)', 'waited twice'))
    s.label('waited twice')
    s.quarters(8)
    gestahl(s, '…Well, Kefka?\nWhat is it?')
    ask_known(s, [(KNOWS_LEO, 'Doma hasn\'t fallen.', 'says doma'), (KNOWS_CHEERS, 'The men cheer for Leo.', 'gossip'),
                  (KNOWS_FEAR, 'Who\'s guarding YOU?', 'too early'), (None, 'Give me Leo\'s army!', 'wants the army')])
    s.label('gossip')
    gestahl(s, "You bother me with gossip!?")
    thrown_out(s, *ON_DOMA)
    s.label('too early')
    gestahl(s, "I have a palace full of guards! And not one of them bothers me with questions! Leave me!")
    thrown_out(s, *ON_DOMA)
    s.label('wants the army')
    gestahl(s, "To YOU!?\nDon't make me laugh! Leave me!")
    thrown_out(s, *ON_DOMA)

    s.label('says doma')
    s.say('KEFKA: Doma hasn\'t fallen, my Emperor. Leo is waiting for them to surrender. '
          'He won\'t risk your soldiers!')
    gestahl(s, "He takes good care of my army. That's why I chose him.")
    ask_known(s, [(KNOWS_CHEERS, 'How they love him for it!', 'says cheers'),
                  (KNOWS_FEAR, 'Who\'s guarding YOU?', 'not yet'), (None, 'He\'s a coward!', 'coward')])
    s.label('not yet')
    gestahl(s, "As long as Leo leads my army, I have nothing to fear! Now, go!")
    thrown_out(s, *ON_CHEERS)
    s.label('coward')
    gestahl(s, "How dare you! You've never even seen the front lines! Get out!")
    thrown_out(s, *ON_CHEERS)

    s.label('says cheers')
    s.say('KEFKA: And how they love him for it! I could hear them cheering all the way up in my room!')
    s.move(GESTAHL, face(RIGHT), rest(24))
    gestahl(s, '……I heard it.')
    s.move(GESTAHL, rest(12), face(DOWN), rest(4))
    gestahl(s, "Do they cheer like that for ME?")
    s.ask(None, ('Not even close!', 'much louder'), ('(Say nothing.)', 'says nothing'))
    s.label('much louder')
    s.move(GESTAHL, rest(8))
    gestahl(s, 'Watch your tongue!')
    thrown_out(s, ANSWERED)
    s.label('says nothing')
    s.quarters(10)
    s.move(GESTAHL, face(RIGHT), rest(16))
    gestahl(s, '………\nI see.')
    s.quarters(4)
    ask_known(s, [(KNOWS_FEAR, 'Who\'s guarding YOU?', 'says who guards'),
                   (None, 'Take his army away!', 'take it away'),
                  (None, 'Leo wants your throne!', 'slanders him')])
    s.label('take it away')
    gestahl(s, 'He is the best general I have.\nBe careful, Kefka.')
    thrown_out(s, *ON_FEAR)
    s.label('slanders him')
    gestahl(s, "Leo!? He'd sooner cut off his own arm! Don't lie to me, Kefka!")
    thrown_out(s, *ON_FEAR)

    s.label('says who guards')
    s.say("KEFKA: And who's guarding YOU, my Emperor? The Returners could be anywhere… and your best general is so far away!")
    s.move(GESTAHL, rest(12), face(DOWN), rest(6))
    gestahl(s, 'Anywhere…')
    s.quarters(6)
    gestahl(s, "Leo belongs here, at my side. And I can keep an eye on him!\fYes… I'll call him home at once!")
    gestahl(s, "Why didn't anyone think of that before?")
    s.ask(None, ('But I just said so!', 'said so'), ('How wise of you!', 'how wise'))
    s.label('said so')
    gestahl(s, "You!? Hmmm…\nNo. I'll have to think it over.")
    thrown_out(s, TOOK_CREDIT)

    s.label('how wise')
    s.say('KEFKA: How wise of you!\nI would never have thought of it!')
    s.move(LEADER, rest(6))
    s.say('KEFKA: But, my Emperor, what about Doma? Somebody has to stay and finish it.')
    s.move(GESTAHL, rest(10))
    gestahl(s, 'Then YOU finish it.')
    s.quarters(4)
    gestahl(s, 'I don\'t care how you do it, Kefka. And I don\'t want to hear about it.')
    s.move(LEADER, rest(6), pose(BOWS_AWAY), rest(12), speed(1), walk(DOWN, 7))
    s.move(LEADER, rest(10), LAUGHS * 6)
    s.say("KEFKA: So much for Leo! Let HIM stand by the door like a dog!")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: I'll hand him Doma by tomorrow! Soon he won't make a move without asking ME first… And THEN…!")
    s.move(LEADER, LAUGHS * 5, speed(2), walk(DOWN, 4), wait=False)
    s.quarters(4)
    fade_out(s)
    s.until_done(LEADER)
    s.go('camp begins')

    s.below = False
    s.label('thrown out')
    s.move(GESTAHL, face(UP), rest(6))
    s.move(LEADER, pose(SHOCKED), rest(6))
    fade_out(s)
    arrive(s, PALACE, 54, 31, DOWN)
    fade_in(s)
    s.back()


# ---- the camp: trying the poison ----

SWIMS = {
    FISH_1: speed(1) + walk(RIGHT, 2) + rest(5) + walk(LEFT, 2) + rest(9),
    FISH_2: speed(1) + walk(LEFT, 2) + rest(12) + walk(RIGHT, 2) + rest(4),
    FISH_3: speed(1) + walk(DOWN, 4) + rest(7) + walk(UP, 4) + rest(3),
}
TINTS = (0x37, 0x31, 0x31), (0x27, 0x37, 0x39), (0x33, 0x3A, 0x3A)      # the river's colours, as in the original


def tint(s, times, pause=11):
    s.do(0xB0, times)
    for one in TINTS:
        s.do(0x51, *one)
    s.frames(pause)
    s.do(0xB1)


def swims(s, *fish):
    for one in fish:
        s.move(one, over_again(SWIMS[one]), wait=False)


def dies(s, one, wait=True):
    s.move(one, speed(3), walk(RIGHT, 1), walk(LEFT, 1), walk(RIGHT, 1), rest(4), speed(1), walk(LEFT, 1), rest(10),
           pose(0x07), rest(1), wait=wait)


def leos_rounds(s):
    """At the far end he has his back turned for long enough to get to the water. The third time he keeps to the way out,
    and nobody gets past him."""
    s.label('leo\'s rounds')
    s.when(STRONGER, 'leo keeps watch')
    s.when(WEAK, 'leo\'s short way')
    s.rounds(LEO, 35, 41, (24, 8), DOWN)
    s.go('leo looks')
    s.label('leo\'s short way')
    s.rounds(LEO, 35, 41, (44, 12), UP)
    s.label('leo looks')
    s.when(JAR, 'nothing more', False)
    s.watch(LEO, 6, 0, seen='leo sees the jar')
    s.back()
    s.label('leo keeps watch')
    s.rounds(LEO, 39, 41, (10, 10), UP)
    s.when(JAR, 'nothing more', False)
    s.watch(LEO, 6, 2, seen='leo sees the jar', heard='leo sees the jar')
    s.back()


def testing(s):
    s.label('camp opens')
    for x, y, columns, rows in BEHIND_THE_WALL:
        s.do(0x73, x, y, columns, rows, bytes((RIVER_TILE,)) * (columns * rows))
    s.when(POURING, 'river opens')
    s.when(CHASED, 'chase opens')
    s.do(0x42, PIGEON_SOLDIER, 0x42, SABIN, 0x42, LAST_HELPER, 0x42, WITNESS)
    s.when(STRONGER, 'one fish left')
    swims(s, FISH_1, FISH_2)
    s.go('last fish')
    s.label('one fish left')
    s.do(0x42, FISH_1, 0x42, FISH_2)
    s.label('last fish')
    swims(s, FISH_3)
    s.when(LEO_LURED, 'leo is gone')
    s.call('leo\'s rounds')
    s.back()
    s.label('leo is gone')
    s.do(0x42, LEO, 0x42, MESSENGER)
    s.back()

    s.label('camp begins')
    arrive(s, CAMP, 42, 24, UP, name=True)
    s.do(0x63, 0x0B)
    fade_in(s)
    s.quarters(9)                       # the camp's name has the window for as long
    s.move(LEADER, speed(1), walk(UP, 1), rest(2))
    s.move(CHEMIST, face(DOWN), rest(2))
    s.say("SOLDIER: Here are the vials you sent for, Sir. But they're all empty…")
    s.say("KEFKA: Of course they're empty, you fool! I haven't filled them yet!")
    s.call('fill vial')
    s.say("SOLDIER: Filled them? With what, Sir…?")
    s.say("KEFKA: Something for the river! But we'll try it on the fish first!")
    s.say('SOLDIER: …The General\'s making his rounds, Sir. If he sees you with that vial…')
    s.move(CHEMIST, face(RIGHT))
    play_on(s)

    s.label('chemist')
    s.when(JAR, 'careful')
    s.when(STRONGER, 'third jar')
    s.when(WEAK, 'second jar')
    s.say('SOLDIER: Another empty vial, Sir. The General looked awfully mad…')
    s.go('mix another')
    s.label('careful')
    s.say('SOLDIER: Be careful with that, Sir. The General\'s out there.')
    s.back()
    s.label('second jar')
    s.when(LOST_JAR, 'mix another')
    s.say('SOLDIER: Did it work, Sir?')
    s.say("KEFKA: They hardly noticed! It has to be stronger!")
    s.say('SOLDIER: That much would make a man sick for a month, Sir.')
    s.say("KEFKA: Sick!? I don't want them SICK!")
    s.go('mix another')
    s.label('third jar')
    s.when(LOST_JAR, 'mix another')
    s.say("SOLDIER: Two out of three, Sir? That's enough to beat any army!")
    s.say("KEFKA: ALL of them, you fool! I want ALL of them!")
    s.say("SOLDIER: ……Yes, Sir.\nHere's another vial.")
    s.label('mix another')
    s.flag(LOST_JAR, False)
    fade_out(s)
    s.quarters(4)
    arrive(s, CAMP, 42, 23, UP)
    s.do(0x63, 0x0B)
    fade_in(s)
    s.call('fill vial')
    play_on(s)

    s.label('fill vial')
    s.when(KNOWS_HOW, 'cast poison')
    s.flag(KNOWS_HOW)
    s.say("Kefka uncorks an empty vial.")
    s.ask(None, ("Cast Poison", 'cast poison'), ("Cast Bio", 'bio first'))
    s.label('bio first')
    s.say("KEFKA: No, no! The Poison goes in FIRST!")
    s.label('cast poison')
    s.move(LEADER, pose(0x16), rest(5))
    s.do(SOUND, 0x50, 0x55, 0x40)
    s.quarters(2)
    s.when(STRONGER, 'last batch')
    s.when(WEAK, 'stronger batch')
    s.say("The vial fills with a green mist.")
    s.say("KEFKA: Now, a touch of Bio…")
    s.go('cast bio')
    s.label('stronger batch')
    s.say("KEFKA: A little MORE Bio this time!")
    s.go('cast bio')
    s.label('last batch')
    s.say("KEFKA: Now for EVERYTHING I've got!")
    s.label('cast bio')
    s.move(LEADER, pose(0x10), rest(6))
    s.do(SOUND, 0x51, 0x55, 0xA0)
    s.quarters(3)
    s.move(LEADER, face(UP))
    s.say("The mist turns to a dark liquid.\nKefka seals the vial.")
    s.flag(JAR)
    s.back()

    leos_rounds(s)
    s.label('leo')
    s.say('LEO: I don\'t need you here, Kefka. Stay in your tent.')
    s.back()
    s.label('leo sees the jar')
    s.watch_ends(LEO)
    s.move(LEO, rest(1), pose(SHOCKED), rest(4))
    s.move(LEADER, pose(SHOCKED), rest(3))
    s.when(COMPLAINED, 'leo sees another')
    s.say('LEO: Kefka!\nWhat is in that vial?')
    s.say("KEFKA: Just a little medicine!")
    s.say("LEO: Then our wounded can use it.\nHand it over.")
    s.go('jar lost')
    s.label('leo sees another')
    s.say('LEO: Another one?\nGive it to me, Kefka.')
    s.label('jar lost')
    s.flag(JAR, False)
    s.flag(LOST_JAR)
    fade_out(s)
    arrive(s, CAMP, 42, 24, UP)
    s.do(0x63, 0x0B)
    fade_in(s)
    s.when(COMPLAINED, 'back in the tent')
    s.flag(COMPLAINED)
    s.say("KEFKA: Take it, then!\nI can always make more!")
    s.label('back in the tent')
    s.when(STRONGER, 'he never leaves')
    s.say("KEFKA: Phooey! Next time I'll wait until his back is turned.")
    play_on(s)
    s.label('he never leaves')
    s.say("KEFKA: Phooey! He never leaves that path. One of my soldiers will have to get rid of him…")
    play_on(s)

    s.label('messenger')
    s.when(STRONGER, 'messenger listens')
    s.say('SOLDIER: The General makes the rounds himself, Sir. Up and down, all day long.')
    s.back()
    s.label('messenger listens')
    s.say('SOLDIER: The General won\'t leave that path, Sir. But if one of us got hurt, he\'d come running!')
    s.ask(None, ('One of you IS hurt.', 'the lie'), ('Tell him to go away!', 'refuses'))
    s.label('refuses')
    s.say('SOLDIER: I…can\'t tell the General that, Sir.')
    s.back()
    s.label('the lie')
    s.move(MESSENGER, pose(SHOCKED), rest(3))
    s.say('SOLDIER: What!? Where?')
    s.say("KEFKA: Down by the gate! And he's asking for Leo!")
    s.watch_ends(LEO)
    s.do(0x78, MESSENGER, 0x78, LEO)
    s.move(MESSENGER, speed(3), walk(DOWN, 1), walk(LEFT, 3), rest(1))
    s.say('SOLDIER: General! One of our men is hurt! Down by the gate!')
    s.move(LEO, pose(SHOCKED), rest(2))
    s.say("LEO: Take me to him!")
    s.move(LEO, speed(3), walk(LEFT, 16), HIDE, wait=False)
    s.move(MESSENGER, rest(4), speed(3), walk(LEFT, 2), walk(DOWN, 2), walk(LEFT, 16), HIDE, wait=False)
    s.quarters(8)
    s.flag(LEO_LURED)
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: What a fool! He'd fall for anything!")
    s.move(LEADER, LAUGHS * 3)
    s.back()

    for y, moves in WATERSIDE:
        s.label('test from %d' % y)
        s.when(LOST_JAR, 'thinks of the jar')
        s.when(JAR, 'nothing more', False)
        s.move(LEADER, speed(2), moves, face(RIGHT), rest(4))
        s.go('test')
    s.label('test')
    s.watch_ends(LEO)
    s.flag(JAR, False)
    s.move(LEADER, POURS * 3, face(RIGHT))
    tint(s, 3)
    s.quarters(6)
    s.when(STRONGER, 'all of them')
    s.when(WEAK, 'two of them')

    s.flag(WEAK)
    s.quarters(6)
    s.say('KEFKA: They\'re still swimming.')
    s.quarters(8)
    s.move(LEADER, pose(SHOCKED), rest(3), face(RIGHT))
    s.say('KEFKA: STILL swimming!')
    s.go('river clears')

    s.label('two of them')
    s.flag(STRONGER)
    dies(s, FISH_1, wait=False)
    s.quarters(3)
    dies(s, FISH_2)
    s.quarters(6)
    s.say('KEFKA: …You again!?')
    s.label('river clears')
    s.do(0xB0, 8, 0x51, 0x60, 0x31, 0x3A, 0xB4, 6, 0xB1)
    s.back()

    s.label('all of them')
    s.flag(ALL_DEAD)
    s.quarters(4)
    dies(s, FISH_3)
    s.quarters(12)
    s.say('KEFKA: ……')
    s.quarters(4)
    s.say('KEFKA: Hee, hee…\nLook how quiet they are!')
    s.do(0xB0, 8, 0x51, 0x60, 0x31, 0x3A, 0xB4, 6, 0xB1)
    the_last_vial(s)
    the_pigeon(s)


FROM_THE_TENT = put(42, 24) + SHOW + speed(2) + walk(DOWN, 1) + walk(RIGHT, 1) + walk(DOWN, 4) + walk(LEFT, 3) + walk(DOWN, 2)
TO_THE_TENT = speed(2) + walk(UP, 2) + walk(RIGHT, 3) + walk(UP, 4) + walk(LEFT, 1) + walk(UP, 1) + HIDE


def the_last_vial(s):
    """It takes all the magic he has, so that he has none when he needs it; and the soldier keeps it for him, so he has
    to ask, when the heroes hear him, whether the poison is ready."""
    s.move(LEADER, face(UP), rest(3))
    s.say('KEFKA: Soldier! One more vial!')
    s.do(0x78, CHEMIST, 0x41, CHEMIST)
    s.move(CHEMIST, FROM_THE_TENT, walk(RIGHT, 6), walk(DOWN, 1), rest(3))
    s.say("KEFKA: This one's for the castle. I'm putting everything I have into it!")
    s.move(LEADER, pose(0x16), rest(5))
    s.do(SOUND, 0x50, 0x55, 0x40)
    s.quarters(3)
    s.move(LEADER, pose(0x10), rest(6))
    s.do(SOUND, 0x51, 0x55, 0xA0)
    s.quarters(3)
    s.move(LEADER, pose(0x16), rest(4))
    s.do(SOUND, 0x51, 0x55, 0xA0)
    s.quarters(3)
    s.do(0x8C, KEFKA, NO_MAGIC_POINTS, 0xB0, 10, 0x81, trials.TINCTURE, 0xB1)
    s.move(LEADER, pose(KNEELS), rest(10))
    s.say('The liquid turns as black as ink.')
    s.say("KEFKA: Phew…! That took every last drop of magic I had. And I'm all out of Tinctures!")
    s.say("SOLDIER: Your magic's gone, Sir!? What if someone attacks you?")
    s.move(LEADER, face(UP), rest(4))
    s.say("KEFKA: Then you'd better hope I can RUN! Now, guard that vial with your life!")
    s.say('SOLDIER: One vial, Sir?\nFor the whole castle?')
    s.say('KEFKA: Ask the FISH!')
    s.move(CHEMIST, face(RIGHT), rest(8), pose(SHOCKED), rest(5), face(DOWN), rest(2))
    s.move(CHEMIST, pose(BOWS), rest(8), speed(2), walk(UP, 1), walk(LEFT, 6), TO_THE_TENT)
    s.move(LEADER, face(RIGHT), rest(6))


# ---- the camp: what the heroes see ----

def the_pigeon(s):
    """Everybody comes from beyond the edge of the picture, however wide it is, and leaves the same way."""
    s.do(0x38, 0x41, LEO, 0x41, PIGEON_SOLDIER, 0x78, LEO, 0x78, PIGEON_SOLDIER)
    s.move(LEO, put(22, 31), SHOW, speed(2), walk(RIGHT, 16), face(RIGHT), wait=False)
    s.move(CAMERA, speed(3), walk(LEFT, 8), walk(UP, 2))
    s.until_done(LEO)
    s.move(PIGEON_SOLDIER, put(20, 31), SHOW, speed(3), walk(RIGHT, 15), wait=False)
    s.quarters(3)
    s.say(499)
    s.until_done(PIGEON_SOLDIER)
    s.move(LEO, face(LEFT), rest(2))
    s.say(501)
    s.move(PIGEON_SOLDIER, speed(2), walk(RIGHT, 1), rest(4), pose(KNEELS), rest(4), face(RIGHT))
    s.say(502)
    s.move(LEO, pose(BOWS), rest(20), face(LEFT))
    for number in (503, 504, 505, 506, 507):
        s.say(number)
    s.move(PIGEON_SOLDIER, walk(UP, 1), face(DOWN), rest(2))            # out of his way
    s.move(LEO, speed(2), walk(LEFT, 16), HIDE, wait=False)
    s.move(PIGEON_SOLDIER, rest(16), walk(DOWN, 1), walk(LEFT, 15), HIDE, wait=False)
    s.quarters(14)
    s.move(CAMERA, speed(3), walk(DOWN, 2), walk(RIGHT, 8))
    s.do(0x39)
    s.until_done(PIGEON_SOLDIER)
    s.move(LEADER, speed(2), walk(UP, 2), walk(LEFT, 5), walk(DOWN, 1), rest(3), LAUGHS * 4, face(DOWN))
    s.say(515)
    s.do(0x41, LEO)
    s.move(LEO, put(25, 31), SHOW, speed(2), walk(RIGHT, 14), walk(DOWN, 1), face(RIGHT), wait=False)
    s.move(LEADER, LAUGHS * 5, face(DOWN))
    s.until_done(LEO)
    s.move(LEADER, face(LEFT), rest(2))
    s.say(516)
    s.move(LEO, rest(4))
    s.say(517)
    s.move(LEO, rest(4), speed(2), walk(UP, 1), walk(LEFT, 14), HIDE, wait=False)
    s.quarters(8)
    s.say(518)
    s.until_done(LEO)

    s.do(0x78, CHEMIST, 0x41, CHEMIST)
    s.move(CHEMIST, FROM_THE_TENT, walk(RIGHT, 1), face(DOWN), rest(2))
    s.move(LEADER, face(UP), rest(2))
    s.say(519)
    s.move(CHEMIST, rest(6))
    s.move(CHEMIST, speed(2), walk(LEFT, 1), TO_THE_TENT)
    s.move(LEADER, face(DOWN), rest(4))
    s.say(520)
    s.move(LEADER, pose(SHOCKED), rest(4), face(LEFT), rest(3), face(RIGHT), rest(3), face(UP), wait=False)
    s.do(0x78, SABIN, 0x41, SABIN)
    s.move(SABIN, put(39, 23), SHOW, speed(3), walk(DOWN, 8), face(RIGHT))      # from behind the rocks, as in the original
    s.until_done(LEADER)
    s.say(521)
    s.flag(CHASED)
    s.go('sabin strikes')


# ---- the camp: running from Sabin ----

def sabin(s):
    """He can only run from the battle. Then all goes on by itself, as the heroes see it."""
    s.label('chase opens')
    s.do(0x42, CHEMIST, 0x42, LEO, 0x42, MESSENGER, 0x42, PIGEON_SOLDIER, 0x42, WITNESS, 0x42, FISH_1, 0x42, FISH_2,
         0x42, FISH_3)
    s.back()
    s.label('idler')
    s.say('SOLDIER: The General says we\'ll be home before winter, Sir.')
    s.back()

    s.label('beaten by sabin')
    arrive(s, CAMP, 41, 32, LEFT)
    s.move(SABIN, put(39, 31), face(RIGHT))
    s.move(LEADER, pose(KNEELS))
    fade_in(s)
    s.quarters(4)
    s.say("KEFKA: Ugh… I can't fight him without my magic! I have to RUN!")
    s.move(LEADER, face(LEFT), rest(3))
    s.label('sabin strikes')
    s.do(DEFEAT_LEADS_TO)
    s.to('beaten by sabin')
    s.do(0x7F, SABIN_HIMSELF, SABIN_HIMSELF, 0x40, SABIN_HIMSELF, SABIN_HIMSELF, LEVEL, SABIN_HIMSELF, trials.KEFKA_LEVEL)
    s.move(SABIN, speed(3), JUMP, walk(RIGHT, 1), wait=False)
    s.do(0x55, 0xE0)
    s.quarters(1)
    s.do(0x88, KEFKA, 0, 0, 0x8B, KEFKA, 0x7F, 0x8C, KEFKA, NO_MAGIC_POINTS)
    s.do(FIGHT, 0, AS_ON_THE_MAP, struct.pack('<H', WITH_SABIN))
    s.call(AFTER_A_BATTLE)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')

    # He has got past him.
    arrive(s, CAMP, 36, 31, RIGHT)
    s.do(0x78, SABIN)
    s.move(SABIN, put(40, 31), face(LEFT))
    fade_in(s)
    s.quarters(2)
    s.say(524)
    s.move(LEADER, face(LEFT), rest(2))
    s.say(525)
    s.move(LEADER, speed(3), walk(LEFT, 19), wait=False)
    s.move(SABIN, rest(3), speed(3), walk(LEFT, 12), wait=False)
    s.quarters(1)
    s.shout('KEFKA: Soldiers! Stop him!', 3)
    s.quarters(4)
    s.do(0x78, HELPER_2)
    s.move(HELPER_2, speed(3), JUMP, UP_RIGHT, face(RIGHT))
    s.until_done(SABIN)
    s.do(0x49)
    s.move(SABIN, JUMP, rest(2), wait=False)
    s.do(0x55, 0xE0)
    s.move(HELPER_2, pose(SHOCKED), rest(2), JUMP, DOWN_LEFT, pose(LIES))
    s.move(SABIN, speed(3), walk(LEFT, 7))
    s.move(LEADER, face(RIGHT), rest(3))
    s.say(526)
    s.do(0x78, LAST_HELPER)
    s.move(LAST_HELPER, speed(3), JUMP_HIGH, walk(RIGHT, 4), wait=False)
    s.move(LEADER, speed(3), walk(LEFT, 8), wait=False)
    s.quarters(1)
    fade_out(s)
    s.until_done(LEADER)
    s.flag(POURING)
    s.go('river begins')


# ---- the river ----

def river(s):
    s.label('river opens')
    s.do(0x42, CHEMIST, 0x42, LEO, 0x42, MESSENGER, 0x42, PIGEON_SOLDIER, 0x42, SABIN, 0x42, LAST_HELPER, 0x42, FISH_1,
         0x42, FISH_2, 0x42, FISH_3)
    for helper in HELPERS:
        s.do(0x42, helper)
    s.back()

    s.label('river begins')
    s.quarters(6)
    s.flag(SONG_HELD)
    s.do(SONG, KEFKAS_THEME)
    arrive(s, CAMP, 11, 29, RIGHT)
    fade_in(s)
    s.move(WITNESS, rest(6))
    s.say("SOLDIER: I've kept the vial safe, Sir…\nBut I can't pour it in! I won't!")
    s.move(LEADER, rest(4))
    s.say("KEFKA: Fool! Give it here!\nI'll do it MYSELF!")
    s.move(WITNESS, pose(BOWS), rest(8), face(LEFT))
    s.move(LEADER, pose(0x16), rest(6), face(RIGHT), rest(2))
    s.say('Kefka takes the vial.')
    s.move(LEADER, face(LEFT), rest(5))
    s.say("KEFKA: There's the river! Now, right up to the water's edge…")
    play_on(s)

    s.label('witness')
    s.say("SOLDIER: The river's there on the left, Sir… Please, don't do it! My brother's a prisoner in the castle!")
    s.back()

    for x, y in ((x + dx, y) for y, x in BANK.items() for dx in (0, 1)):
        s.label('pour from %d %d' % (x, y))
        s.when(POURING, 'nothing more', False)
        s.when(POURED, 'nothing more')
        s.flag(POURED)
        s.move(LEADER, speed(2), along_the_bank(x, y), face(LEFT), rest(5))
        s.go('pours')

    # from here on nothing is left to do but watch
    s.label('pours')
    s.say('SOLDIER: Sir… The children drink from that river, too!')
    s.move(LEADER, face(RIGHT), rest(8))
    s.say("KEFKA: So what?\nThey're from Doma!")
    s.move(LEADER, face(LEFT), rest(8), POURS * 5, face(LEFT))
    tint(s, 3, 20)
    s.do(0x78, WITNESS)
    s.move(WITNESS, pose(BOWS), rest(12), speed(2), walk(RIGHT, 12), walk(DOWN, 2), walk(RIGHT, 14), HIDE, wait=False)
    tint(s, 2, 24)
    s.quarters(6)
    s.do(SONG_DIES_AWAY, 0x40)
    s.move(LEADER, face(DOWN), rest(6))
    s.say('KEFKA: Sssh!\n……Listen.')
    s.move(LEADER, face(LEFT), rest(20))

    # the original's scene from here on. A song that has died away still counts as playing: asked for again it stays unheard
    s.quarters(4)
    s.do(SONG, NO_SONG)
    s.do(SONG, KEFKAS_THEME)
    s.quarters(3)
    s.say(528)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 7, pose(KNEELS))
    s.do(0x95, 0x38)
    tint(s, 5)
    s.do(0x95)
    s.do(0x97, 0x5C)
    s.quarters(6)

    story_choice.nobody(s)
    story_choice.leads(s, CYAN, CYAN, CYAN, (CYAN, CYAN_PALETTE))
    s.do(0x39)
    s.flag(0x501, False)
    s.flag(0x50B, False)
    s.flag(0x50C)
    s.do(0x6B, struct.pack('<H', DOMA | 0x1000), 23, 12, 0xC0)
    s.move(CYAN, put(23, 13), face(UP))
    s.do(0x41, LEADER, 0x96, 0x5C, 0x38)
    s.quarters(6)
    s.move(CYAN, speed(2), rest(6), face(LEFT), rest(6), face(DOWN), rest(4))
    s.say(540)
    s.do(0xB3, 2)
    s.to(0x1A26E)
    s.quarters(12)
    s.do(0x5A, 4, 0x5C)
    s.quarters(8)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')


# ---- into the game's data ----

def lengthened(pack, starts_name, name, element, more):
    """The new maps' lists behind those of the others."""
    starts = pack.data(starts_name)
    if len(starts) != 2 * (OLD_MAPS + 1):
        raise ValueError('%s is for other maps' % starts_name)
    count = struct.unpack('<H', starts[-2:])[0]
    for rows in more:
        for row in rows:
            count += 1
            pack.add(name, element.pack(*row))
        starts += struct.pack('<H', count)
    pack.change(starts_name, starts)


def people(rows, place_of):
    return [(place_of(event), PRESENT, x, y, *picture, 2, 0, facing,
             *(BURNS if picture == IS_FIRE else [0] * 8),
             *[0] * 6)
            for x, y, picture, facing, event in rows]


def tile_of(pack, new_map, x, y):
    """The tile of a map's first layer."""
    size, _ = pack.shape('map_property_records')
    layout, last_column = struct.unpack_from('<HB', pack.data('map_property_records'), ORIGINALS[new_map] * size)
    return pack.blocks_of('map_layouts')[layout][y * (last_column + 1) + x]


def written(at, widths, dark_tile, original):
    s = Writer(at, OLD_MESSAGES, widths)
    story_choice.choice(s, AFTER_THE_MENUS)
    for chapter in WITH_SLOTS:          # a timer's script cannot lie far back (Writer.finish)
        if hasattr(chapter, 'near'):
            chapter.near(s)
    beginning(s)
    kefka_room.room(s)
    kefka_room.soldiers(s)
    kefka_room.cells(s)
    kefka_study.opens(s, original, kefka_room.LEARNT[2])
    palace(s, dark_tile)
    audience(s)
    testing(s)
    sabin(s)
    river(s)
    kefka_crown.beginning(s, original)
    kefka_factory.beginning(s, original)
    kefka_gate.beginning(s, original)
    for chapter in LATER:
        chapter.beginning(s, original)
    return s, s.finish()


def maps_of_their_own():
    """Those of the chapters with slots, in the order of their numbers, and nothing where none is."""
    given = {one.number: one for chapter in WITH_SLOTS for one in getattr(chapter, 'MAPS', ())}
    if not set(given) <= set(range(kefka_slots.FIRST_MAP, kefka_slots.MAPS)):
        raise ValueError('a map outside the slots')
    return [given.get(number) or kefka_slots.Map(number, ORIGINALS[CHOICE], NOTHING)
            for number in range(kefka_slots.FIRST_MAP, kefka_slots.MAPS)]


def build(packs):
    """Behind everything else, in the packs of both versions: the scripts are the English one's."""
    english, japanese = packs
    at = len(english.data('event_script'))
    s, script = written(at, english.data('letter_widths'), tile_of(english, PALACE, *kefka_room.DARK_TILE_AT),
                        english.data('event_script'))
    if len(script) > SCRIPT_ROOM or len(s.texts) > NEW_MESSAGES:
        raise ValueError('no room for %d bytes of scripts and %d messages' % (len(script), len(s.texts)))

    def place_of(label):
        return label if isinstance(label, int) else s.labels[label]

    old_tents = struct.unpack('<%dH' % (OLD_MAPS + 1), english.data('map_trigger_starts'))
    trigger, row = struct.Struct('<' + world_ground.TRIGGER), struct.Struct('<' + field_map.OBJECT)
    triggers = [trigger.unpack_from(english.data('map_triggers'), n * trigger.size)
                for n in range(old_tents[ORIGINALS[CAMP]], old_tents[ORIGINALS[CAMP] + 1])]
    first_of_lab = struct.unpack_from('<H', english.data('map_object_starts'), 2 * ORIGINALS[LAB])[0]
    tents = [one for one in triggers if one[0] in TENT_SCRIPTS]
    squares = [[(place_of(label), x, y) for x, y, label in rows]
               for rows in (PALACE_SQUARES, CAMP_SQUARES, (), (), (), (), kefka_factory.FLOOR_SQUARES,
                            kefka_factory.LAB_SQUARES, kefka_factory.OFFICE_SQUARES, kefka_ruse.PRISON_SQUARES,
                            (), kefka_study.SQUARES, (), ())]
    squares[1] += tents
    own_maps = maps_of_their_own()
    squares += [[(place_of(label), x, y) for x, y, label in one.squares] for one in own_maps]
    for pack in packs:
        espers = [row.unpack_from(pack.data('map_objects'), (first_of_lab + n) * row.size)
                  for n in range(2 * kefka_crown.ESPERS)]
        lists = [people(rows, place_of) for rows in (PALACE_PEOPLE, CAMP_PEOPLE, story_choice.PEOPLE,
                                                     kefka_crown.LAB_PEOPLE, kefka_crown.WORKROOM_PEOPLE,
                                                     kefka_crown.YARD_PEOPLE, kefka_factory.FLOOR_PEOPLE,
                                                     kefka_factory.RESEARCH_PEOPLE, kefka_factory.OFFICE_PEOPLE,
                                                     kefka_ruse.PRISON_PEOPLE, ())]
        kefka_factory.battles(pack)
        kefka_battles.build(pack, pack is english)
        kefka_slots.build(pack)
        for chapter in WITH_SLOTS:
            if hasattr(chapter, 'battles_of_its_own'):
                chapter.battles_of_its_own(pack, pack is english)
        first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * ORIGINALS[FLOOR])[0]
        for n in (8, 9):
            one = row.unpack_from(pack.data('map_objects'), (first + n) * row.size)
            lists[6].insert(n - 7, (NOTHING, PRESENT, *one[2:]))
        lift = row.unpack_from(pack.data('map_objects'), (first + 12) * row.size)
        lists[6].append((lift[0], PRESENT, *lift[2:]))
        lists[3][:0] = [(NOTHING, PRESENT, *one[2:]) for one in espers]
        lists[7][:0] = lists[3][:2 * kefka_crown.ESPERS]
        lists += kefka_study.people(pack, row), people(kefka_crown.BAY_PEOPLE, place_of)
        lists.append(people(kefka_crown.INJECTION_PEOPLE, place_of))
        size, _ = pack.shape('map_property_records')
        for number, original in ORIGINALS.items():
            record = bytearray(pack.data('map_property_records')[original * size:(original + 1) * size])
            if number == CAMP:
                record[RIGHT_EDGE] = CAMP_COLUMNS
            record[TITLE] = TITLES.get(number, record[TITLE])
            if number == STUDY:
                record = kefka_study.build(pack, record)
            elif number == BAY:
                record = kefka_bay.build(pack, record)
            elif number == WORKROOM:
                record = kefka_workrooms.build(pack, record, kefka_workrooms.workroom)
            elif number == INJECTION:
                record = kefka_workrooms.build(pack, record, kefka_workrooms.infusion_room)
            pack.add('map_property_records', bytes(record))
        for one in own_maps:
            record = bytearray(pack.data('map_property_records')[one.original * size:(one.original + 1) * size])
            if one.title is not None:
                record[TITLE] = one.title
            pack.add('map_property_records', bytes(one.build(pack, record) if one.build else record))
            if callable(one.people):
                lists.append([(place_of(event), *rest) for event, *rest in one.people(pack, row)])
            else:
                lists.append([who(pack, row) if callable(who) else people((who,), place_of)[0]
                              for who in one.people])
        lengthened(pack, 'map_object_starts', 'map_objects', row,
                   lists)
        lengthened(pack, 'map_trigger_starts', 'map_triggers', trigger, squares)
        for name in ('tile_exit_starts', 'long_exit_starts', 'chest_starts'):
            pack.add(name, pack.data(name)[-2:] * (len(ORIGINALS) + len(own_maps)))
        pack.add('map_entrance_scripts', struct.pack(
            '<14I', *(place_of(name) for name in ('palace opens', 'camp opens', 'choice opens', 'lab opens',
                                                 'workroom opens', 'yard opens', 'floor opens', 'research opens',
                                                 'office opens', 'prison opens', NOTHING, 'study opens',
                                                 'bay opens', 'injection opens')))
            + struct.pack('<%dI' % len(own_maps), *(place_of(one.opens) for one in own_maps)))
    nothing = words.codes('‥‥‥', 'jp') + b'\0'
    for pack, texts in ((english, s.texts), (japanese, [nothing] * len(s.texts))):
        pack.change_blocks('dialog_messages', pack.blocks_of('dialog_messages') + texts
                           + [b'\0'] * (NEW_MESSAGES - len(texts)))

    for there, new_game in AFTER_THE_MENUS.items():
        was = b'\xC0\xFF\x02' + new_game.to_bytes(3, 'little') + b'\xAC\xFE'
        if english.data('event_script')[there:there + len(was)] != was:
            raise ValueError('the script at %05X is not what it was' % there)
        english.put('event_script', there, b'\xB6' + s.labels['after the menu at %05X' % there].to_bytes(3, 'little'))
    english.add('event_script', script + bytes((0xFE,)) * (SCRIPT_ROOM - len(script)))
