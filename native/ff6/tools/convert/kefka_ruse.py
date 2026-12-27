"""kefka_ruse.py: the fourth chapter's second part: the prison is a ruse of the Emperor's.

While the heroes have four minutes to talk to the soldiers before dinner is served, as in the original, Kefka has the
same four to get to the hall where Celes was infused, put together what is left of the old rig, and be back behind his
bars. Most of the soldiers would give him away; a few would rather go on fighting. When the time is up he begins again
in the cell. What lies about in the hall is put there by src/field/infusion.c.
"""
import struct

from . import kefka_infusion as rig, story_choice
from .event_writer import (CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, over_again, pose, rest, speed, walk)
from .kefka_common import (BOWS, DISMANTLED, IS_SOLDIER, KNEELS, NOTHING, PRISON, SHOCKED, SOUND, arrive,
                           fade_in, fade_out, play_on)
from .kefka_gate import CHAPTER_FLAGS, flags, kefka_leads

FOUR_MINUTES, TIMER_FLAGS = 4 * 60 * 60, 0x70       # frames; the clock runs everywhere and is seen, as the original's
START_TIMER, STOP_TIMER, MENU_LEADS_TO = 0xA0, 0xA1, 0xEE
LURED, CAUGHT, TOLD, LIFT_TAKEN, WORKMAN_GONE = CHAPTER_FLAGS[1:6]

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
# How they look about, how far they see, and what they say when they see him.
WATCHERS = (
    (FRONT, 5, ((LEFT, 22), (DOWN, 10), (RIGHT, 22), (UP, 16)), 'seen by a soldier'),
    (FOOT, 4, ((UP, 22), (RIGHT, 16), (DOWN, 14), (LEFT, 26)), 'seen by a soldier'),
)
ON_HIS_ROUND = (                        # those who walk up and down
    (LOCKE, 4, walk(RIGHT, 4) + rest(10) + face(UP) + rest(14) + walk(LEFT, 4) + rest(10) + face(UP) + rest(18),
     'seen by locke'),
    (BALCONY, 4, walk(LEFT, 2) + rest(16) + walk(RIGHT, 5) + rest(20) + face(DOWN) + rest(12) + walk(LEFT, 3),
     'seen by a soldier'),
)

# ---- the hall ----

WORKMAN = 0x10
DISMANTLED_PEOPLE = (9, 17, IS_SOLDIER, UP, 'workman'),
DISMANTLED_SQUARES = (
    (19, 12, 'the chair'), (20, 12, 'the chair'), (10, 15, 'the seat'),
    *((x, 11, 'left coil') for x in (6, 7)), *((x, 18, 'right coil') for x in (8, 9)),
    (15, 19, 'flask 1'), (16, 19, 'flask 2'), (17, 19, 'flask 3'), *((x, 24, 'not yet back') for x in (9, 10, 11)),
)


