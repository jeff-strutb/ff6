"""kefka_ruse.py: the fourth chapter's second part: the prison is a ruse of the Emperor's.

While the heroes have four minutes to talk to the soldiers before dinner is served, as in the original, Kefka has the
same four to get to the hall where Celes was infused, put together what is left of the old rig, and be back behind his
bars. Most of the soldiers would give him away; a few would rather go on fighting. When the time is up he begins again
in the cell. What lies about in the hall is drawn by src/field/infusion.c.
"""
import struct

from . import kefka_infusion as rig, story_choice
from .event_writer import (CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, over_again, pose, rest, speed, walk)
from .kefka_common import (BOWS, DISMANTLED, IS_SOLDIER, KNEELS, LAUGHS, NOTHING, PRISON, SHOCKED, SOUND, arrive,
                           fade_in, fade_out, play_on)
from .kefka_gate import CHAPTER_FLAGS, KNOWN, flags, kefka_leads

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
    *((x, y, 'left coil') for x in (4, 5) for y in (12, 13)), (8, 18, 'right coil'),
    (15, 19, 'glass 1'), (16, 19, 'glass 2'), (17, 19, 'glass 3'), *((x, 24, 'not yet back') for x in (9, 10, 11)),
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
    s.say("GUARD: They're gone, sir.")
    s.move(LEADER, pose(KNEELS), rest(6), face(DOWN))
    s.say("KEFKA: FINALLY! Do you have any idea how tiring it is to be THIS upset?")
    s.say("GUARD: “How DARE they” was very good, sir. They'll be sure to tell the others you're locked up.")
    s.say("KEFKA: The Emperor's idea was “look sorry”. SORRY! Me!")
    s.say("GUARD: He's got them running around making friends with the soldiers, sir. Dinner's in four minutes.\f"
          "GUARD: He's going to ask them what he should do with you. You have to be in there when he does.")
    s.say("KEFKA: Four minutes…")
    s.move(LEADER, face(UP), rest(12))
    s.say("KEFKA: I hit those Espers with EVERYTHING. They got up and flew off! With all that lovely power still inside!")
    s.move(LEADER, face(DOWN), rest(5))
    s.say("KEFKA: I don't need to hit them harder. I need to get it OUT of them. Every drop. All at ONCE!")
    s.quarters(3)
    s.say("KEFKA: Celes. Her sword just swallows magic up. That came out of a tube, didn't it?")
    s.say("GUARD: Runic, sir? They gave it to her in the Research Facility, when she was little. "
          "But they're taking the whole place apart!")
    s.say("KEFKA: Not MY chair, they're not!")
    s.move(JAILER, pose(BOWS), rest(4), face(UP))
    s.say("GUARD: The service lift still runs, sir. Through the front hall, up the west stairs, top door.\f"
          "GUARD: Only, don't let the men see you. Most of them hate you.")
    s.say("KEFKA: MOST of them?")
    s.say("GUARD: A few of us would rather keep fighting. You'll know us, sir. We're the ones who don't scream.")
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
    s.say("GUARD: They've gone, sir. Dinner's in four minutes.")
    s.say("KEFKA: This time I'll RUN!")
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
    s.say("GUARD: Front hall, sir, up the west stairs, top door. That's LEFT, sir.")
    s.say("KEFKA: I KNOW where west is!")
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
    s.say("KEFKA: And have the whole town throwing things? No, thank you!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('ally')
    s.move(ALLY, pose(BOWS), rest(4))
    s.say("SOLDIER: Sir Kefka! They want us to hang up our weapons. I LIKE my weapon!")
    s.say("SOLDIER: What can I do, sir?")
    s.say("KEFKA: There's a man in the front hall with a big mouth. Get him out of my way!")
    s.say("SOLDIER: I'll tell him they're handing out medals, sir!")
    s.flag(LURED)
    s.watch_ends(FRONT)
    s.do(0x42, FRONT, 0x78, ALLY)
    s.move(ALLY, speed(3), walk(LEFT, 3), walk(DOWN, 6), HIDE)
    s.say("VOICE: MEDALS? Where!?")
    s.move(LEADER, face(LEFT), rest(6), face(DOWN))
    s.say("KEFKA: …Nobody ever offers ME one.")
    play_on(s)

    s.label('seen by a soldier')
    s.move(LEADER, pose(SHOCKED), rest(5))
    known = s.own_label()
    s.when(CAUGHT, known)
    s.say("SOLDIER: KEFKA!? He's out! He poisoned a whole castle, and he's OUT!!")
    s.go('taken back')
    s.label(known)
    s.say("SOLDIER: It's Kefka! AGAIN!!")
    s.go('taken back')

    s.label('seen by locke')
    s.move(LEADER, pose(SHOCKED), rest(5))
    s.say("LOCKE: Hey! Isn't that…")
    s.say("KEFKA: No!")

    s.label('taken back')
    fade_out(s)
    s.do(SOUND, 0x5F)
    s.quarters(3)
    arrive(s, PRISON, *CELL, DOWN)
    fade_in(s)
    s.when(CAUGHT, 'quietly')
    s.flag(CAUGHT)
    s.say("GUARD: I told them I'd lost the key, sir. They told me to find it.")
    s.say("KEFKA: Well? FIND it!")
    s.label('quietly')
    s.do(SOUND, 0x15)
    play_on(s)

    s.label('liftman')
    s.when(TOLD, 'liftman waits')
    s.flag(TOLD)
    s.say("SOLDIER: Research Facility, sir? There's hardly anything left down there.")
    s.say("KEFKA: There had better be a CHAIR left!")
    s.label('liftman waits')
    s.say("SOLDIER: I'll hold the lift for you, sir.")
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
    s.do(0x60, 0x0E, 0x0C)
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
    s.say("WORKMAN: …You're… Aren't you supposed to be in…?")
    s.say("KEFKA: Jail? Yes! Where IS it?")
    s.say("WORKMAN: The jail?")
    s.say("KEFKA: The CHAIR!!")
    s.say("WORKMAN: Up at the east end, under a sheet!\fWORKMAN: Its cables are lying around somewhere, "
          "and we're stacking the glasses in the corner!")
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
    s.say("Something tall stands under a sheet…")
    s.do(SOUND, 0xBA)
    s.flag(rig.IN_TOW)
    s.say("KEFKA: There you are! Did they put you in the CORNER?")
    s.back()

    for label, flag in (('left coil', rig.LEFT_CABLE), ('right coil', rig.RIGHT_CABLE)):
        s.label(label)
        s.when(flag, NOTHING)
        s.flag(flag)
        s.do(SOUND, 0xBA)
        s.say("Found one of the chair's cables!")
        s.back()

    s.label('glass 1')
    s.when(rig.GLASS, NOTHING)
    s.say("A glass with a paper label…\nSUBJECT No. 1\nEMPTY")
    s.say("KEFKA: That one's me. …They KEPT it.")
    s.back()
    s.label('glass 2')
    s.when(rig.GLASS, NOTHING)
    s.say("A glass with a paper label…\nGENERAL LEO\nREFUSED")
    s.say("KEFKA: Scared of a little needle!")
    s.back()
    s.label('glass 3')
    s.when(rig.GLASS, NOTHING)
    s.say("A glass with a paper label…\nCELES CHERE\nRUNIC")
    s.say("There's something in it. It's warm, and it's still moving.")
    s.flag(rig.GLASS)
    s.do(SOUND, 0xBA)
    s.say("KEFKA: They take it out of a little girl, and then they put it on a SHELF!")
    s.back()

    s.label('not yet back')
    s.say("KEFKA: Back up there with NOTHING? I didn't miss dinner for that!")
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
    s.when(rig.GLASS, 'runic')
    s.say("KEFKA: All dressed up, and nothing to plug in! Where's that glass?")
    s.back()
    s.label('left is there')
    s.when(rig.RIGHT_CABLE, 'one cable missing')
    s.say("KEFKA: It had cables. TWO of them!")
    s.back()
    s.label('right is there')
    s.label('one cable missing')
    s.say("KEFKA: One cable. It needs TWO!")
    s.back()

    s.label('missing in the hall')
    s.when(rig.CHAIR_OUT, 'chair stands')
    s.when(rig.IN_TOW, 'has the chair')
    s.say("KEFKA: My chair, its two cables, and whatever they drew out of Celes!")
    s.back()
    s.label('has the chair')
    s.say("KEFKA: It goes in the middle, between the big tubes. Where it's ALWAYS been!")
    s.back()


def runic(s):
    """The clock stands still for this."""
    s.label('runic')
    s.do(STOP_TIMER, 0, MENU_LEADS_TO)
    s.to(NOTHING)
    s.below = True
    s.move(LEADER, face(LEFT), rest(5), pose(0x10), rest(5), face(RIGHT), rest(5), pose(0x10), rest(5), face(UP))
    s.do(SOUND, 0x15)
    s.say("Both cables are in. The glass fits as if it had never been taken out.")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Runic! She holds up her sword and swallows ONE little spell. And then she lets it GO! What a waste!")
    s.quarters(2)
    s.say("KEFKA: Well, Celes? What does it feel like?")
    rig.runs_into_him(s, (rig.FROM_LEFT,), rig.WHITE)
    s.quarters(4)
    s.say("KEFKA: …Cold.")
    s.move(LEADER, face(LEFT), rest(10))
    s.say("KEFKA: It opens up… it takes a sip… and it shuts again. So POLITE!")
    s.move(LEADER, face(RIGHT), rest(8), face(LEFT), rest(8))
    s.say("KEFKA: What if it couldn't shut?")
    s.quarters(4)
    s.move(LEADER, face(LEFT), pose(0x10), rest(4), face(RIGHT), pose(0x10), rest(4), face(UP), rest(4))
    s.do(SOUND, 0x15)
    s.say("Kefka swaps the two cables around.")
    s.flag(rig.BACKWARD)
    s.flag(rig.DARK)
    rig.runs_into_him(s, rig.FROM_BOTH, rig.PURPLE, 3)
    s.quarters(3)
    s.do(SOUND, 0x15)
    s.say("The last lights in the hall go out. The current isn't running into the chair any more.\f"
          "It's running out of everything ELSE.")
    s.move(LEADER, pose(SHOCKED), rest(10), pose(KNEELS), rest(16))
    s.say("KEFKA: It…won't…STOP!")
    rig.runs_into_him(s, rig.FROM_BOTH, rig.WHITE, 2)
    s.flag(rig.BACKWARD, False)
    s.flag(rig.GLASS, False)
    s.quarters(8)
    s.do(SOUND, 0x8D)
    s.say("Something small and hard falls out of the tube on the left, and rolls across the floor.")
    s.move(LEADER, face(LEFT), rest(10), pose(KNEELS), rest(8), face(DOWN), rest(8))
    s.say("KEFKA: Magicite? There was one little breath of Esper left in there…")
    s.quarters(3)
    s.say("KEFKA: …and I pulled it out. In ONE go! And left the pit!")
    s.quarters(4)
    s.say("KEFKA: No tubes. No waiting. No PROFESSOR.")
    s.move(LEADER, LAUGHS * 3, face(DOWN), rest(6))
    s.say("KEFKA: I'll call it Cinur! That's Runic backwards!")
    s.quarters(4)
    s.say("KEFKA: …No, I won't.")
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
    s.say("GUARD: They're sitting down now, sir! Any moment he'll ask them about you!")
    s.say("KEFKA: How do I look?")
    s.move(JAILER, rest(8))
    s.say("GUARD: …Worse, sir.")
    s.say("KEFKA: Wonderful!")
    s.say("GUARD: And if they tell him to let you rot in here?")
    s.say("KEFKA: Then he'll nod, and he'll wipe his eyes. And after dessert he'll send me out to find some Espers!")
    s.move(JAILER, speed(2), walk(DOWN, 5), walk(RIGHT, 5), face(UP))
    s.move(LEADER, face(UP), rest(10), face(DOWN), rest(10))
    s.say("KEFKA: Grrr! How DARE they…")
    s.quarters(3)
    s.say("KEFKA: …Too much?")
    s.say("GUARD: A little, sir.")
    s.quarters(3)
    fade_out(s)
