"""kefka_room.py: how Kefka comes by the poison: the captive Esper behind his desk, and the cells below it, where he tries what
it has taught him.

He takes one spell after the other from the Esper. For each the soldiers bring somebody down to the cells, behind the second
door of his room, where nobody else in the palace hears it; the battles are in kefka_trials.py. In between he has to go
back to the captive. The soldiers say what they think of it only while he is upstairs.
"""
import struct

from . import kefka_trials as trials
from .event_writer import DOWN, LEADER, LEFT, RIGHT, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, BOWS, BOWS_AWAY, IS_OF_NARSHE, IS_RETURNER, IS_SOLDIER, KNEELS, LAUGHS,
                           PALACE, SHOCKED, SOUND, arrive, fade_in, fade_out, play_on)

# flags: what he has learnt, and which battles are behind him
LEARNT, WON = (0x3B, 0x3C, 0x3D), (0x3E, 0x3F, 0x40)

IS_CAPTIVE = (0x4B, 3)
CAPTIVE, JAILER_LEFT, JAILER_RIGHT, PRISONER_1, PRISONER_2 = PEOPLE_HERE = range(0x1A, 0x1F)
JAILERS, PRISONERS = (JAILER_LEFT, JAILER_RIGHT), (PRISONER_1, PRISONER_2)
PEOPLE = (
    (99, 23, IS_CAPTIVE, DOWN, 'the captive'),
    (79, 57, IS_SOLDIER, RIGHT, 'jailer'), (83, 57, IS_SOLDIER, LEFT, 'jailer'),
    (80, 57, IS_RETURNER, DOWN, 'jailer'), (82, 57, IS_RETURNER, DOWN, 'jailer'),
)
# Float in the tank and keep facing out.
CAPTIVE_LOOK = (0, 0, 2, 1, 0, 0, 0, 1)
SQUARES = ((120, 13, 'behind the desk'), (99, 28, 'leave study'),
           (115, 22, 'down to the cells'), (81, 60, 'up to his room'), (120, 23, 'into the palace'))

DARK_CELLS = (80, 47, 3, 6), (85, 47, 3, 6)     # what is in them is heard, and not seen
DARK_TILE_AT = 83, 50                   # where the map has one
SHAKES, STANDS_STILL, CRASH, LEARNS = 0xF6, 0x00, 0xBB, 0x8D
HOLDS_OUT = 0x55, 0xE0                  # a flash
CELLS_GROUND = 20
SPELLS_ROW = 1                          # Kefka's: BattleSpellsOf (src/battle/spell_menu_list.c)


def shakes(s, quarters=2):
    s.do(SOUND, CRASH, 0x58, SHAKES)
    s.quarters(quarters)
    s.do(0x58, STANDS_STILL)


def teach(s, spell):
    s.do(0xA3, SPELLS_ROW, spell)


def makes_kefka_a_fighter(s, who):
    s.do(0xA4, who, trials.KEFKA_LEVEL)
    teach(s, trials.FIRE)
    teach(s, trials.CURE)
    for item, count in ((trials.POTION, 5), (trials.TINCTURE, 3)):
        for _ in range(count):
            s.do(0x80, item)


def opens(s, dark_tile):
    """Who is where, whenever the palace is entered."""
    # The walls, furniture collisions and aisle. study.c draws the interior
    # from (96, 20) to (102, 27), with the chair one step south of the desk.
    s.do(0x73, 95, 19, 9, 10, bytes.fromhex("""
        23 41 41 41 41 41 41 41 24
        32 51 31 51 51 51 31 51 30
        32 80 65 61 80 61 65 80 30
        32 71 75 2b 2e 2d 75 71 30
        32 45 63 3b 3c 3d 63 45 30
        32 32 45 98 99 9a 45 30 30
        32 32 63 98 99 9a 63 30 30
        32 32 63 98 99 9a 63 30 30
        32 63 45 a8 99 aa 45 63 30
        33 3e 3e 3e 99 3e 3e 3e 34
    """))
    for x, y, columns, rows in DARK_CELLS:
        s.do(0x73, x, y, columns, rows, bytes((dark_tile,)) * (columns * rows))
    s.do(0x78, JAILER_LEFT, 0x78, JAILER_RIGHT)
    s.when(LEARNT[0], 'no prisoners', False)
    s.when(WON[0], 'no prisoners')
    s.go('cells are ready')
    s.label('no prisoners')
    s.do(0x42, PRISONER_1, 0x42, PRISONER_2)
    s.label('cells are ready')


# ---- his room ----

