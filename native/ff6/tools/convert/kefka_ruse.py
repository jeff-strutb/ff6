"""kefka_ruse.py: the fourth chapter's second part: the prison is a ruse of the Emperor's.

While the heroes have four minutes to talk to the soldiers before dinner is served, as in the original, Kefka has the
same four to get to the room where Celes and he were infused, find what is left of her Runic, and be back behind his
bars. Most of the soldiers would give him away; a few would rather go on fighting. When the time is up he begins again
in the cell. The flasks in the room are put there by src/field/infusion.c.
"""
import struct

from . import kefka_infusion as rig, kefka_room, kefka_workrooms as rooms, story_choice
from .event_writer import (DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, over_again, pose, put, rest, speed, walk)
from .kefka_common import (BOWS, FACES, IS_KEFKA, IS_SOLDIER, KNEELS, LAUGHS, NOTHING, NO_SONG, PRISON, SHOCKED, SONG,
                           SONG_DIES_AWAY, SONG_HELD, SOUND, arrive, fade_in, fade_out, play_on)
from .kefka_gate import (BLUE, CAUGHT, CHAPTER_FLAGS, EMPTY, HER_FLASK, IN_HIS_HAND, LIFT_TAKEN, LURED, NONE, SEEN_BY_LOCKE,
                         SEEN_IN_FRONT, SOFT, SONG_AT_VOLUME, TOLD, WORKMAN, WORKMAN_GONE, flags, flask, kefka_leads)

FOUR_MINUTES, TIMER_FLAGS = 4 * 60 * 60, 0x70       # frames; the clock runs everywhere and is seen, as the original's
START_TIMER, STOP_TIMER, MENU_LEADS_TO = 0xA0, 0xA1, 0xEE
UNDER_MARTIAL_LAW, CELESS_SONG = 0x1D, 0x12

# ---- the palace ----

JAILER, ALLY, FRONT, LOCKE, FOOT, BALCONY, LIFTMAN = range(0x10, 0x17)
IS_LOCKE = 1, 1
PRISON_PEOPLE = (
    (81, 57, IS_SOLDIER, UP, 'the jailer'), (33, 24, IS_SOLDIER, LEFT, 'ally'), (24, 31, IS_SOLDIER, DOWN, NOTHING),
    (17, 32, IS_LOCKE, RIGHT, NOTHING), (15, 24, IS_SOLDIER, UP, NOTHING), (11, 18, IS_SOLDIER, LEFT, NOTHING),
    (8, 11, IS_SOLDIER, RIGHT, 'liftman'),
)
PRISON_SQUARES = ((81, 59, 'out of the cells'), (81, 60, 'out of the cells'), (31, 22, 'to the cells'),
                  (23, 33, 'front door'), (22, 33, 'front door'), (24, 33, 'front door'), (9, 10, 'to the lift'))
CELL = 76, 50
HERS = 0                                # the place of her flask on the floor, the furthest from the door
# How they look about, how far they see, and what they say when they see him.
WATCHERS = (
    (FRONT, 5, ((LEFT, 22), (DOWN, 10), (RIGHT, 22), (UP, 16)), 'seen in front'),
    (FOOT, 4, ((UP, 22), (RIGHT, 16), (DOWN, 14), (LEFT, 26)), 'seen by a soldier'),
)
ON_HIS_ROUND = (                        # those who walk up and down
    (LOCKE, 4, walk(RIGHT, 4) + rest(10) + face(UP) + rest(14) + walk(LEFT, 4) + rest(10) + face(UP) + rest(18),
     'seen by locke'),
    (BALCONY, 4, walk(LEFT, 2) + rest(16) + walk(RIGHT, 5) + rest(20) + face(DOWN) + rest(12) + walk(LEFT, 3),
     'seen by a soldier'),
)

def beginning(s, original):
    the_guard(s)
    palace(s)
    room(s)
    runic(s)


