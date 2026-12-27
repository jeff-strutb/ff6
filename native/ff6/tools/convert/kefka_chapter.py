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

from . import (bonus_words as words, field_map, kefka_battles, kefka_bay, kefka_crown, kefka_factory, kefka_gate,
               kefka_room, kefka_ruse, kefka_study, kefka_trials as trials, kefka_workrooms, story_choice, world_ground)
from .event_writer import (CAMERA, DOWN, DOWN_LEFT, DOWN_RIGHT, HIDE, JUMP, JUMP_HIGH, LEADER, LEFT, RIGHT, SHOW, UP,
                           UP_LEFT, UP_RIGHT, Writer, face, over_again, pose, put, rest, speed, walk)
from .kefka_common import (BAY, BOWS, BOWS_AWAY, BURNS, BUTTON_A, CAMP, CHOICE, FACES, FLOOR, RESEARCH, OFFICE, FAMOUS_LAUGH,
                           IS_FIRE, IS_FISH, IS_GESTAHL, IS_GUARD, IS_KEFKA, IS_LEO, IS_SABIN, IS_SOLDIER, KEFKA,
                           KNEELS, LAB, LAUGHS, LIES, DISMANTLED, PRISON,
                           NO_BATTLES, NO_DASH, NO_MENU, NOTHING, PALACE, PRESENT, SHOCKED, SONG_HELD, SOUND, STUDY,
                           INJECTION, WORKROOM, YARD,
                           arrive, ask_known, fade_in, fade_out, play_on)

OLD_MAPS, OLD_MESSAGES = 432, 3262
ORIGINALS = {PALACE: 250, CAMP: 117, CHOICE: 9, LAB: 274, WORKROOM: 274, YARD: 243, FLOOR: 263, RESEARCH: 274, OFFICE: 250,
             PRISON: 250, DISMANTLED: 274, STUDY: 274, BAY: 274, INJECTION: 274}
TITLE = 20                              # of a map's properties
TITLES = {LAB: 51, WORKROOM: 62, FLOOR: 62, RESEARCH: 51, DISMANTLED: 51, BAY: 62, INJECTION: 62}     # which the original shows on other maps
NEW_MESSAGES, SCRIPT_ROOM = 768, 0x9000

DOMA = 121
CHAPTER = 0                             # its number among story_choice.CHAPTERS
# What follows the two menus where a saved game is chosen, before the opening and behind it: on to a new game, here, if
# none was, or else the loaded one begins. Both are now decided by story_choice.py.
AFTER_THE_MENUS = {0x5E24: 0x5E2C, 0x5EA0: 0x29A4F}

# ---- people and pictures ----

CYAN = 0x02
KEFKA_NAME, CYAN_PALETTE = 0x29, 0x04
POURS = pose(0x10) + rest(3) + pose(0x11) + rest(3)

# ---- event flags ----

(KNOWS_LEO, KNOWS_CHEERS, KNOWS_ESPER, WAS_SEEN, WAS_DISMISSED, JAR, WEAK, STRONGER, ALL_DEAD, LEO_LURED, LOST_JAR,
 CHASED, POURING, CARRIES, ONE_POURED, TWO_POURED, ALL_POURED, COMPLAINED) = range(0x20, 0x32)