def room(s):
    s.label('room begins')
    arrive(s, PALACE, 120, 14, UP)
    fade_in(s)
    s.quarters(3)
    s.say('KEFKA: My, my! Just look at the junk Cid throws away!')
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(6), face(UP))
    s.say('KEFKA: Now, which book was it…?')
    s.move(LEADER, speed(2), walk(UP, 1))
    s.label('behind the desk')
    s.move(LEADER, face(UP), rest(4))
    s.do(SOUND, CRASH)
    fade_out(s)
    arrive(s, PALACE, 99, 27, UP)
    fade_in(s)
    s.move(LEADER, speed(1), walk(UP, 3), rest(6))
    s.when(LEARNT[0], 'the captive')
    s.say("A page torn from Cid's journal…\fRepeated infusions are extremely dangerous. Further experiments on human subjects are forbidden.")
    s.say("Scrawled across the bottom…\nNONSENSE!")
    s.move(LEADER, face(LEFT), rest(5), face(UP))
    s.say("KEFKA: A pump here, a tube there… Cid'll never miss them.")
    s.say("ESPER: Take me back…")
    s.say("KEFKA: And ruin my experiment? I've only just got you hooked up!")
    s.go('the captive')

    s.label('leave study')
    fade_out(s)
    arrive(s, PALACE, 120, 14, DOWN)
    fade_in(s)
    play_on(s)

    s.label('the captive')
    s.when(LEARNT[0], 'learns bolt', False)
    s.when(WON[0], 'bolt not tried', False)
    s.when(LEARNT[1], 'learns poison', False)
    s.when(WON[1], 'poison not tried', False)
    s.when(LEARNT[2], 'learns bio', False)
    s.label('bio not tried')
    s.say('KEFKA: Now for that beast!')
    s.back()
    s.label('bolt not tried')
    s.say('KEFKA: Let\'s see what Bolt does to those two downstairs!')
    s.back()
    s.label('poison not tried')
    s.say('KEFKA: Poison…\nLet\'s go see what it does!')
    s.back()

    s.label('learns bolt')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: All right, let\'s see what comes out of this tube!')
    learns(s, 0, 'Bolt', trials.BOLT)
    s.say('KEFKA: Bolt!?\n…Wait till I get downstairs!')
    s.go('soldiers bring returners')

    s.label('learns poison')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: All that racket!\nHaven\'t you got anything a little quieter?')
    s.say("ESPER: …Please…")
    learns(s, 1, 'Poison', trials.POISON)
    s.say('KEFKA: Poison…\nNo flames. No noise.\nAnd they\'d never know who did it!')
    s.go('soldiers bring the captain')

    s.label('learns bio')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: Oh, come now. That last one took forever!')
    s.say("The Esper scarcely stirs.")
    learns(s, 2, 'Bio', trials.BIO)
    s.move(LEADER, face(DOWN), LAUGHS * 3)
    s.say('KEFKA: Bio! Hee, hee…\nNothing could live through THIS!')
    s.do(SOUND, CRASH)
    s.say("The pump sputters to a stop.")
    s.say("KEFKA: Out of gas already? Oh, well… Plenty more where YOU came from!")
    s.go('soldiers bring the abominable')

    s.label('into the palace')
    s.when(WON[2], 'palace begins')
    s.say('KEFKA: Not yet!\nI\'m not through down there.')
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('down to the cells')
    for n, after_it in ((2, 'no use for the cells'), (1, 'needs the captive'), (0, 'needs the captive')):
        s.when(WON[n], after_it)
        s.when(LEARNT[n], 'fight %d' % n)
    s.label('needs the captive')
    s.say('KEFKA: First, a peek behind the desk…')
    s.label('steps back')
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()
    s.label('no use for the cells')
    s.say('KEFKA: There\'s nothing left alive down there.')
    s.go('steps back')

    s.label('up to his room')
    fade_out(s)
    arrive(s, PALACE, 115, 21, UP)
    fade_in(s)
    play_on(s)


def learns(s, number, name, spell):
    # The flags cue the pistons, feed lines and contacts in study.c. Return the captive
    # and the leader to their places before handing back control.
    pump = 0x41 + number
    s.move(LEADER, speed(1), walk(DOWN, 1), face(UP), rest(4))
    s.flag(pump)
    s.move(LEADER, pose(BOWS_AWAY), rest(12))
    s.do(SOUND, 0x50)
    s.frames(36)
    if number == 0:
        s.do(SOUND, CRASH, 0x58, SHAKES)
        s.move(LEADER, pose(SHOCKED), rest(5))
        s.do(0x58, STANDS_STILL)
        s.move(LEADER, speed(3), walk(DOWN, 1), face(UP), rest(9))
    elif number == 1:
        s.move(LEADER, face(LEFT), rest(4), face(RIGHT), rest(4), pose(KNEELS), rest(11))
    else:
        s.move(LEADER, face(UP), rest(5), LAUGHS * 5, face(UP), rest(4))
        shakes(s, 1)
    s.do(SOUND, LEARNS, *HOLDS_OUT)
    s.move(LEADER, pose(SHOCKED) if number != 2 else face(UP), rest(10), face(UP), rest(6))
    s.move(LEADER, speed(2), walk(UP, 2 if number == 0 else 1), rest(6))
    s.flag(pump, False)
    teach(s, spell)
    s.flag(LEARNT[number])
    s.say('KEFKA learned %s!' % name)