def the_guard(s):
    s.label('ruse begins')
    kefka_leads(s)
    arrive(s, PRISON, *CELL, DOWN)
    s.do(0x78, JAILER)
    fade_in(s)
    s.quarters(4)
    s.move(LEADER, rest(4), face(LEFT), rest(6), face(RIGHT), rest(6), face(DOWN))
    s.say("KEFKA: …Are they gone?")
    s.move(JAILER, speed(2), walk(LEFT, 5), walk(UP, 5))
    s.say("GUARD: They're gone, Sir.")
    s.move(LEADER, pose(KNEELS), rest(6), face(DOWN))
    s.say("KEFKA: FINALLY! I thought they'd never leave!")
    s.say("GUARD: You had them fooled, Sir! They really think you're locked up!")
    s.say("KEFKA: And the Emperor told me to look SORRY! Hah!")
    s.say("GUARD: He's got them running around making friends with the soldiers, Sir. Dinner's in four minutes.\f"
          "GUARD: He's going to ask them what he should do with you. You have to be in there when he does.")
    s.say("KEFKA: Four minutes? That's all I need!")
    s.move(LEADER, face(UP), rest(12))
    s.say("KEFKA: All those Espers, and they got away from me! But if I had Runic, like Celes…")
    s.move(LEADER, face(DOWN), rest(5))
    s.say("KEFKA: Cid gave it to her when she was a baby. And he never throws anything away! There must be some "
          "left!")
    s.say("GUARD: In the Research Facility, Sir? But they're taking the whole place apart!")
    s.say("KEFKA: They'd better not touch my chair!")
    s.move(JAILER, pose(BOWS), rest(4), face(UP))
    s.say("GUARD: The service lift still runs, Sir. Through the front hall, up the west stairs, top door.\fGUARD: "
          "But don't let anybody see you, Sir! If they tell the Returners, dinner's off!")
    s.move(LEADER, rest(6))
    s.say("KEFKA: I could burn the lot of them! …But the Emperor wants his dinner first.")
    s.say("GUARD: There's one of us in the front hall, Sir. He'd rather keep fighting, too. He'll help you!")
    s.do(SOUND, 0x15, SONG_DIES_AWAY, 0x40)
    s.move(JAILER, walk(DOWN, 5), walk(RIGHT, 5), face(UP))
    s.label('clock starts')
    s.flag(SONG_HELD)
    s.do(SONG, NO_SONG, SONG, UNDER_MARTIAL_LAW)
    s.do(START_TIMER, struct.pack('<H', FOUR_MINUTES))
    s.timer_leads_to('dinner without him', TIMER_FLAGS)
    s.do(MENU_LEADS_TO)
    s.to('what is missing')
    play_on(s)

    # He is late: dinner is over for him, and it all begins anew.
    s.label('dinner is over')
    s.do(STOP_TIMER, 0, 0x3B)
    s.move(LEADER, face(UP), rest(6))
    s.do(SOUND, 0x15, SONG_DIES_AWAY, 0x40)
    s.quarters(2)
    s.say("Somewhere above, a dinner bell rings.")
    story_choice.narrate(s, "The Emperor asked his guests what should become of Kefka, and led them down to the cells.\f"
                            "There was nobody in them.")
    flags(s, off=(*CHAPTER_FLAGS, *rig.FLAGS))
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.say("GUARD: They've gone, Sir. Dinner's in four minutes.")
    s.say("KEFKA: No more dawdling! Up the west stairs, her flask, and back in here!")
    s.go('clock starts')

    s.label('what is missing')
    s.when(LIFT_TAKEN, 'missing in the room')
    s.say("KEFKA: The front hall, the west stairs, the top door! And back in here before they sit down!")
    s.back()


