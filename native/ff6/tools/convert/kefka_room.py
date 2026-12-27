"""kefka_room.py: how Kefka comes by the poison: the captive Esper behind his desk, and the cells below it, where he tries what
it has taught him.

He takes one spell after the other from the Esper. For each the soldiers bring somebody down to the cells, behind the second
door of his room, where nobody else in the palace hears it; the battles are in kefka_trials.py. In between he has to go
back to the captive. The soldiers say what they think of it only while he is upstairs.
"""
import struct

from . import kefka_study as study, kefka_trials as trials
from .event_writer import DOWN, LEADER, LEFT, RIGHT, UP, face, pose, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, BOWS, DARK, FROM_LEFT, GENTLE, IS_OF_NARSHE, IS_KEFKA, IS_RETURNER,
                           IS_SOLDIER, KNEELS, LAUGHS, PALACE, SHOCKED, SOUND, STUDY, arrive, fade_in, fade_out, play_on)

# flags: what he has learnt, and which battles are behind him
LEARNT, WON = (0x3B, 0x3C, 0x3D), (0x3E, 0x3F, 0x40)

JAILER_LEFT, JAILER_RIGHT, PRISONER_1, PRISONER_2 = range(0x1A, 0x1E)
JAILERS, PRISONERS = (JAILER_LEFT, JAILER_RIGHT), (PRISONER_1, PRISONER_2)
PEOPLE = (
    (79, 57, IS_SOLDIER, RIGHT, 'jailer'), (83, 57, IS_SOLDIER, LEFT, 'jailer'),
    (80, 57, IS_RETURNER, DOWN, 'jailer'), (82, 57, IS_RETURNER, DOWN, 'jailer'),
)
SQUARES = ((120, 13, 'behind the desk'), (115, 22, 'down to the cells'), (81, 60, 'up to his room'), (120, 23, 'into the palace'))