# ---- the soldiers, while he is upstairs ----

def meanwhile(s, name):
    """The cells, without him."""
    s.label(name)
    fade_out(s)
    s.quarters(2)
    s.map(PALACE, 81, 58, UP)
    s.do(0x42, LEADER)


def captain_stands(s):
    """One of Narshe in the place of the Returners, while nothing is to be seen."""
    s.do(0x37, PRISONER_1, IS_OF_NARSHE[0], 0x43, PRISONER_1, IS_OF_NARSHE[1], 0x41, PRISONER_1)
    s.move(PRISONER_1, speed(4), walk(RIGHT, 1), face(DOWN))


def back_upstairs(s):
    fade_out(s)
    s.do(0x58, STANDS_STILL)
    s.quarters(2)
    arrive(s, PALACE, 120, 14, DOWN)
    fade_in(s)
    play_on(s)


def soldiers(s):
    s.below = True                      # the window, for they stand high on the screen
    meanwhile(s, 'soldiers bring returners')
    fade_in(s)
    s.quarters(3)
    s.say('SOLDIER: Two Returners. We caught them near South Figaro.')
    s.move(JAILER_LEFT, face(DOWN), rest(4))
    s.say('SOLDIER: And now Kefka wants to try out his magic on them…')
    s.say('SOLDIER: You mean…right here?')
    s.move(JAILER_LEFT, face(RIGHT), rest(3))
    s.say('SOLDIER: Want me to ask him to do it someplace else?')
    s.move(JAILER_RIGHT, pose(BOWS), rest(12))
    s.say('SOLDIER: ………\nNo.')
    back_upstairs(s)

    meanwhile(s, 'soldiers bring the captain')
    captain_stands(s)
    fade_in(s)
    s.quarters(3)
    s.say('SOLDIER: The captain of the Narshe guards…')
    s.move(JAILER_RIGHT, face(DOWN), rest(4))
    s.say('SOLDIER: We\'re not even at war with Narshe!')
    s.quarters(3)
    s.move(JAILER_RIGHT, face(DOWN), rest(6))
    s.say('SOLDIER: …You get any sleep last night?')
    s.say('SOLDIER: No.')
    s.move(JAILER_RIGHT, pose(BOWS), rest(10))
    s.say('SOLDIER: Me neither.')
    back_upstairs(s)

    meanwhile(s, 'soldiers bring the abominable')
    fade_in(s)
    s.quarters(2)
    shakes(s, 3)
    s.say('SOLDIER: It took twenty men to get that thing in here. Six of them won\'t be coming back.')
    s.move(JAILER_LEFT, face(DOWN), rest(6))
    s.say('SOLDIER: I\'m telling Leo.')
    s.say('SOLDIER: Leo\'s at Doma.\nKefka\'s right upstairs.')
    s.move(JAILER_LEFT, pose(BOWS), rest(14))
    s.say('SOLDIER: ………')
    s.say('SOLDIER: …Hand me the key.')
    back_upstairs(s)
    s.below = False


# ---- the cells ----

def fight(s, battle):
    s.do(0x69, 0, CELLS_GROUND, struct.pack('<H', battle))
    s.call(AFTER_A_BATTLE)
    s.do(0x8B, LEADER, 0x7F, 0x8C, LEADER, 0x7F, 0x88, LEADER, 0, 0)       # whole again


def comes_down(s, number):
    s.label('fight %d' % number)
    fade_out(s)
    arrive(s, PALACE, 81, 59, UP)
    if number == 1:
        captain_stands(s)
    fade_in(s)
    s.move(JAILER_LEFT, pose(BOWS), rest(4), face(DOWN), wait=False)
    s.move(JAILER_RIGHT, pose(BOWS), rest(4), face(DOWN), wait=False)