def palace(s):
    s.label('prison opens')
    not_lured = s.own_label()
    s.when(LURED, not_lured, False)
    s.do(0x42, FRONT, 0x42, ALLY)
    s.label(not_lured)
    for who, sight, looks, seen in WATCHERS:
        gone = s.own_label()
        if who == FRONT:
            s.when(LURED, gone)
        s.move(who, over_again(b''.join(face(way) + rest(turns) for way, turns in looks)), wait=False)
        s.watch(who, sight, 0, seen, NOTHING)
        s.label(gone)
    for who, sight, moves, seen in ON_HIS_ROUND:
        s.move(who, speed(1), over_again(moves), wait=False)
        s.watch(who, sight, 0, seen, NOTHING)
    s.back()

    s.label('the jailer')
    s.say("GUARD: Through the front hall, Sir, and up the west stairs. It's the top door!")
    s.say("KEFKA: I know, I KNOW!")
    s.back()
    s.label('out of the cells')
    fade_out(s)
    arrive(s, PRISON, 31, 23, DOWN)
    fade_in(s)
    play_on(s)
    s.label('to the cells')
    s.say("KEFKA: Not empty-handed!")
    s.move(LEADER, speed(2), walk(DOWN, 1))
    s.back()
    s.label('front door')
    s.say("KEFKA: Not that way! Half of Vector's out there, and I'm supposed to be in JAIL!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('ally')
    s.move(ALLY, pose(BOWS), rest(4))
    s.say("SOLDIER: Sir Kefka! Is it true? Do we really have to make peace with the Returners?")
    s.say("SOLDIER: I'd rather fight! What can I do, Sir?")
    s.say("KEFKA: There's a soldier in the front hall. Get him out of my way!")
    s.say("SOLDIER: Leave it to me, Sir! I'll tell him they're handing out medals!")
    s.flag(LURED)
    s.watch_ends(FRONT)
    # Round Kefka, down the stairs, and out by the front door with the other.
    s.do(0x78, FRONT, 0x78, ALLY)
    round_him, on_the_stairs = s.own_label(), s.own_label()
    s.when(FACES + RIGHT, round_him)
    s.move(ALLY, speed(3), walk(LEFT, 3), walk(DOWN, 1))
    s.go(on_the_stairs)
    s.label(round_him)
    s.move(ALLY, speed(3), walk(DOWN, 1), walk(LEFT, 3))
    s.label(on_the_stairs)
    s.move(ALLY, walk(DOWN, 6), walk(LEFT, 5))
    s.say("VOICE: Medals!? Where!?")
    s.move(FRONT, speed(3), walk(DOWN, 3), HIDE, wait=False)
    s.move(ALLY, rest(2), walk(LEFT, 2), walk(DOWN, 3), HIDE)
    s.move(LEADER, face(LEFT), rest(6), face(DOWN))
    s.say("KEFKA: What an idiot!\n…Where's MY medal?")
    play_on(s)

    s.label('seen in front')
    s.flag(SEEN_IN_FRONT)
    s.go('seen by one of them')
    s.label('seen by a soldier')
    s.flag(SEEN_IN_FRONT, False)
    s.label('seen by one of them')
    s.flag(SEEN_BY_LOCKE, False)
    for who in (FRONT, FOOT, BALCONY):
        s.move(who, rest(1), wait=False)        # he stands where he is
    s.move(LEADER, rest(5))
    known = s.own_label()
    s.when(CAUGHT, known)
    s.say("SOLDIER: KEFKA!? He's escaped! Somebody stop him!!")
    s.go('taken back')
    s.label(known)
    s.say("SOLDIER: It's Kefka! He's out AGAIN!!")
    s.go('taken back')

    s.label('seen by locke')
    s.flag(SEEN_BY_LOCKE)
    s.move(LOCKE, rest(1), wait=False)
    s.move(LEADER, rest(5))
    s.say("LOCKE: Hey! Isn't that Kefka!? Who let YOU out!?")
    s.say("KEFKA: Hmph! Can't a man stretch his legs!?")

    s.label('taken back')
    fade_out(s)
    s.do(SOUND, 0x5F)
    s.quarters(3)
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.when(CAUGHT, 'quietly')
    s.flag(CAUGHT)
    s.say("GUARD: I told them you'd picked the lock, Sir. I had to put you back in. They were watching!")
    s.say("KEFKA: Then wait until they're gone, and let me OUT!")
    s.label('quietly')
    s.when(SEEN_BY_LOCKE, 'what locke does')
    s.when(SEEN_IN_FRONT, 'what the one in front does')
    s.say("KEFKA: Sooner or later they all turn their backs. THEN I go!")
    s.go('out again')
    s.label('what the one in front does')
    s.say("KEFKA: That one by the front door just stands there! Somebody will have to get rid of him for me!")
    s.go('out again')
    s.label('what locke does')
    s.say("KEFKA: That thief paces up and down like a sentry! I'll go when he's looking the other way!")
    s.label('out again')
    s.do(SOUND, 0x15)
    play_on(s)

    s.label('liftman')
    s.when(TOLD, 'liftman waits')
    s.flag(TOLD)
    s.say("SOLDIER: Research Facility, Sir? There's hardly anything left down there.")
    s.say("KEFKA: There had better be a FLASK left!")
    s.label('liftman waits')
    s.say("SOLDIER: I'll hold the lift for you, Sir.")
    s.back()
    s.label('to the lift')
    fade_out(s)
    s.do(SOUND, 0xDF)
    s.flag(LIFT_TAKEN)
    s.quarters(3)
    arrive(s, HER_FLASK, 16, 12, DOWN, name=True)
    s.move(LEADER, put(16, 10), face(DOWN), rest(1))
    s.do(0x78, LEADER)
    fade_in(s)
    s.move(LEADER, speed(2), walk(DOWN, 1), walk(RIGHT, 1), face(LEFT))
    s.do(0x36, LEADER)
    s.quarters(8)                       # until the name of the place is gone
    s.go('workman')


def room(s):
    s.label('her flask stands there')
    flask(s, HERS, BLUE)
    for place in (1, 2):
        flask(s, place, EMPTY)
    here = s.own_label()
    s.when(WORKMAN_GONE, here, False)
    s.do(0x42, WORKMAN)
    s.label(here)
    s.back()

    s.label('workman')
    s.flag(WORKMAN_GONE)
    s.below = True
    s.say("WORKMAN: Mind your step! We've orders to take it all apart. Just a lot of old…")
    s.move(WORKMAN, face(RIGHT), rest(3), pose(SHOCKED), rest(6))
    s.say("WORKMAN: ……! You're Kefka! But you're supposed to be in jail!")
    s.say("KEFKA: Never mind that! Where are Cid's flasks!?")
    s.move(WORKMAN, face(LEFT), rest(4), face(RIGHT), rest(2))
    s.say("WORKMAN: Th…the flasks, Sir? On the floor, down in the corner. We were going to throw them out!")
    s.say("KEFKA: Throw them OUT!?")
    s.move(WORKMAN, pose(SHOCKED), rest(3))
    s.say("WORKMAN: Take anything you like! I never saw you!")
    s.below = False
    s.do(0x78, WORKMAN)
    s.move(WORKMAN, speed(3), walk(RIGHT, 3), walk(UP, 1), walk(RIGHT, 1), walk(UP, 2), HIDE)
    play_on(s)

    s.label('flask 1')
    s.say("A flask with a paper label…\nADULT SUBJECT No. 1\nEMPTY")
    s.say("KEFKA: Why, that one's MINE!")
    s.back()
    s.label('flask 2')
    s.say("A flask with a paper label…\nGENERAL LEO\nREFUSED")
    s.say("KEFKA: Leo, you coward!")
    s.back()

    s.label('not yet back')
    s.say("KEFKA: I can't go back yet! Not without that Runic!")
    s.move(LEADER, speed(2), walk(DOWN, 1))
    s.back()
    s.label('missing in the room')
    s.say("KEFKA: Her flask! It's down in the corner, with the others!")
    s.back()


def runic(s):
    """The clock stands still for this. Whichever way he comes to her flask, he goes on from (9, 16), clear of the others."""
    ways = {'flask 3': walk(RIGHT, 3), 'flask 3 from the left': walk(UP, 1) + walk(RIGHT, 4),
            'flask 3 from below': walk(RIGHT, 3) + walk(UP, 2)}
    facing = {'flask 3': DOWN, 'flask 3 from the left': RIGHT, 'flask 3 from below': UP}
    for label, way in ways.items():
        s.label(label)
        s.do(STOP_TIMER, 0, MENU_LEADS_TO)
        s.to(NOTHING)
        s.move(LEADER, face(facing[label]), rest(2))
        s.call('her flask')
        s.move(LEADER, speed(2), way)
        s.go('to the machine')

    s.label('her flask')
    s.do(SONG_DIES_AWAY, 0x60)
    s.say("A flask with a paper label…\nCELES CHERE\nRUNIC")
    s.do(SONG_AT_VOLUME, CELESS_SONG, SOFT)
    s.say("A drop of the original infusion clings to the bottom. It stirs…")
    s.move(LEADER, pose(0x10), rest(4))
    flask(s, HERS, NONE)
    flask(s, IN_HIS_HAND, BLUE)
    s.do(SOUND, 0xBA)
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: You left a little for me, Professor!")
    s.back()

    # Her flask goes into the machine, and he to the switches and into the chair.
    s.label('to the machine')
    s.do(0x78, LEADER)
    s.move(LEADER, speed(2), walk(RIGHT, 8), walk(UP, 3), face(LEFT), rest(6))
    s.say("KEFKA: So THIS is where she got it! The same chair, too!")
    s.move(LEADER, walk(UP, 1), walk(LEFT, 5), face(UP), rest(4), pose(0x17), rest(4))
    flask(s, IN_HIS_HAND, NONE)
    s.do(SOUND, 0x15)
    s.move(LEADER, face(UP), rest(4), face(DOWN), rest(6))
    s.say("KEFKA: Runic… It swallows any spell that's cast!")
    s.move(LEADER, walk(RIGHT, 6), walk(UP, 1), rest(3))
    rooms.throws(s, True)
    s.do(SOUND, 0x15)
    s.move(LEADER, rest(3))
    into_the_chair(s)
    s.say("KEFKA: You wasted it, Celes! I know what it's REALLY for!")
    s.flag(rig.FROM_LEFT)
    s.do(SOUND, 0x50)
    s.quarters(5)
    kefka_room.light_through(s, IS_KEFKA[1], 0x1B, 2)
    s.move(LEADER, pose(SHOCKED), rest(4))
    s.do(0x55, rig.WHITE, SOUND, 0x8D)
    s.flag(rig.FROM_LEFT, False)
    s.move(LEADER, pose(KNEELS), rest(8), face(LEFT), rest(8))
    s.say("KEFKA: Brrr! It's COLD!")
    s.move(LEADER, face(DOWN), rest(10))
    s.say("KEFKA: It takes one spell, and then it stops…")
    s.move(LEADER, face(RIGHT), rest(8), face(UP), rest(8))
    s.say("KEFKA: But what if it DIDN'T stop…?")
    s.quarters(3)
    s.move(LEADER, speed(2), walk(RIGHT, 1), walk(UP, 1), walk(RIGHT, 1), walk(UP, 1), rest(4))
    s.do(SONG, NO_SONG)
    rooms.throws(s, False)
    s.do(SOUND, 0x15)
    s.move(LEADER, rest(3))
    rooms.throws(s, True, (rooms.SWITCHES[0], rooms.SWITCHES[2]))
    s.do(SOUND, 0x15)
    s.move(LEADER, rest(6))
    s.say('Kefka turns the switches the wrong way round.')
    into_the_chair(s)
    s.quarters(2)
    s.flag(rig.BACKWARD)
    s.flag(rig.FROM_LEFT)
    s.do(SOUND, 0x50)
    s.quarters(3)
    s.move(LEADER, pose(SHOCKED), rest(8), pose(KNEELS), rest(4))
    kefka_room.light_through(s, IS_KEFKA[1], 0x0B, 2)
    s.say("KEFKA: It…won't…STOP!")
    s.flag(rig.OVERLOAD)
    for light in (rig.PURPLE, rig.WHITE, rig.PURPLE, rig.WHITE):
        s.do(0x58, 0xF3, SOUND, 0x51, 0x55, light)
        s.move(LEADER, pose(SHOCKED), rest(4), pose(KNEELS), rest(3))
        kefka_room.light_through(s, IS_KEFKA[1], 0x0B, 1)
    s.do(0x58, 0)
    s.flag(rig.OVERLOAD, False)
    s.flag(rig.FROM_LEFT, False)
    s.quarters(6)
    s.flag(rig.BACKWARD, False)
    s.do(SOUND, 0x8D)
    s.say('Something hard rattles in the machine.')
    s.move(LEADER, face(DOWN), rest(10), face(LEFT), rest(8), speed(1), walk(RIGHT, 1), walk(UP, 1), walk(LEFT, 5), face(UP),
           rest(4), pose(0x17), rest(6), face(DOWN), rest(8))
    s.say("KEFKA: Magicite…! But it's no bigger than a speck.")
    s.move(LEADER, rest(12))
    s.say("KEFKA: I tore out every last drop of HER magic…and it turned to stone!")
    s.move(LEADER, face(RIGHT), rest(8), face(DOWN), rest(10), LAUGHS * 3, face(DOWN))
    s.say("KEFKA: Hee, hee, hee…\nNow for a REAL Esper!")
    s.quarters(4)
    fade_out(s)
    flags(s, off=(*CHAPTER_FLAGS, *rig.FLAGS))
    back_in_time(s)


def into_the_chair(s):
    """From the switches."""
    s.move(LEADER, speed(2), walk(DOWN, 1), walk(LEFT, 1), walk(DOWN, 1), walk(LEFT, 1), face(LEFT), rest(5))


def back_in_time(s):
    s.do(SONG, UNDER_MARTIAL_LAW)
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.do(SOUND, 0x15)
    s.do(0x78, JAILER)
    s.move(JAILER, speed(3), walk(LEFT, 5), walk(UP, 5))
    s.say("GUARD: They're sitting down now, Sir! Any moment he'll ask them about you!")
    s.say("KEFKA: How do I look?")
    s.move(JAILER, rest(8))
    s.say("GUARD: Terrible, Sir!")
    s.say("KEFKA: Perfect!")
    s.say("GUARD: And if they tell him to let you rot in here?")
    s.say("KEFKA: Let them! As soon as they're gone, he'll send me after those Espers!")
    s.move(JAILER, speed(2), walk(DOWN, 5), walk(RIGHT, 5), face(UP))
    s.move(LEADER, face(UP), rest(10), face(DOWN), rest(10))
    s.say("KEFKA: Grrr! How DARE they put me in a place like this!")
    s.quarters(3)
    s.say("KEFKA: Hee, hee, hee…")
    s.quarters(3)
    s.do(SONG_DIES_AWAY, 0x60)
    fade_out(s)
    s.flag(SONG_HELD, False)