ORDERED = 0x34, 0x35, 0x36              # the soldiers in Sabin's way
TAKEN = 0x38, 0x39, 0x3A                # the crates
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
    (31, 30, IS_SOLDIER, DOWN, 'helper 1'), (26, 32, IS_SOLDIER, UP, 'helper 2'),
    (21, 30, IS_SOLDIER, DOWN, 'helper 3'),
    (16, 30, IS_SOLDIER, RIGHT, 'idler'),
    (48, 33, IS_FISH, RIGHT, NOTHING), (50, 35, IS_FISH, LEFT, NOTHING), (51, 32, IS_FISH, DOWN, NOTHING),
    (12, 29, IS_SOLDIER, LEFT, 'witness'),
)
CRATES = (8, 28), (9, 30), (7, 32)
CRATE_TILE, GROUND_TILE, RIVER_TILE = 0x3E, 0x58, 0x51
RIGHT_EDGE, CAMP_COLUMNS = 18, 54       # of a map's properties; the original's camera stops short of the river
BEHIND_THE_WALL = (48, 18, 8, 14), (46, 42, 10, 3)      # where the original has one column over and over
BESIDE = ((1, 0, LEFT), (-1, 0, RIGHT), (0, 1, UP), (0, -1, DOWN))      # where one stands to face it
BANK = (1, 28), (1, 29), (1, 30), (2, 31), (3, 32), (3, 33), (3, 34)
CAMP_SQUARES = (
    *((46, y, 'test from %d' % y) for y in (32, 33, 34, 35)), *((17, y, 'reached') for y in (29, 30, 31)),
    *((x + dx, y + dy, 'crate %d %d' % (n, way)) for n, (x, y) in enumerate(CRATES) for dx, dy, way in BESIDE),
    *((x, y, 'pour') for x, y in BANK), *((x, 35, 'listen from %d' % x) for x in (4, 5, 6, 7)),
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
    (3, LOOKOUT_3, SPEAKER_3, 4, 2, RIGHT, KNOWS_ESPER,
     'GUARD: He asked about Narshe again. That frozen Esper is all he thinks about.\f'
     'GUARD: And there\'s nobody here he trusts to go and get it.',
     'KEFKA: Well, I like THAT!'),
)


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
        s.move(lookout, pose(SHOCKED), rest(3), pose(BOWS), rest(2), wait=False)
        s.move(speaker, face(DOWN), rest(3), pose(BOWS), rest(2))
        s.when(WAS_SEEN, 'seen again %d' % n)
        s.flag(WAS_SEEN)
        s.say('S…Sir Kefka!')
        s.say('KEFKA: Well, go on!\nWhat were you saying?')
        s.say('Nothing, Sir.\nNothing at all.')
        s.say("KEFKA: Phooey! They saw me!")
        s.go('seen over %d' % n)
        s.label('seen again %d' % n)
        s.say('Sir Kefka!\n……')
        s.label('seen over %d' % n)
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
        s.move(lookout, pose(SHOCKED), rest(2), pose(BOWS), wait=False)
        s.move(speaker, pose(SHOCKED), rest(2), pose(BOWS))
        s.back()

    s.label('hushed')
    s.say('……Sir!')
    s.back()
    s.label('guard')
    s.say("GUARD: Don't speak until the Emperor does, Sir. And he hates being told what to do!")
    s.back()

    s.label('what he knows')
    s.when(POURING, 'nothing more')
    s.when(CHASED, 'nothing more')
    s.when(JAR, 'thinks of the river')
    for number in (WEAK, STRONGER, LOST_JAR):
        s.when(number, 'thinks of the jar')
    kefka_room.thoughts(s)
    known = ((KNOWS_LEO, 'Leo\'s just sitting there at Doma. He won\'t risk a single man.'),
             (KNOWS_CHEERS, 'The men cheer for Leo. The Emperor heard it, and he didn\'t like it!'),
             (KNOWS_ESPER, 'The Emperor wants that Esper in Narshe. But he doesn\'t trust anyone here to get it.'))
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
    s.label('thinks of the river')
    s.say("KEFKA: The river's down there on the right. Let's see how the fish like it! But Leo mustn't see me…")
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
    s.go('dismissed')
    s.label('waited')
    s.move(GESTAHL, face(LEFT), rest(20), face(DOWN), rest(10))
    s.quarters(6)
    s.ask(None, ('(Speak.)', 'spoke first'), ('(Wait.)', 'waited twice'))
    s.label('waited twice')
    s.quarters(8)
    gestahl(s, '…Well, Kefka?\nWhat is it?')
    ask_known(s, [(KNOWS_LEO, 'Doma hasn\'t fallen.', 'says doma'), (KNOWS_CHEERS, 'The men cheer for Leo.', 'gossip'),
                  (KNOWS_ESPER, 'The Esper in Narshe…', 'too early'), (None, 'Give me Leo\'s army!', 'wants the army')])
    s.label('gossip')
    gestahl(s, "You bother me with gossip!?")
    s.go('dismissed')
    s.label('too early')
    gestahl(s, "I know very well what's in Narshe! Leave me!")
    s.go('dismissed')
    s.label('wants the army')
    gestahl(s, "To YOU!?\nDon't make me laugh! Leave me!")
    s.go('dismissed')

    s.label('says doma')
    s.say('KEFKA: Doma hasn\'t fallen, my Emperor. Leo is waiting for them to surrender. '
          'He won\'t risk your soldiers!')
    gestahl(s, "He takes good care of my army. That's why I chose him.")
    ask_known(s, [(KNOWS_CHEERS, 'How they love him for it!', 'says cheers'),
                  (KNOWS_ESPER, 'The Esper in Narshe…', 'not yet'), (None, 'He\'s a coward!', 'coward')])
    s.label('not yet')
    gestahl(s, "Leo will deal with Doma first! Now, go!")
    s.go('dismissed')
    s.label('coward')
    gestahl(s, "How dare you! You've never even seen the front lines! Get out!")
    s.go('dismissed')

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
    s.go('dismissed')
    s.label('says nothing')
    s.quarters(10)
    s.move(GESTAHL, face(RIGHT), rest(16))
    gestahl(s, '………\nI see.')
    s.quarters(4)
    ask_known(s, [(KNOWS_ESPER, 'And the Esper lies in Narshe…', 'says esper'),
                   (None, 'Take his army away!', 'take it away'),
                  (None, 'Send ME to Narshe!', 'send me')])
    s.label('take it away')
    gestahl(s, 'He is the best general I have.\nBe careful, Kefka.')
    s.go('dismissed')
    s.label('send me')
    gestahl(s, "Who said anything about going to Narshe!?")
    s.go('dismissed')

    s.label('says esper')
    s.say("KEFKA: And that Esper's still lying there in Narshe! If only there were somebody here you could trust…")
    s.move(GESTAHL, rest(12), face(DOWN), rest(6))
    gestahl(s, 'Somebody here…')
    s.quarters(6)
    gestahl(s, "Leo belongs here, where I can keep an eye on him!\fYes… I'll call him home at once!")
    gestahl(s, "Why didn't anyone think of that before?")
    s.ask(None, ('But I just said so!', 'said so'), ('How wise of you!', 'how wise'))
    s.label('said so')
    gestahl(s, "You!? Hmmm…\nNo. I'll have to think it over.")
    s.go('dismissed')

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
    s.say("KEFKA: At last! Doma is MINE!")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Leo would sit there for a year! I'll be done in a day!")
    s.move(LEADER, LAUGHS * 5, speed(2), walk(DOWN, 4), wait=False)
    s.quarters(4)
    fade_out(s)
    s.until_done(LEADER)
    s.go('camp begins')

    s.below = False
    s.label('dismissed')
    s.move(GESTAHL, face(UP), rest(6))
    s.move(LEADER, pose(SHOCKED), rest(6))
    fade_out(s)
    arrive(s, PALACE, 54, 31, DOWN)
    fade_in(s)
    s.when(WAS_DISMISSED, 'dismissed again')
    s.flag(WAS_DISMISSED)
    s.say("KEFKA: Phooey! He has to think of it HIMSELF!")
    s.label('dismissed again')
    play_on(s)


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
    s.label('leo\'s rounds')
    s.when(STRONGER, 'leo stands')
    s.when(WEAK, 'leo\'s short way')
    s.move(LEO, over_again(speed(2) + walk(LEFT, 6) + rest(16) + walk(RIGHT, 6) + face(DOWN) + rest(8)), wait=False)
    s.go('leo looks')
    s.label('leo\'s short way')
    s.move(LEO, over_again(speed(2) + walk(LEFT, 5) + rest(16) + walk(RIGHT, 5) + face(UP) + rest(12)), wait=False)
    s.go('leo looks')
    s.label('leo stands')
    s.move(LEO, put(40, 30), face(UP), rest(1))
    s.label('leo looks')
    s.when(JAR, 'nothing more', False)
    s.watch(LEO, 6, 0, seen='leo sees the jar')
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
    s.call('leo\'s rounds')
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
    play_on(s)

    s.label('messenger')
    s.when(STRONGER, 'messenger listens')
    s.say('SOLDIER: The General makes the rounds himself, Sir. Up and down, all day long.')
    s.back()
    s.label('messenger listens')
    s.say('SOLDIER: The General won\'t leave that spot, Sir. But if one of us got hurt, he\'d come running!')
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
    s.move(MESSENGER, speed(3), walk(DOWN, 1), walk(LEFT, 4), rest(1))
    s.say('SOLDIER: General! One of our men is hurt! Down by the gate!')
    s.move(LEO, pose(SHOCKED), rest(2))
    s.say("LEO: Take me to him!")
    s.move(LEO, speed(3), walk(DOWN, 1), walk(LEFT, 16), HIDE, wait=False)
    s.move(MESSENGER, rest(4), speed(3), walk(LEFT, 1), walk(DOWN, 2), walk(LEFT, 15), HIDE, wait=False)
    s.quarters(8)
    s.flag(LEO_LURED)
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: What a fool! He'd fall for anything!")
    s.move(LEADER, LAUGHS * 3)
    s.back()

    for y, moves in ((32, walk(DOWN, 1)), (33, b''), (34, walk(UP, 1)), (35, walk(UP, 2))):
        s.label('test from %d' % y)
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


