"""kefka_room.py: how Kefka comes by the poison: the magicite in his room, and the cells below it, where he tries what
it has taught him.

The stone gives him one spell after the other. For each the soldiers bring somebody down to the cells, behind the second
door of his room, where nobody else in the palace hears it; the battles are in kefka_trials.py. In between he has to go
back to the stone. The soldiers say what they think of it only while he is upstairs.
"""
import struct

from . import kefka_trials as trials
from .event_writer import DOWN, LEADER, LEFT, RIGHT, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, BOWS, IS_MAGICITE, IS_OF_NARSHE, IS_RETURNER, IS_SOLDIER, KNEELS, LAUGHS,
                           PALACE, SHOCKED, SOUND, arrive, fade_in, fade_out, play_on)

# flags: what he has learnt, and which battles are behind him
LEARNT, WON = (0x3B, 0x3C, 0x3D), (0x3E, 0x3F, 0x40)

MAGICITE, JAILER_LEFT, JAILER_RIGHT, PRISONER_1, PRISONER_2 = PEOPLE_HERE = range(0x1A, 0x1F)
JAILERS, PRISONERS = (JAILER_LEFT, JAILER_RIGHT), (PRISONER_1, PRISONER_2)
PEOPLE = (
    (120, 12, IS_MAGICITE, DOWN, 'the stone'),
    (79, 57, IS_SOLDIER, RIGHT, 'jailer'), (83, 57, IS_SOLDIER, LEFT, 'jailer'),
    (80, 57, IS_RETURNER, DOWN, 'jailer'), (82, 57, IS_RETURNER, DOWN, 'jailer'),
)
SQUARES = ((115, 22, 'down to the cells'), (81, 60, 'up to his room'), (120, 23, 'into the palace'))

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
    for item, count in ((trials.POTION, 5), (trials.TINCTURE, 3)):
        for _ in range(count):
            s.do(0x80, item)