def cells(s):
    s.below = True
    s.label('jailer')
    s.say('SOLDIER: ……Sir.')
    s.back()

    comes_down(s, 0)
    s.say('SOLDIER: S…Sir Kefka!\nThe prisoners, Sir.')
    s.move(PRISONER_1, rest(4))
    s.say('RETURNER: We won\'t tell you anything!')
    s.say('KEFKA: Who asked you?')
    s.move(LEADER, face(LEFT), rest(3))
    s.say('KEFKA: You there!\nGive them back their weapons!')
    s.move(JAILER_LEFT, pose(SHOCKED), rest(4), face(DOWN))
    s.say('SOLDIER: Sir!? But they\'ll…')
    s.move(LEADER, face(UP), rest(2))
    s.say('KEFKA: I want to see if it works on somebody who fights back!')
    s.move(JAILER_LEFT, speed(2), walk(LEFT, 3), face(RIGHT), wait=False)
    s.move(JAILER_RIGHT, speed(2), walk(RIGHT, 3), face(LEFT))
    fight(s, trials.WITH_RETURNERS)
    s.flag(WON[0])
    s.do(0x42, PRISONER_1, 0x42, PRISONER_2)
    fade_in(s)
    s.quarters(3)
    s.say('KEFKA: Well, well!\nDidn\'t even singe my cuffs!')
    s.move(JAILER_RIGHT, pose(BOWS), rest(8), face(LEFT))
    s.say('SOLDIER: Sir…\nWhat do we tell the Emperor?')
    s.move(LEADER, face(RIGHT), rest(2))
    s.say('KEFKA: Tell him? Why, you can give him a demonstration!')
    s.say('KEFKA: …Or would you rather fetch me someone else?')
    play_on(s)

    comes_down(s, 1)
    s.say('SOLDIER: The captain from Narshe, Sir.')
    s.say('CAPTAIN: We\'re neutral! You have no right to hold me here!')
    s.say('KEFKA: Neutral? Good!\nThen nobody\'s going to come looking for you!')
    s.move(JAILER_RIGHT, pose(SHOCKED), rest(4), face(LEFT))
    s.say('SOLDIER: Sir, he hasn\'t done anything…')
    s.say('KEFKA: Give him his weapon!')
    s.move(JAILER_LEFT, speed(2), walk(LEFT, 3), face(RIGHT), wait=False)
    s.move(JAILER_RIGHT, speed(2), walk(RIGHT, 3), face(LEFT))
    fight(s, trials.WITH_CAPTAIN)
    s.flag(WON[1])
    s.do(0x42, PRISONER_1)
    fade_in(s)
    s.quarters(3)
    s.say('KEFKA: Look at him twitch!')
    s.quarters(3)
    s.move(LEADER, face(LEFT), rest(3))
    s.say('KEFKA: Tsk, tsk. I haven\'t got all day.')
    s.move(JAILER_LEFT, pose(BOWS), rest(8), face(RIGHT))
    s.say('SOLDIER: Sir, please…\nHaven\'t you done enough?')
    s.say('KEFKA: Bring me that big hairy thing you keep locked up!')
    s.say('SOLDIER: …Y…yes, Sir.')
    play_on(s)

    comes_down(s, 2)
    shakes(s, 3)
    s.say('SOLDIER: It\'s in there, Sir.\nThe men call it the Abominable…')
    s.say('KEFKA: Who cares what they call it?\nOpen up!')
    s.move(JAILER_LEFT, speed(3), walk(LEFT, 3), face(RIGHT), wait=False)
    s.move(JAILER_RIGHT, speed(3), walk(LEFT, 5), face(RIGHT))
    s.move(LEADER, speed(2), walk(RIGHT, 3), walk(UP, 1), rest(2))
    shakes(s)
    fight(s, trials.WITH_ABOMINABLE)
    s.flag(WON[2])
    fade_in(s)
    s.quarters(4)
    s.say('KEFKA: Somebody ought to make a rug out of him!')
    s.move(LEADER, LAUGHS * 4, face(LEFT), rest(4))
    s.say('KEFKA: A drop or two of this in the water supply…')
    s.move(LEADER, face(DOWN), rest(10))
    s.quarters(3)
    s.say('KEFKA: …Say! Doesn\'t that river run right through Doma?')
    s.say('KEFKA: Send a case of empty vials to Doma! I\'ll bring the flavoring!')
    s.move(JAILER_RIGHT, pose(SHOCKED), rest(5), face(RIGHT))
    s.say('SOLDIER: But, Sir…\nGeneral Leo\'s in command there. He would never allow it!')
    s.move(LEADER, face(LEFT), rest(4))
    s.say('KEFKA: General Leo… The poor man\'s due for a vacation!')
    s.move(LEADER, face(UP), rest(10))
    s.quarters(3)
    s.say('KEFKA: I think I\'ll pay His Majesty a little visit.')
    fade_out(s)
    s.quarters(4)
    s.go('palace begins')
    s.below = False


def thoughts(s):
    """What he thinks of while the trials are not over."""
    for n, after_it in ((2, 'thinks of the throne'), (1, 'thinks of the captive'), (0, 'thinks of the captive')):
        s.when(WON[n], after_it)
        s.when(LEARNT[n], 'thinks of the cells')
    s.label('thinks of the captive')
    s.say('KEFKA: Back to my desk… I hate to keep a guest waiting!')
    s.back()
    s.label('thinks of the cells')
    s.say('KEFKA: The cells… Left-hand door. I really must get a sign.')
    s.back()
    s.label('thinks of the throne')