def the_last_vial(s):
    """He makes one vial of the strongest, and the soldiers are to mix it into all the others: so he has to ask, when the
    heroes hear him, whether the poison is ready."""
    s.move(LEADER, face(UP), rest(3))
    s.say('KEFKA: Soldier! One more vial!')
    s.do(0x78, CHEMIST)
    s.move(CHEMIST, put(44, 29), SHOW, rest(1))
    s.do(0x41, CHEMIST)
    s.move(CHEMIST, speed(3), walk(LEFT, 3), walk(DOWN, 2), walk(RIGHT, 5), walk(DOWN, 1), rest(3))
    s.move(LEADER, pose(0x16), rest(5))
    s.do(SOUND, 0x50, 0x55, 0x40)
    s.quarters(3)
    s.move(LEADER, pose(0x10), rest(6))
    s.do(SOUND, 0x51, 0x55, 0xA0)
    s.quarters(3)
    s.move(LEADER, face(UP), rest(4))
    s.say('The liquid turns as black as ink.')
    s.say('KEFKA: Put a drop of this in every one of those vials. Then fill \'em to the top!')
    s.say('SOLDIER: One drop, Sir?\nIs that enough?')
    s.say('KEFKA: Ask the FISH!')
    s.move(CHEMIST, face(RIGHT), rest(8), pose(SHOCKED), rest(5), face(DOWN), rest(2))
    s.move(CHEMIST, pose(BOWS), rest(8), speed(3), walk(UP, 1), walk(LEFT, 5), walk(UP, 2), walk(RIGHT, 3), HIDE)
    s.move(LEADER, face(RIGHT), rest(6))