def beginning(s, original):
    the_guard(s)
    palace(s)
    hall(s)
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
          "But don't let the men see you! Most of them hate you, Sir.")
    s.say("KEFKA: Hmph! The ingrates!")
    s.say("GUARD: But some of us would rather keep fighting. We'll help you, Sir!")
    s.do(SOUND, 0x15)
    s.move(JAILER, walk(DOWN, 5), walk(RIGHT, 5), face(UP))
    s.label('clock starts')
    s.do(START_TIMER, struct.pack('<H', FOUR_MINUTES))
    s.timer_leads_to('dinner without him', TIMER_FLAGS)
    s.do(MENU_LEADS_TO)
    s.to('what is missing')
    play_on(s)

    # He is late: dinner is over for him, and it all begins anew.
    s.label('dinner without him')
    s.do(STOP_TIMER, 0, 0x3B)
    s.move(LEADER, pose(SHOCKED), rest(6))
    s.do(SOUND, 0x15)
    s.quarters(2)
    s.say("Somewhere above, a dinner bell rings.")
    story_choice.narrate(s, "The Emperor asked his guests what should become of Kefka, and led them down to the cells.\f"
                            "There was nobody in them.")
    flags(s, off=(LURED, CAUGHT, TOLD, LIFT_TAKEN, WORKMAN_GONE, *rig.FLAGS))
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.say("GUARD: They've gone, Sir. Dinner's in four minutes.")
    s.say("KEFKA: Then I'd better hurry!")
    s.go('clock starts')

    s.label('what is missing')
    s.when(LIFT_TAKEN, 'missing in the hall')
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
    s.say("KEFKA: Not that way! The whole town's out for my hide!")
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
    s.do(0x42, FRONT, 0x78, ALLY)
    s.move(ALLY, speed(3), walk(LEFT, 3), walk(DOWN, 6), HIDE)
    s.say("VOICE: Medals!? Where!?")
    s.move(LEADER, face(LEFT), rest(6), face(DOWN))
    s.say("KEFKA: What an idiot!\n…Where's MY medal?")
    play_on(s)

    s.label('seen by a soldier')
    s.move(LEADER, pose(SHOCKED), rest(5))
    known = s.own_label()
    s.when(CAUGHT, known)
    s.say("SOLDIER: KEFKA!? He's escaped! Somebody stop him!!")
    s.go('taken back')
    s.label(known)
    s.say("SOLDIER: It's Kefka! He's out AGAIN!!")
    s.go('taken back')

    s.label('seen by locke')
    s.move(LEADER, pose(SHOCKED), rest(5))
    s.say("LOCKE: Hey! Isn't that…")
    s.say("KEFKA: Ackk!")

    s.label('taken back')
    fade_out(s)
    s.do(SOUND, 0x5F)
    s.quarters(3)
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.when(CAUGHT, 'quietly')
    s.flag(CAUGHT)
    s.say("GUARD: I have to lock you up again, Sir. They're watching!")
    s.say("KEFKA: Then wait until they're gone, and let me OUT!")
    s.label('quietly')
    s.do(SOUND, 0x15)
    play_on(s)

    s.label('liftman')
    s.when(TOLD, 'liftman waits')
    s.flag(TOLD)
    s.say("SOLDIER: Research Facility, Sir? There's hardly anything left down there.")
    s.say("KEFKA: There had better be a CHAIR left!")
    s.label('liftman waits')
    s.say("SOLDIER: I'll hold the lift for you, Sir.")
    s.back()
    s.label('to the lift')
    fade_out(s)
    s.do(SOUND, 0xDF)
    s.flag(LIFT_TAKEN)
    s.quarters(3)
    arrive(s, DISMANTLED, 10, 22, UP, name=True)
    fade_in(s)
    play_on(s)