DARK_CELLS = (80, 47, 3, 6), (85, 47, 3, 6)     # what is in them is heard, and not seen
DARK_TILE_AT = 83, 50                   # where the map has one
SHAKES, STANDS_STILL, CRASH, LEARNS = 0xF6, 0x00, 0xBB, 0x8D
# For each spell its colour, yellow, green and purple: the light in the Esper and in him, and the flash.
# The light is what is left when the other colours are taken away: 0x10 takes red, 0x08 green and 0x04 blue.
LIGHTS, FLASHES = (0x07, 0x17, 0x0B), (0x60, 0x40, 0xA0)
FLUIDS = (), (GENTLE,), (DARK,)          # what runs through the tube is gold, green and purple
REACHES = 0x17                          # both arms up, seen from behind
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
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: All this time at Doma, and what has Leo got to show for it? TENTS!")
    s.move(LEADER, speed(2), walk(LEFT, 2), rest(4))
    s.say("KEFKA: “No needless bloodshed,” he says! Where's the fun in THAT!?")
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: Such a soft heart! It'll be the death of him one of these days…")
    s.move(LEADER, LAUGHS * 2, face(DOWN), rest(6))
    s.say("KEFKA: With MY new powers, I'd have that castle so quiet you could hear a pin drop!")
    s.move(LEADER, speed(2), walk(RIGHT, 2), face(UP), rest(5))
    s.say("KEFKA: And I'm only getting started! It's amazing, the things Cid throws away…")
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(6), face(UP))
    s.say("KEFKA: The third book from the left… There!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.label('behind the desk')
    s.move(LEADER, face(UP), rest(4))
    s.do(SOUND, CRASH)
    fade_out(s)
    arrive(s, STUDY, *study.ENTERS_AT, UP)
    fade_in(s)
    s.below = True                      # the window, for the Esper is high on the screen
    s.move(LEADER, speed(1), walk(UP, study.ENTERS_AT[1] - study.STANDS_AT[1]), rest(6))
    study.look_up(s, 3)
    s.quarters(4)
    study.look_down(s, 2)
    s.when(LEARNT[0], 'the captive')
    s.say("A page torn from Cid's journal…\f"
          "I have put an end to the infusions. There will be no more subjects.\fI can still hear him laughing.")
    s.say("Scrawled across the bottom…\nSO CAN I!")
    s.move(LEADER, face(LEFT), rest(5), face(UP))
    s.say("KEFKA: A pump here, a tube there, the spare chair… Cid'll never miss them.")
    s.say("ESPER: Take me back…")
    s.say("KEFKA: Take you back!? After I went to all this trouble?")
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
    s.go('looks away')
    s.label('bolt not tried')
    s.say("KEFKA: Now, to try out my Bolt on those two downstairs!")
    s.go('looks away')
    s.label('poison not tried')
    s.say("KEFKA: Let's see how that captain likes my Poison!")
    s.label('looks away')
    study.look_down(s, 1)
    s.do(0x39)
    s.back()

    s.label('learns bolt')
    s.move(LEADER, face(UP), rest(6))
    s.say("KEFKA: Cid wrote it all down! Bolt, Poison, Bio… He really should lock up his notes!")
    s.say("KEFKA: And why ask HIM to do it? I've got two hands of my own!")
    s.say("KEFKA: Now, hold still! You won't feel a thing…")
    learns(s, 0, 'Bolt', trials.BOLT)
    s.say("KEFKA: Bolt! And I know just who to try it on!")
    s.go('soldiers bring returners')

    s.label('learns poison')
    s.move(LEADER, face(UP), rest(6))
    s.say("KEFKA: Bolt makes such a racket! This time, give me something QUIET!")
    s.say("ESPER: …Please…")
    learns(s, 1, 'Poison', trials.POISON)
    s.say("KEFKA: Poison! And nobody would ever know who did it!")
    s.go('soldiers bring the captain')

    s.label('learns bio')
    s.move(LEADER, face(UP), rest(6))
    s.say("KEFKA: Poison is much too SLOW! I need something stronger!")
    s.say("The Esper scarcely stirs.")
    learns(s, 2, 'Bio', trials.BIO)
    s.move(LEADER, face(DOWN), LAUGHS * 3)
    s.say('KEFKA: Bio! Hee, hee…\nNothing could live through THIS!')
    s.move(LEADER, face(UP), rest(4), speed(2), walk(UP, 1), pose(REACHES), rest(6))
    s.move(study.CAPTIVE, rest(1), wait=False)          # it floats no more
    s.quarters(3)
    s.say("There is nothing left in it to draw.")
    s.move(LEADER, face(UP), rest(4))
    s.say("KEFKA: Empty already!? Hmph! I'll have to find another one.")
    s.go('soldiers bring the yeti')
    s.below = False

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


def light_through(s, palette, light, waves=3):
    """Waves of light through the colours of whoever has that palette, as when Cid draws from Terra (kefka_crown.py)."""
    colours = palette << 4 | 1, palette << 4 | 15
    for _ in range(waves):
        s.do(0xB0, 9, 0x53, 0x80 | light, *colours, 0xB1, 0x92, 0xB0, 9, 0x53, 0xC0 | light, *colours, 0xB1, 0x92)


def infuses(s, number):
    """He does to himself what Cid did: throws the switch, and is in the chair before it has run through the tube."""
    (x, y), (at_x, at_y), (chair_x, chair_y) = study.STANDS_AT, study.AT_THE_SWITCH, study.CHAIR
    s.move(LEADER, speed(2), walk(RIGHT, at_x - x), walk(UP, y - at_y), rest(5))
    study.throws(s, True)
    s.do(SOUND, 0x15)
    s.move(LEADER, rest(3), speed(3), walk(DOWN, chair_y - at_y), walk(LEFT, at_x - chair_x), face(LEFT), rest(5))
    for flag in FLUIDS[number]:
        s.flag(flag)
    s.flag(FROM_LEFT)
    s.do(SOUND, 0x50)
    light_through(s, study.CAPTIVE_PALETTE, LIGHTS[number])
    s.move(LEADER, pose(SHOCKED), rest(3), pose(BOWS), rest(4))
    light_through(s, IS_KEFKA[1], LIGHTS[number], number + 1)
    s.do(SOUND, LEARNS, 0x55, FLASHES[number])


def gets_up(s, number):
    """He shuts it off, and is back before the Esper."""
    (x, y), (at_x, at_y), (chair_x, chair_y) = study.STANDS_AT, study.AT_THE_SWITCH, study.CHAIR
    s.move(LEADER, speed(2), walk(RIGHT, at_x - chair_x), walk(UP, chair_y - at_y), rest(3))
    study.throws(s, False)
    s.do(SOUND, 0x15)
    s.flag(FROM_LEFT, False)
    s.move(LEADER, rest(5), walk(DOWN, y - at_y), walk(LEFT, at_x - x), face(DOWN), rest(3))
    for flag in FLUIDS[number]:
        s.flag(flag, False)


def learns(s, number, name, spell):
    """The first one stings, the second brings him to his knees, and the third is what he has been waiting for."""
    infuses(s, number)
    if number == 0:
        s.do(SOUND, CRASH, 0x58, SHAKES)
        s.move(LEADER, pose(SHOCKED), rest(6))
        s.do(0x58, STANDS_STILL)
        s.move(LEADER, face(DOWN), rest(6))
        s.say('KEFKA: Oooh…! It STINGS!')
    elif number == 1:
        s.move(LEADER, pose(KNEELS), rest(10), pose(SHOCKED), rest(4), pose(KNEELS), rest(12))
        s.say("KEFKA: Ugh…! It's crawling up my arm…")
        s.move(LEADER, rest(8), face(DOWN), rest(6))
    else:
        s.move(LEADER, pose(SHOCKED), rest(5), pose(BOWS), rest(10))
        s.do(0x58, SHAKES)
        s.move(LEADER, LAUGHS * 5, face(DOWN), rest(4))
        s.do(0x58, STANDS_STILL)
    teach(s, spell)
    s.flag(LEARNT[number])
    s.say('KEFKA learned %s!' % name)
    gets_up(s, number)


# ---- the soldiers, while he is upstairs ----

def meanwhile(s, name):
    """The cells, without him."""
    s.label(name)
    fade_out(s)
    s.do(0x39)                          # the camera, which looked up in the study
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
    s.say("SOLDIER: Do YOU want to tell him he can't?")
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
    s.say("SOLDIER: I couldn't sleep last night. I kept hearing those two…")
    s.say("SOLDIER: Shhh! He'll hear you!")
    s.move(JAILER_RIGHT, pose(BOWS), rest(10))
    s.say("SOLDIER: ……I couldn't sleep, either.")
    back_upstairs(s)

    meanwhile(s, 'soldiers bring the yeti')
    fade_in(s)
    s.quarters(2)
    shakes(s, 3)
    s.say('SOLDIER: It took twenty men to get that thing in here. Six of them won\'t be coming back.')
    s.move(JAILER_LEFT, face(DOWN), rest(6))
    s.say("SOLDIER: Somebody has to tell General Leo!")
    s.say("SOLDIER: General Leo's at Doma!\nKefka's right upstairs!")
    s.move(JAILER_LEFT, pose(BOWS), rest(14))
    s.say('SOLDIER: ………')
    s.say("SOLDIER: …Give me the key.")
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
    s.say("KEFKA: How can I test my magic if they just STAND there!?")
    s.move(JAILER_LEFT, speed(2), walk(LEFT, 3), face(RIGHT), wait=False)
    s.move(JAILER_RIGHT, speed(2), walk(RIGHT, 3), face(LEFT))
    fight(s, trials.WITH_RETURNERS)
    s.flag(WON[0])
    s.do(0x42, PRISONER_1, 0x42, PRISONER_2)
    fade_in(s)
    s.quarters(3)
    s.say("KEFKA: Well, well!\nNot a scratch on me!")
    s.move(JAILER_RIGHT, pose(BOWS), rest(8), face(LEFT))
    s.say('SOLDIER: Sir…\nWhat do we tell the Emperor?')
    s.move(LEADER, face(RIGHT), rest(2))
    s.say("KEFKA: Tell him? Would you like to be NEXT?")
    s.say("KEFKA: No? Then bring me somebody else!")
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
    s.say('SOLDIER: He dropped his sword…')
    s.quarters(3)
    s.move(LEADER, face(LEFT), rest(3))
    s.say("KEFKA: And how long did it take?")
    s.move(JAILER_LEFT, pose(BOWS), rest(8), face(RIGHT))
    s.say('SOLDIER: I… I wasn\'t counting, Sir.')
    s.say("KEFKA: Then we'll have to do it over! Bring me that beast!")
    s.say('SOLDIER: …Y…yes, Sir.')
    play_on(s)

    comes_down(s, 2)
    shakes(s, 3)
    s.say('SOLDIER: It\'s in there, Sir.\nThe men call it the Yeti…')
    s.say("KEFKA: Leave that door shut! I can reach him through the bars.")
    s.move(JAILER_LEFT, speed(3), walk(LEFT, 3), face(RIGHT), wait=False)
    s.move(JAILER_RIGHT, speed(3), walk(LEFT, 5), face(RIGHT))
    s.move(LEADER, speed(2), walk(RIGHT, 3), walk(UP, 1), rest(2))
    shakes(s)
    s.say("SOLDIER: Start counting when he casts the spell.")
    s.do(SOUND, CRASH, 0x58, SHAKES)
    s.move(LEADER, pose(SHOCKED), rest(5), face(UP))
    s.do(0x58, STANDS_STILL)
    s.say("SOLDIER: The hinges!!")
    fight(s, trials.WITH_YETI)
    s.flag(WON[2])
    fade_in(s)
    s.quarters(4)
    s.say("SOLDIER: …Six…seven.")
    s.move(LEADER, face(LEFT), rest(5))
    s.say("KEFKA: Seven seconds! And he was as big as a house!")
    s.move(LEADER, rest(12), face(UP), rest(6))
    s.say("KEFKA: And the river runs straight from our camp to Doma…")
    s.move(LEADER, face(DOWN), rest(10))
    s.quarters(3)
    s.say("SOLDIER: The river!?\nSir, you can't mean…!")
    s.say("KEFKA: Send a case of empty vials to the camp!")
    s.move(JAILER_RIGHT, pose(SHOCKED), rest(5), face(RIGHT))
    s.say('SOLDIER: But, Sir…\nGeneral Leo\'s in command there. He would never allow it!')
    s.move(LEADER, face(LEFT), rest(4))
    s.say("KEFKA: Leave Leo to me!")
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
    s.say("KEFKA: The cells are through the left-hand door!")
    s.back()
    s.label('thinks of the throne')