# ---- the camp: what the heroes see from behind the crates ----

def the_pigeon(s):
    s.do(0x38)
    s.move(CAMERA, speed(3), walk(LEFT, 8), walk(UP, 2))
    s.move(LEO, put(31, 31), SHOW, rest(1))
    s.do(0x41, LEO, 0x41, PIGEON_SOLDIER, 0x78, LEO, 0x78, PIGEON_SOLDIER)
    s.move(LEO, speed(2), walk(RIGHT, 7), face(RIGHT))
    s.move(PIGEON_SOLDIER, put(30, 31), speed(3), walk(RIGHT, 5))
    s.say(499)
    s.move(LEO, face(LEFT), rest(2))
    s.say(501)
    s.move(PIGEON_SOLDIER, walk(RIGHT, 1), rest(4), pose(KNEELS), rest(4), face(RIGHT))
    s.say(502)
    s.move(LEO, pose(BOWS), rest(20), face(LEFT))
    for number in (503, 504, 505, 506, 507):
        s.say(number)
    s.move(LEO, speed(2), walk(LEFT, 10), HIDE, wait=False)
    s.move(PIGEON_SOLDIER, rest(24), walk(LEFT, 9), HIDE)
    s.move(CAMERA, speed(3), walk(DOWN, 2), walk(RIGHT, 8))
    s.do(0x39)
    s.move(LEADER, speed(2), walk(UP, 2), walk(LEFT, 5), walk(DOWN, 1), rest(3), LAUGHS * 4, face(DOWN))
    s.say(515)
    s.move(LEO, put(31, 31), SHOW, rest(1))
    s.do(0x41, LEO)
    s.move(LEO, speed(2), walk(RIGHT, 8), walk(DOWN, 1), face(RIGHT))
    s.move(LEADER, face(LEFT), rest(2))
    s.say(516)
    s.move(LEO, rest(4))
    s.say(517)
    s.move(LEO, rest(4), speed(2), walk(UP, 1), walk(LEFT, 8), HIDE)
    s.say(518)

    s.do(0x78, CHEMIST, 0x41, CHEMIST)
    s.move(CHEMIST, put(44, 29), SHOW, speed(2), walk(LEFT, 3), walk(DOWN, 2), rest(2))
    s.move(LEADER, face(UP), rest(2))
    s.say(519)                          # the poison is what the soldiers have made of his one vial
    s.move(CHEMIST, rest(6))
    s.move(CHEMIST, speed(2), walk(UP, 2), walk(RIGHT, 3), HIDE)
    s.move(LEADER, face(DOWN), rest(4))
    s.say(520)
    s.move(LEADER, pose(SHOCKED), rest(4), face(LEFT), rest(3), face(RIGHT), rest(3), face(UP))
    s.move(SABIN, put(41, 29), SHOW, rest(1))
    s.do(0x41, SABIN)
    s.move(SABIN, speed(3), JUMP, walk(DOWN, 1), JUMP, walk(DOWN, 1))
    s.say(521)
    s.do(0x55, 0xE0)
    s.move(LEADER, speed(3), JUMP, DOWN_LEFT, pose(KNEELS), rest(10))
    s.flag(CHASED)
    s.flag(NO_DASH)
    s.label('chase begins')
    fade_out(s)
    arrive(s, CAMP, 34, 31, LEFT)
    fade_in(s)
    s.say(525)
    s.move(LEADER, pose(SHOCKED), rest(2), face(RIGHT), rest(2), face(LEFT))
    s.when(ORDERED[0], 'chase goes on')
    s.shout('KEFKA: Soldiers! Stop him!', 2)
    s.do(0x49)
    s.label('chase goes on')
    for number in ORDERED:
        s.flag(number, False)
    s.watch(SABIN, 0, 2, heard='caught')        # he can come no nearer to somebody who runs
    s.move(SABIN, rest(13), speed(3), walk(LEFT, 24), wait=False)
    play_on(s)