def hall(s):
    s.label('dismantled opens')
    s.do(0x60, 0x0E, 6)                 # the light of the sparks
    here = s.own_label()
    s.when(WORKMAN_GONE, here, False)
    s.do(0x42, WORKMAN)
    s.label(here)
    s.back()

    s.label('workman')
    for flag in (rig.IN_TOW, rig.CHAIR_OUT):
        s.when(flag, 'workman sees nothing')
    s.flag(WORKMAN_GONE)
    s.say("WORKMAN: Mind your step. We've orders to take it all apart. The chair with the straps was in the way, so I…")
    s.move(WORKMAN, pose(SHOCKED), rest(5))
    s.say("WORKMAN: ……! You're Kefka! But you're supposed to be in jail!")
    s.say("KEFKA: Never mind that! Where's my chair!?")
    s.say("WORKMAN: Y…your chair, Sir?")
    s.say("KEFKA: The one with the STRAPS, you fool!")
    s.say("WORKMAN: Up at the east end, out of our way!\fWORKMAN: Its cables are lying around somewhere, "
          "and we're stacking the flasks in the corner!")
    s.do(0x78, WORKMAN, 0x78, LEADER)
    s.move(WORKMAN, speed(3), walk(RIGHT, 1), walk(DOWN, 7), HIDE)
    s.do(0x36, LEADER)
    play_on(s)

    s.label('workman sees nothing')
    s.say("WORKMAN: Take anything you like! I never saw you!")
    s.back()

    s.label('the chair')
    for flag in (rig.IN_TOW, rig.CHAIR_OUT):
        s.when(flag, NOTHING)
    s.do(SOUND, 0xBA)
    s.flag(rig.IN_TOW)
    s.say("KEFKA: There you are! What have they DONE to you!?")
    s.back()

    for label, flag in (('left coil', rig.LEFT_CABLE), ('right coil', rig.RIGHT_CABLE)):
        s.label(label)
        s.when(flag, NOTHING)
        s.flag(flag)
        s.do(SOUND, 0xBA)
        s.say("Found one of the chair's cables!")
        s.back()

    s.label('flask 1')
    s.when(rig.RUNIC, NOTHING)
    s.say("A flask with a paper label…\nADULT SUBJECT No. 1\nEMPTY")
    s.say("KEFKA: Why, that one's MINE!")
    s.back()
    s.label('flask 2')
    s.when(rig.RUNIC, NOTHING)
    s.say("A flask with a paper label…\nGENERAL LEO\nREFUSED")
    s.say("KEFKA: Leo, you coward!")
    s.back()
    s.label('flask 3')
    s.when(rig.RUNIC, NOTHING)
    s.say("A flask with a paper label…\nCELES CHERE\nRUNIC")
    s.say("A drop of the original infusion clings to the bottom. It stirs…")
    s.flag(rig.RUNIC)
    s.do(SOUND, 0xBA)
    s.say("KEFKA: You left a little for me, Professor!")
    s.back()

    s.label('not yet back')
    s.say("KEFKA: I can't go back yet! Not without that Runic!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('the seat')
    s.when(rig.CHAIR_OUT, 'chair stands')
    s.when(rig.IN_TOW, 'chair comes')
    s.back()
    s.label('chair comes')
    s.flag(rig.IN_TOW, False)
    s.flag(rig.CHAIR_OUT)
    s.do(SOUND, 0x15, 0x58, 0xF2)
    s.quarters(1)
    s.do(0x58, 0)
    s.say("The chair drops back into its old marks on the floor.")
    s.label('chair stands')
    s.when(rig.LEFT_CABLE, 'left is there', False)
    s.when(rig.RIGHT_CABLE, 'right is there', False)
    s.when(rig.RUNIC, 'runic')
    s.say("KEFKA: Now, where's that flask? The one marked Runic!")
    s.back()
    s.label('left is there')
    s.when(rig.RIGHT_CABLE, 'one cable missing')
    s.say("KEFKA: Now for the cables! It needs TWO of them!")
    s.back()
    s.label('right is there')
    s.label('one cable missing')
    s.say("KEFKA: That's one cable! Where's the other one!?")
    s.back()

    s.label('missing in the hall')
    s.when(rig.CHAIR_OUT, 'chair stands')
    s.when(rig.IN_TOW, 'has the chair')
    s.say("KEFKA: My chair, both cables, and the flask marked Runic!")
    s.back()
    s.label('has the chair')
    s.say("KEFKA: It goes in the middle, between the big tubes. Right where it used to be!")
    s.back()


def runic(s):
    """The clock stands still for this."""
    s.label('runic')
    s.do(STOP_TIMER, 0, MENU_LEADS_TO)
    s.to(NOTHING)
    s.below = True
    s.move(LEADER, face(LEFT), rest(5), pose(0x10), rest(5), face(RIGHT), rest(5), pose(0x10), rest(5), face(UP))
    s.do(SOUND, 0x15)
    s.quarters(2)
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Runic… It swallows any spell that's cast!")
    s.quarters(2)
    s.say("KEFKA: You wasted it, Celes! I know what it's REALLY for!")
    rig.runs_into_him(s, (rig.FROM_LEFT,), rig.WHITE)
    s.quarters(4)
    s.say("KEFKA: Brrr! It's COLD!")
    s.move(LEADER, face(LEFT), rest(10))
    s.say("KEFKA: It takes one spell, and then it stops…")
    s.move(LEADER, face(RIGHT), rest(8), face(LEFT), rest(8))
    s.say("KEFKA: But what if it DIDN'T stop…?")
    s.quarters(4)
    s.move(LEADER, face(LEFT), pose(0x10), rest(4), face(RIGHT), pose(0x10), rest(4), face(UP), rest(4))
    s.do(SOUND, 0x15)
    s.say('Kefka reverses the leads.')
    s.flag(rig.BACKWARD)
    s.flag(rig.DARK)
    rig.runs_into_him(s, rig.FROM_BOTH, rig.PURPLE, 3, backward=True)
    s.quarters(3)
    s.do(SOUND, 0x15)
    s.quarters(3)
    s.move(LEADER, pose(SHOCKED), rest(10), pose(KNEELS), rest(16))
    s.say("KEFKA: It…won't…STOP!")
    rig.runs_into_him(s, rig.FROM_BOTH, rig.WHITE, 2, backward=True)
    s.flag(rig.BACKWARD, False)
    s.flag(rig.RUNIC, False)
    s.quarters(8)
    s.do(SOUND, 0x8D)
    s.say('Something hard rattles inside the flask.')
    s.move(LEADER, face(LEFT), rest(10), pose(KNEELS), rest(8), face(DOWN), rest(8))
    s.say("KEFKA: Magicite…! But it's no bigger than a speck.")
    s.move(LEADER, face(UP), rest(12), face(LEFT), rest(8))
    s.say("KEFKA: I tore out every last drop of magic…and it turned to stone!")
    s.move(LEADER, face(DOWN), rest(16))
    s.say("KEFKA: Hee, hee, hee…\nNow for a REAL Esper!")
    s.quarters(4)
    s.below = False
    fade_out(s)
    flags(s, off=(LURED, CAUGHT, TOLD, LIFT_TAKEN, WORKMAN_GONE, *rig.FLAGS))
    back_in_time(s)


def back_in_time(s):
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
    fade_out(s)