def opens(s, dark_tile):
    """Who is where, whenever the palace is entered."""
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
    s.say('KEFKA: An Esper died at the research facility.\nThis stone was all it left behind.')
    s.say('KEFKA: Cid wanted to throw it out! The fool! There\'s magic in it… I can FEEL it!')
    s.move(LEADER, face(DOWN), rest(6))
    s.say('KEFKA: Nobody knows I have it.\nNot even the Emperor!')
    s.move(LEADER, face(UP))
    play_on(s)

    s.label('the stone')
    s.when(LEARNT[0], 'learns fire', False)
    s.when(WON[0], 'fire not tried', False)
    s.when(LEARNT[1], 'learns poison', False)
    s.when(WON[1], 'poison not tried', False)
    s.when(LEARNT[2], 'learns bio', False)
    s.label('bio not tried')
    s.say('KEFKA: Now for that beast!')
    s.back()
    s.label('fire not tried')
    s.say('KEFKA: They\'re waiting for me down in the cells. Time to see how they BURN!')
    s.back()
    s.label('poison not tried')
    s.say('KEFKA: Poison…\nLet\'s go see what it does!')
    s.back()

    s.label('learns fire')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: Come on… Show me!')
    learns(s, 0, 'Fire', trials.FIRE)
    s.say('KEFKA: Fire!\n……Now I need somebody to try it on.')
    s.go('soldiers bring returners')

    s.label('learns poison')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: Fire\'s too quick.\nWhat else do you know?')
    learns(s, 1, 'Poison', trials.POISON)
    s.say('KEFKA: Poison…\nNo flames. No noise.\nAnd they\'d never know who did it!')
    s.go('soldiers bring the captain')

    s.label('learns bio')
    s.move(LEADER, face(UP), rest(6))
    s.say('KEFKA: More!\nGive me MORE!')
    learns(s, 2, 'Bio', trials.BIO)
    s.move(LEADER, face(DOWN), LAUGHS * 3)
    s.say('KEFKA: Bio! Hee, hee…\nNothing could live through THIS!')
    s.go('soldiers bring the abominable')

    s.label('into the palace')
    s.when(WON[2], 'palace begins')
    s.say('KEFKA: Not yet!\nI\'m not through down there.')
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('down to the cells')
    for n, after_it in ((2, 'no use for the cells'), (1, 'needs the stone'), (0, 'needs the stone')):
        s.when(WON[n], after_it)
        s.when(LEARNT[n], 'fight %d' % n)
    s.label('needs the stone')
    s.say('KEFKA: The stone first!\nIt has more to show me.')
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
    s.do(SOUND, LEARNS, *HOLDS_OUT)
    s.move(LEADER, pose(SHOCKED), rest(6), face(UP), rest(4))
    s.do(*HOLDS_OUT)
    s.quarters(2)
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
    arrive(s, PALACE, 120, 13, DOWN)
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
    s.say('SOLDIER: But they\'re prisoners! That\'s a crime!')
    s.move(JAILER_LEFT, face(RIGHT), rest(3))
    s.say('SOLDIER: You want to go up there and tell him?')
    s.move(JAILER_RIGHT, pose(BOWS), rest(12))
    s.say('SOLDIER: ………\nNo.')
    back_upstairs(s)

    meanwhile(s, 'soldiers bring the captain')
    captain_stands(s)
    fade_in(s)
    s.quarters(3)
    s.say('SOLDIER: He\'s the captain of the guards at Narshe. He was only protecting the mines!')
    s.move(JAILER_RIGHT, face(DOWN), rest(4))
    s.say('SOLDIER: We\'re not even at war with Narshe!')
    s.quarters(3)
    s.move(JAILER_RIGHT, face(DOWN), rest(6))
    s.say('SOLDIER: I can still hear those two Returners. We just stood there and watched!')
    s.say('SOLDIER: What could we do?\nYou saw what he did to them. He\'d do the same to us!')
    s.move(JAILER_RIGHT, pose(BOWS), rest(10))
    s.say('SOLDIER: That makes us as bad as he is.')
    back_upstairs(s)

    meanwhile(s, 'soldiers bring the abominable')
    fade_in(s)
    s.quarters(2)
    shakes(s, 3)
    s.say('SOLDIER: It took twenty men to get that thing in here. Six of them won\'t be coming back.')
    s.move(JAILER_LEFT, face(DOWN), rest(6))
    s.say('SOLDIER: I can\'t take this anymore! I\'m going to tell General Leo!')
    s.say('SOLDIER: Leo\'s at Doma.\nKefka\'s right upstairs.')
    s.move(JAILER_LEFT, pose(BOWS), rest(14))
    s.say('SOLDIER: ………')
    s.say('SOLDIER: I\'ve got a wife and kids. When he says open it, you open it.')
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
    s.say('KEFKA: Is that it?\nThey hardly had time to scream!')
    s.move(JAILER_RIGHT, pose(BOWS), rest(8), face(LEFT))
    s.say('SOLDIER: Sir…\nWhat do we tell the Emperor?')
    s.move(LEADER, face(RIGHT), rest(2))
    s.say('KEFKA: Nothing! One word about this to ANYONE, and you\'re next!')
    s.say('KEFKA: Now get me somebody tougher!')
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
    s.say('KEFKA: But it\'s too weak!\nI want something that kills anything. ANYTHING!')
    s.move(JAILER_LEFT, pose(BOWS), rest(8), face(RIGHT))
    s.say('SOLDIER: Sir, please…\nHaven\'t you done enough?')
    s.say('KEFKA: Enough? ENOUGH!?\nI need to test it on one of the most powerful beasts we\'ve captured!')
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
    s.say('KEFKA: It\'s dead!\nEven THAT thing is dead!')
    s.move(LEADER, LAUGHS * 4, face(LEFT), rest(4))
    s.say('KEFKA: Just think what this could do to people… A whole castle full of them!')
    s.move(LEADER, face(DOWN), rest(10))
    s.quarters(3)
    s.say('KEFKA: ……Doma!\nThere\'s a river that runs right through it. They all drink from it!')
    s.say('KEFKA: Fill some jars with my poison! Send them to the camp at Doma!')
    s.move(JAILER_RIGHT, pose(SHOCKED), rest(5), face(RIGHT))
    s.say('SOLDIER: But, Sir…\nGeneral Leo\'s in command there. He would never allow it!')
    s.move(LEADER, face(LEFT), rest(4))
    s.say('KEFKA: Leo! It\'s always LEO!')
    s.move(LEADER, face(UP), rest(10))
    s.quarters(3)
    s.say('KEFKA: Then Leo has to go. And the Emperor himself is going to call him home!')
    fade_out(s)
    s.quarters(4)
    s.go('palace begins')
    s.below = False


def thoughts(s):
    """What he thinks of while the trials are not over."""
    for n, after_it in ((2, 'thinks of the throne'), (1, 'thinks of the stone'), (0, 'thinks of the stone')):
        s.when(WON[n], after_it)
        s.when(LEARNT[n], 'thinks of the cells')
    s.label('thinks of the stone')
    s.say('KEFKA: The stone in my room… It hasn\'t shown me everything yet!')
    s.back()
    s.label('thinks of the cells')
    s.say('KEFKA: They\'re waiting for me in the cells. The door\'s in the corner of my room.')
    s.back()
    s.label('thinks of the throne')