# ---- the camp: running from Sabin ----

HELPS = (                               # where each jumps to, and back when he is beaten; how long he lasts
    (HELPER_1, DOWN_RIGHT, UP_LEFT, 15), (HELPER_2, UP_RIGHT, DOWN_LEFT, 15), (HELPER_3, DOWN_RIGHT, UP_LEFT, 16),
)


def chase(s):
    s.label('chase opens')
    s.do(0x42, CHEMIST, 0x42, LEO, 0x42, MESSENGER, 0x42, PIGEON_SOLDIER, 0x42, WITNESS, 0x42, FISH_1, 0x42, FISH_2,
         0x42, FISH_3)
    s.back()

    for n, ((helper, there, away, lasts), ordered) in enumerate(zip(HELPS, ORDERED), 1):
        s.label('helper %d' % n)
        s.when(CHASED, 'idler', False)
        s.when(ordered, 'nothing more')
        s.flag(ordered)
        s.move(helper, speed(3), JUMP, there, face(RIGHT), rest(lasts), pose(SHOCKED), rest(2), JUMP, away, pose(LIES),
               wait=False)
        s.shout('KEFKA: You! Get in his way!', 1)
        s.back()
    s.label('idler')
    s.say('SOLDIER: The General says we\'ll be home before winter, Sir.')
    s.back()

    s.label('caught')
    s.watch_ends(SABIN)
    s.move(SABIN, rest(1))
    s.do(0x55, 0xE0)
    s.move(LEADER, speed(3), JUMP, walk(LEFT, 1), pose(KNEELS), rest(8))
    s.say(524)
    s.go('chase begins')

    s.label('reached')
    s.when(POURING, 'nothing more')
    s.when(CHASED, 'nothing more', False)
    s.watch_ends(SABIN)
    s.move(SABIN, rest(1), face(LEFT))
    s.move(LEADER, face(LEFT), rest(3))
    s.say(526)
    s.do(0x78, LAST_HELPER)
    s.move(LAST_HELPER, speed(3), JUMP_HIGH, walk(RIGHT, 5), wait=False)
    s.move(LEADER, speed(3), JUMP, walk(LEFT, 1), wait=False)
    fade_out(s)
    s.until_done(LEADER)
    s.do(0xF0, 0)
    s.flag(SONG_HELD)
    s.flag(NO_DASH, False)
    s.flag(POURING)
    s.quarters(6)
    arrive(s, CAMP, 11, 29, RIGHT)
    fade_in(s)
    s.move(WITNESS, rest(6))
    s.say('SOLDIER: That\'s all of it, Sir.\nThree crates.\nBut I won\'t pour it in!')
    s.say("KEFKA: Fool!\nThen I'll do it MYSELF!")
    s.move(LEADER, face(LEFT), rest(4))
    play_on(s)


# ---- the river ----

def river(s):
    s.label('river opens')
    s.do(0x42, CHEMIST, 0x42, LEO, 0x42, MESSENGER, 0x42, PIGEON_SOLDIER, 0x42, SABIN, 0x42, LAST_HELPER, 0x42, FISH_1,
         0x42, FISH_2, 0x42, FISH_3)
    for helper in HELPERS:
        s.do(0x42, helper)
    for x, y in CRATES:
        s.do(0x73, x, y, 1, 1, CRATE_TILE)
    s.back()

    for n, ((x, y), taken) in enumerate(zip(CRATES, TAKEN)):
        for _, _, way in BESIDE:
            s.label('crate %d %d' % (n, way))
            s.when(FACES + way, 'nothing more', False)
            s.go('crate %d' % n)
        s.label('crate %d' % n)
        s.when(BUTTON_A, 'nothing more', False)
        s.when(POURING, 'nothing more', False)
        s.when(taken, 'nothing more')
        s.when(CARRIES, 'nothing more')
        s.flag(taken)
        s.flag(CARRIES)
        s.move(LEADER, pose(KNEELS), rest(6))
        s.do(0x74, x, y, 1, 1, GROUND_TILE, 0x75)
        s.move(LEADER, face(DOWN), rest(3))
        s.when(COMPLAINED, 'nothing more', False)
        s.flag(COMPLAINED, False)
        s.say("KEFKA: Ugh! They weigh a ton!")
        s.back()

    s.label('witness')
    s.say("SOLDIER: My brother was taken prisoner, Sir… He's still in there!")
    s.back()

    s.label('pour')
    s.when(CARRIES, 'nothing more', False)
    s.flag(CARRIES, False)
    s.move(LEADER, face(LEFT), rest(4), POURS * 4, face(LEFT))
    s.when(TWO_POURED, 'third crate')
    s.when(ONE_POURED, 'second crate')
    s.flag(ONE_POURED)
    tint(s, 3, 20)
    s.quarters(4)
    s.back()

    s.label('second crate')
    s.flag(TWO_POURED)
    tint(s, 3, 20)
    s.move(WITNESS, speed(1), walk(LEFT, 1), rest(4))
    s.say('SOLDIER: Sir… The children drink from that river, too!')
    s.move(LEADER, face(RIGHT), rest(8))
    s.say("KEFKA: So what?\nThey're from Doma!")
    s.move(LEADER, face(LEFT), rest(10))
    s.back()

    s.label('third crate')
    s.flag(ALL_POURED)
    tint(s, 2, 24)
    s.quarters(8)
    s.move(WITNESS, pose(BOWS), rest(16), speed(3), walk(UP, 1), walk(RIGHT, 6), HIDE)
    s.quarters(4)
    s.move(LEADER, face(DOWN), rest(6))
    s.say('KEFKA: Sssh!\n……Listen.')
    s.back()

    for x, moves in ((4, walk(DOWN, 1) + walk(RIGHT, 2)), (5, walk(DOWN, 1) + walk(RIGHT, 1)), (6, walk(DOWN, 1)),
                     (7, walk(DOWN, 1) + walk(LEFT, 1))):
        s.label('listen from %d' % x)
        s.when(ALL_POURED, 'nothing more', False)
        s.move(LEADER, speed(1), moves, rest(10), walk(DOWN, 4), rest(6), face(LEFT), rest(20))
        s.go('music')

    # the original's scene from here on
    s.label('music')
    s.quarters(8)
    s.do(0xF0, 0x16)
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
    beginning(s)
    kefka_room.room(s)
    kefka_room.soldiers(s)
    kefka_room.cells(s)
    kefka_study.opens(s, original, kefka_room.LEARNT[2])
    palace(s, dark_tile)
    audience(s)
    testing(s)
    chase(s)
    river(s)
    kefka_crown.beginning(s, original)
    kefka_factory.beginning(s, original)
    kefka_gate.beginning(s, original)
    return s, s.finish()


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
                            kefka_ruse.DISMANTLED_SQUARES, kefka_study.SQUARES, (), ())]
    squares[1] += tents
    for pack in packs:
        espers = [row.unpack_from(pack.data('map_objects'), (first_of_lab + n) * row.size)
                  for n in range(2 * kefka_crown.ESPERS)]
        lists = [people(rows, place_of) for rows in (PALACE_PEOPLE, CAMP_PEOPLE, story_choice.PEOPLE,
                                                     kefka_crown.LAB_PEOPLE, kefka_crown.WORKROOM_PEOPLE,
                                                     kefka_crown.YARD_PEOPLE, kefka_factory.FLOOR_PEOPLE,
                                                     kefka_factory.RESEARCH_PEOPLE, kefka_factory.OFFICE_PEOPLE,
                                                     kefka_ruse.PRISON_PEOPLE, kefka_ruse.DISMANTLED_PEOPLE)]
        kefka_factory.battles(pack)
        kefka_battles.build(pack, pack is english)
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
        lengthened(pack, 'map_object_starts', 'map_objects', row,
                   lists)
        lengthened(pack, 'map_trigger_starts', 'map_triggers', trigger, squares)
        for name in ('tile_exit_starts', 'long_exit_starts', 'chest_starts'):
            pack.add(name, pack.data(name)[-2:] * len(ORIGINALS))
        pack.add('map_entrance_scripts', struct.pack(
            '<14I', *(s.labels[name] for name in ('palace opens', 'camp opens', 'choice opens', 'lab opens',
                                                 'workroom opens', 'yard opens', 'floor opens', 'research opens',
                                                 'office opens', 'prison opens', 'dismantled opens', 'study opens',
                                                 'bay opens', 'injection opens'))))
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
