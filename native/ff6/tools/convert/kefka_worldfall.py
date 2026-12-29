"""kefka_worldfall.py: The Day the World Fell: from where Shadow left him to the top of what becomes his tower.

He climbs through the wreckage of Vector, which is his own past, finds the chair in which he was given his magic, and
the three Statues round it. From each he draws what it has (kefka_goddesses.py), and each time less of him gets up. At the
top he holds out his hand.
"""
import struct

from . import kefka_gate as gate, kefka_goddesses as battles, kefka_infusion as rig, kefka_slots, kefka_wreck as wreck
from . import story_choice
from .event_writer import CAMERA, DOWN, HIDE, LEADER, LEFT, RIGHT, UP, face, pose, put, rest, speed, walk
from .kefka_common import (BOWS, FAMOUS_LAUGH, KEFKA, KEFKAS_THEME, KNEELS, LAUGHS, LIES, NO_SONG, NOTHING,
                           OVERLOAD, PRESENT, SHOCKED, SONG, SONG_DIES_AWAY, SONG_HELD, SOUND, FROM_LEFT, arrive, fade_in,
                           fade_out, play_on)
from .kefka_room import CRASH, REACHES, light_through

SLOT = kefka_slots.WORLD_FALLS
CHAPTER = story_choice.WORLD_FALLS
FALLING, OUTSIDE, INSIDE, HOLLOW = SLOT.maps[:4]
WIND, CATASTROPHE, EMPERORS = 0x39, 0x36, 0x1B

# ---- flags ----

TUBE_LAID, DRAWN, LEARNED_LAST = SLOT.flags[0:3], SLOT.flags[3:6], SLOT.flags[6:9]
BEATEN = SLOT.flags[9:12]               # what was loose in the wreckage
AT_THRONE, ON_THE_WAY_UP, SWEPT_ASIDE = SLOT.flags[12:15]
FLAGS = SLOT.flags[:15]

DEFEAT, LEVEL = gate.DEFEAT_LEADS_TO, gate.LEVEL
FIRST_LEVEL, LEVELS = 27, (38, 52, 71)
CATCHES_FIRE = 0x1F

# ---- the Statues ----

STATUES_PALETTE, STATUES_COLOURS = 6, 0x10
X, Y, PICTURE, PALETTE, SHIFT = 2, 3, 4, 5, 21      # in a map object
HER_FIRST_PIECE, PIECES = [59, 1, 0x9B], 9          # where they stood on the continent: the Goddess, and the others after her


def statues_at(places):
    """The three of them, each from three pieces: the one in the back, the left one and the right one."""
    def people(pack, row):
        # They are not under the same numbers in both versions.
        everybody = [list(one) for one in row.iter_unpack(pack.data('map_objects'))]
        first = next(n for n, one in enumerate(everybody) if one[X:PICTURE + 1] == HER_FIRST_PIECE)
        out = []
        for n, one in enumerate(everybody[first:first + PIECES]):
            dx, dy, shift = places[n // 3]
            one[1:4] = PRESENT, one[X] + dx, one[Y] + dy
            one[PALETTE], one[SHIFT] = STATUES_PALETTE, one[SHIFT] + shift
            out.append(tuple(one))
        return out
    return people


AS_THEY_STOOD = ((-wreck.CONTINENT_FROM, wreck.CONTINENT_AT, 0),) * 3
STUCK_AT = 60 - wreck.CONTINENT_FROM, 5 + wreck.CONTINENT_AT
# Doom is on the right, Poltrgeist on the left, and the Goddess behind the chair, half a tile over.
ROUND_THE_CHAIR = (-46, 7, 8), (-49, 9, 0), (-42, 9, 0)

# ---- the places ----

(CHAIR_X, CHAIR_Y) = wreck.HIS_CHAIR
SWITCH_AT = 16, 11                      # before the first of them
WAY_IN, WAY_OUT = (13, 18), (wreck.DOOR_COLUMN, 11)
STANDS_BEFORE = (11, 15), (15, 11), (17, 15)            # each of the Statues, once it has been drawn from
FACES = LEFT, UP, RIGHT
NAMES = 'Poltrgeist', 'the Goddess', 'Doom'
BEFORE_THEM = (tuple((10, y) for y in range(12, 16)), tuple((x, 11) for x in (13, 14, 15)),
               tuple((18, y) for y in range(12, 16)))

HOLLOW_SQUARES = (*((x, y, 'wreck: before statue %d' % n) for n, squares in enumerate(BEFORE_THEM) for x, y in squares),
                  (*WAY_OUT, 'wreck: out of the hollow'))
OUTSIDE_SQUARES = ((43, 44, 'wreck: first beast'), (43, 38, 'wreck: into the palace\'s ruins'), (30, 21, 'wreck: they come again'),
                   (30, 12, 'wreck: the top'), (37, 52, 'wreck: a door that is stuck'))
INSIDE_SQUARES = ((81, 60, 'wreck: out of the cells'), (115, 22, 'wreck: out of his room'),
                  *((x, 17, 'wreck: the throne in sight from %d' % x) for x in (53, 54, 55)),
                  *((x, 10, 'wreck: behind the throne') for x in (53, 55)),
                  *((x, y, 'wreck: no way back') for x, y in ((120, 24), (53, 35), (54, 35), (55, 35))))

MAPS = (
    kefka_slots.Map(FALLING, wreck.CONTINENT, 'wreck: statues\' colours', statues_at(AS_THEY_STOOD), (), wreck.build_falling),
    kefka_slots.Map(OUTSIDE, wreck.HEAP, NOTHING, (), OUTSIDE_SQUARES, wreck.build_heap),
    kefka_slots.Map(INSIDE, wreck.RUINS, NOTHING, (), INSIDE_SQUARES),
    kefka_slots.Map(HOLLOW, wreck.HEAP, 'wreck: statues\' colours', statues_at(ROUND_THE_CHAIR), HOLLOW_SQUARES,
                    wreck.build_hollow),
)


# ---- the scenes ----

def beginning(s, original):
    s.label('wreck: statues\' colours')
    s.do(0x60, 0x08 + STATUES_PALETTE, STATUES_COLOURS)
    s.back()

    s.label('world falls')
    story_choice.introduce(s, "The balance of the world is broken.\n"
                              "The Floating Continent is falling…")
    gate.prepare(s, gate.KNOWN + rig.LAST)
    s.do(LEVEL, KEFKA, FIRST_LEVEL, gate.ALL_MAGIC_POINTS, KEFKA)
    gate.flags(s, off=FLAGS)
    s.flag(SONG_HELD)
    falling(s)
    outside(s)
    inside(s)
    hollow(s)
    way_up(s)


def song(s, number):
    """From its beginning, even if it is the one that died away before."""
    s.do(SONG, NO_SONG, SONG, number)


def shaken(s, on):
    s.do(0x58, 0xF1 if on else 0)


def falling(s):
    song(s, WIND)
    arrive(s, FALLING, *STUCK_AT, DOWN)
    s.move(LEADER, pose(BOWS))
    shaken(s, True)
    fade_in(s)
    s.quarters(6)
    s.move(LEADER, face(LEFT), rest(3), face(RIGHT), rest(3), pose(SHOCKED), rest(3), face(LEFT), rest(3), face(RIGHT), rest(3))
    s.say("KEFKA: You big lumps! Do you know who you're SQUASHING!?")
    s.move(LEADER, pose(SHOCKED), rest(4), face(UP), rest(6))
    s.say("KEFKA: Let GO of me! I moved you, didn't I? You could at least move OVER!")
    s.move(LEADER, face(DOWN), rest(6))
    s.do(0x38)                          # more of the sky, and the windows under it
    s.move(CAMERA, speed(2), walk(UP, 4))
    s.below = True
    goes_by(s, True)
    s.frames(20)
    song(s, CATASTROPHE)
    s.move(LEADER, rest(2), face(RIGHT), rest(6), face(LEFT), wait=False)
    s.frames(26)
    s.shout("KEFKA: That was a cell door!", 2)
    s.frames(90)
    s.shout("KEFKA: That's my BED! What's MY bed doing up here!?", 5)
    s.move(LEADER, rest(10), face(DOWN), rest(10), face(RIGHT), rest(10), wait=False)
    s.frames(120)
    s.frames(ONCE_ROUND - 266)
    # Only sky is to be seen now: it goes over to the pieces beside the others.
    s.do(0x71, 0x80, 0)
    s.frames(wreck.BEHIND // 2 * 2)
    goes_by(s, True)
    s.frames(75)
    s.shout("KEFKA: Vector! That's ALL of Vector!", 5)
    s.move(LEADER, face(UP), rest(6), face(DOWN), rest(6), pose(SHOCKED), wait=False)
    s.frames(115)
    s.do(0x58, 0xF3)
    s.shout("KEFKA: Down! DOWN! Somebody put me DOWN!!", 7)
    s.move(LEADER, rest(6), face(LEFT), rest(2), face(RIGHT), rest(2), pose(SHOCKED), wait=False)
    s.frames(200)
    s.do(SOUND, CRASH, 0x55, 0xE0)
    s.frames(20)
    s.do(SOUND, CRASH, 0x55, 0xE0)
    fade_out(s)
    goes_by(s, False)
    s.do(0x58, 0, 0x39)
    s.below = False
    s.quarters(8)


GOES_BY = 40                            # what is behind, in sixteenths of a dot a frame, from below
ONCE_ROUND = wreck.BEHIND * 16 * 16 // GOES_BY


def goes_by(s, on):
    s.do(0x71, 0, GOES_BY if on else 0)


def outside(s):
    s.label('wreck: outside begins')
    arrive(s, OUTSIDE, 47, 52, LEFT)
    s.move(LEADER, pose(LIES))
    fade_in(s)
    s.quarters(6)
    s.move(LEADER, rest(6), pose(KNEELS), rest(8), face(LEFT), rest(3), face(RIGHT), rest(3), face(DOWN), rest(4))
    s.say("KEFKA: Ouch…! My poor back!")
    s.move(LEADER, face(UP), rest(6))
    s.do(0x38)
    s.move(CAMERA, speed(3), walk(UP, 14), rest(10))
    s.say("KEFKA: The palace… The prison… The factory… It all came down in one big HEAP!")
    s.move(CAMERA, speed(4), walk(DOWN, 14))
    s.do(0x39)
    s.move(LEADER, face(LEFT), rest(3), face(RIGHT), rest(3))
    s.say("KEFKA: And where are my Statues!? I went to a lot of trouble for those Statues!")
    s.move(LEADER, face(UP), rest(5))
    s.say("KEFKA: They must be up there. I'll have to CLIMB! Me!")
    play_on(s)

    beast(s, 0, (43, 46), UP, OUTSIDE,
          "KEFKA: What's that!? Something they had locked away for a thousand years?",
          "KEFKA: Hah! And you're still not half as ugly as Gestahl!",
          "KEFKA: Ooh, it's all fur and spit! And fur BURNS!")

    s.label('wreck: a door that is stuck')
    s.say("KEFKA: Stuck! There has to be another way up.")
    s.move(LEADER, speed(2), walk(DOWN, 1))
    s.back()

    s.label('wreck: into the palace\'s ruins')
    s.when(ON_THE_WAY_UP, NOTHING)
    s.move(LEADER, speed(2), walk(UP, 1), rest(1))
    fade_out(s)
    s.go('wreck: inside begins')


def beast(s, n, at, way, where, comes, falls, hint):
    """One of those that are loose in the wreckage. If it was too much for him he stands before it again."""
    label = ('wreck: first beast', 'wreck: second beast', 'wreck: third beast')[n]
    s.label(label)
    s.when(BEATEN[n], NOTHING)
    s.do(SOUND, CRASH, 0x58, 0xF3)
    s.move(LEADER, pose(SHOCKED), rest(4), face(way))
    s.do(0x58, 0)
    s.say(comes)
    s.label('wreck: beast %d' % n)
    s.do(DEFEAT)
    s.to('wreck: lost to beast %d' % n)
    gate.fight(s, battles.BEASTS_BATTLES[n])
    s.do(DEFEAT)
    s.to('back to the choice')
    s.flag(BEATEN[n])
    arrive(s, where, *at, way)
    fade_in(s)
    s.move(LEADER, rest(4), face(DOWN), rest(3))
    s.say(falls)
    play_on(s)

    s.label('wreck: lost to beast %d' % n)
    arrive(s, where, *at, way)
    s.move(LEADER, pose(KNEELS))
    song(s, CATASTROPHE)
    fade_in(s)
    s.quarters(4)
    s.move(LEADER, face(DOWN), rest(5))
    s.say(hint)
    s.move(LEADER, face(way), rest(3))
    s.go('wreck: beast %d' % n)


def inside(s):
    s.label('wreck: inside begins')
    arrive(s, INSIDE, 76, 51, DOWN)
    fade_in(s)
    s.quarters(3)
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(UP), rest(6))
    s.say("KEFKA: I know this cell! They put me in here for poisoning a FEW people!")
    s.move(LEADER, face(DOWN), rest(5))
    s.say("KEFKA: The whole Empire's in pieces, and they still keep a cell for me! Hee, hee…")
    play_on(s)

    s.label('wreck: out of the cells')
    fade_out(s)
    arrive(s, INSIDE, 120, 22, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 2), rest(6))
    s.say("KEFKA: My room! My books! My beautiful roses…!")
    s.move(LEADER, face(LEFT), rest(4))
    s.go('wreck: second beast')
    beast(s, 1, (120, 20), LEFT, INSIDE,
          "KEFKA: Get OFF my bed!!",
          "KEFKA: It chewed the pillows! …Oh, well. There's nobody left to make the bed!",
          "KEFKA: Get up, get up! It can't stand Bolt! And don't let it near the roses!")

    s.label('wreck: out of his room')
    fade_out(s)
    arrive(s, INSIDE, 54, 34, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 11), rest(3))
    s.go('wreck: third beast')
    beast(s, 2, (54, 23), UP, INSIDE,
          "KEFKA: A dragon, in the throne room? Then get in line! I was here FIRST!",
          "KEFKA: Anybody else for an audience!? No?",
          "KEFKA: It breathes FIRE, you fool! …Then why not give it a taste of Ice?")

    for x, way in (53, RIGHT), (55, LEFT):
        s.label('wreck: the throne in sight from %d' % x)
        s.when(AT_THRONE, NOTHING)
        s.move(LEADER, speed(2), walk(way, 1))
        s.go('wreck: the throne in sight from 54')
    s.label('wreck: the throne in sight from 54')
    s.when(AT_THRONE, NOTHING)
    s.flag(AT_THRONE)
    s.do(SONG_DIES_AWAY, 0x40)
    s.move(LEADER, face(UP), rest(10))
    s.quarters(5)
    s.do(SONG, NO_SONG, 0xEF, EMPERORS, 0x48)
    s.quarters(6)
    s.move(LEADER, speed(1), walk(UP, 1), rest(8))
    s.say("KEFKA: The Emperor's own throne!")
    s.move(LEADER, rest(10), speed(1), walk(UP, 1), rest(14))
    s.move(LEADER, face(LEFT), rest(8), face(RIGHT), rest(8), face(UP), rest(10))
    s.do(SONG, NO_SONG)
    s.say("KEFKA: …It's smaller than I thought!")
    s.quarters(3)
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: Now, what did the old fool keep in the back? He never would let me look!")
    play_on(s)

    s.label('wreck: no way back')
    s.say("KEFKA: Back down? After all that CLIMBING!?")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()

    s.label('wreck: behind the throne')
    s.when(AT_THRONE, 'wreck: .on')
    s.back()
    s.label('wreck: .on')
    s.move(LEADER, face(UP), rest(2), speed(2), walk(UP, 1))
    fade_out(s)
    s.go('wreck: hollow begins')


def looks_round(s):
    """From one to the other: the whole of what is to be done."""
    for way in FACES:
        s.move(LEADER, face(way), rest(9))


def hollow(s):
    s.label('wreck: hollow begins')
    arrive(s, HOLLOW, *WAY_IN, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 3), walk(RIGHT, 1), face(UP), rest(8))
    s.say("KEFKA: My chair! The whole room came down, and there isn't a scratch on it!")
    s.move(LEADER, rest(4))
    looks_round(s)
    s.say("KEFKA: And there you all are! One… Two… Three!")
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(DOWN), rest(4))
    s.say("KEFKA: Thousands of years old, and you've never lifted a finger! What a waste!")
    s.move(LEADER, face(UP), rest(6))
    s.say("KEFKA: One end of the tube in YOU… The other end in ME…\fKEFKA: I don't even need Cid!")
    play_on(s)

    before = ("KEFKA: Look at that jaw! Nothing but muscle, right up to the ears!",
              "KEFKA: And you can stop smiling at me! It won't do you any good!",
              "KEFKA: What are YOU so gloomy about? Nobody's drawn a drop out of you yet!")
    empty = "KEFKA: I've had all I want out of this one."
    hints = ("KEFKA: Ugh… It gets ready before it hits! That's the time for Shell, not for drawing!",
             "KEFKA: Those EYES…! …She can't do it twice in a row. Wait till she's done it, THEN draw!",
             "KEFKA: I can't stand around COUNTING! Draw! Draw!")
    for n in range(3):
        steps_back = walk((RIGHT, DOWN, LEFT)[n], 1)
        s.label('wreck: before statue %d' % n)
        s.move(LEADER, face(FACES[n]), rest(2))
        s.when(DRAWN[n], 'wreck: empty %d' % n)
        s.say(before[n])
        s.ask(None, ('Draw from %s' % NAMES[n], 'wreck: lays the tube %d' % n), ('Not yet', 'wreck: steps back %d' % n))
        s.label('wreck: empty %d' % n)
        s.say(empty)
        s.label('wreck: steps back %d' % n)
        s.move(LEADER, speed(2), steps_back)
        s.back()

        s.label('wreck: lays the tube %d' % n)
        s.do(SOUND, 0x15)
        s.flag(TUBE_LAID[n])
        s.move(LEADER, pose(REACHES if n == 1 else 0x16), rest(8), face(FACES[n]), rest(5))
        s.label('wreck: begins with %d' % n)
        s.do(DEFEAT)
        s.to('wreck: lost to %d' % n)
        gate.fight(s, battles.GODDESSES_BATTLES[n])
        s.go('wreck: drawn from %d' % n)

        s.label('wreck: lost to %d' % n)
        s.do(SONG, NO_SONG)
        arrive(s, HOLLOW, *STANDS_BEFORE[n], FACES[n])
        s.move(LEADER, pose(LIES))
        fade_in(s)
        s.quarters(5)
        s.move(LEADER, pose(KNEELS), rest(10), face(FACES[n]), rest(5))
        s.say(hints[n])
        s.ask(None, ('Try again', 'wreck: begins with %d' % n), ('Not yet', 'wreck: leaves off %d' % n))
        s.label('wreck: leaves off %d' % n)
        s.flag(TUBE_LAID[n], False)
        if STANDS_BEFORE[n] in BEFORE_THEM[n]:
            s.move(LEADER, speed(2), steps_back)
        play_on(s)

    for n in range(3):
        s.label('wreck: drawn from %d' % n)
        s.do(DEFEAT)
        s.to('back to the choice')
        for m in range(3):
            s.flag(LEARNED_LAST[m], m == n)
        arrive(s, HOLLOW, *STANDS_BEFORE[n], FACES[n])
        s.flag(DRAWN[n])
        s.move(LEADER, pose(KNEELS))
        fade_in(s)
        s.quarters(4)
        s.move(LEADER, rest(4), face(FACES[n]), rest(5))
        sits_down(s, STANDS_BEFORE[n])
        # Which time it is: how many of the others are done.
        others = [DRAWN[m] for m in range(3) if m != n]
        for flag in others:
            s.when(flag, 'wreck: not the first %d' % n)
        infusion(s, n, 0)
        s.label('wreck: not the first %d' % n)
        for flag in others:
            s.when(flag, 'wreck: not the second %d' % n, False)
        infusion(s, n, 2)
        s.label('wreck: not the second %d' % n)
        infusion(s, n, 1)

    s.label('wreck: out of the hollow')
    for flag in DRAWN:
        s.when(flag, 'wreck: more to draw', False)
    s.move(LEADER, face(UP), rest(2), speed(2), walk(UP, 1), HIDE)
    fade_out(s)
    s.go('wreck: up again')
    s.label('wreck: more to draw')
    s.say("KEFKA: Leave? I'm not leaving a DROP of it behind!")
    s.move(LEADER, speed(2), walk(LEFT, 1))         # below are the squares before Doom
    s.back()


def sits_down(s, at):
    (x, y), (to_x, to_y) = at, SWITCH_AT
    s.move(LEADER, speed(2), walk(RIGHT if to_x > x else LEFT, abs(to_x - x)), walk(UP, y - to_y), face(UP), rest(4))
    s.do(0x73, *wreck.SWITCHES[0], 1, 1, wreck.THROWN_KIND, SOUND, 0x15)
    s.move(LEADER, rest(3), speed(3), walk(DOWN, CHAIR_Y - to_y), walk(LEFT, to_x - CHAIR_X), face(DOWN), rest(5))


LEARNED = 'Meteo', 'Fallen One', 'Goner'
FLASHES = rig.RED, rig.YELLOW, rig.PURPLE
LIGHTS = 0x0C, 0x04, 0x08               # what is taken away of the other colours, as in kefka_room.LIGHTS


def infusion(s, n, time):
    """Each lasts longer than the last. There is nothing to be heard but the machine."""
    s.do(SOUND, 0x50)
    s.flag(FROM_LEFT)
    s.quarters(3 + time)
    light_through(s, STATUES_PALETTE, LIGHTS[n], 1 + time)
    s.move(LEADER, pose(SHOCKED), rest(4), pose(BOWS), rest(5))
    light_through(s, 3, LIGHTS[n], 1 + time)
    for beat in range(2 * time):
        s.do(SOUND, 0x51, 0x55, FLASHES[n], 0x58, 0xF1 + min(beat, 2))
        s.flag(OVERLOAD)
        s.move(LEADER, pose(SHOCKED), rest(5), pose(BOWS if beat % 2 else KNEELS), rest(7))
        s.do(0x58, 0)
        s.do(SOUND, 0x50)
    if time == 2:
        s.do(0x58, 0xF3)
        s.move(LEADER, pose(SHOCKED), rest(10))
        s.do(SOUND, 0x51, 0x55, FLASHES[n])
        s.quarters(4)
        s.do(0x58, 0, 0x55, rig.WHITE)
    s.flag(OVERLOAD, False)
    s.flag(FROM_LEFT, False)
    s.do(SOUND, 0x8D)
    s.move(LEADER, pose(BOWS), rest(10))
    s.quarters(2 + 3 * time)
    s.say('KEFKA learned %s!' % LEARNED[n])
    s.do(LEVEL, KEFKA, LEVELS[time], gate.ALL_MAGIC_POINTS, KEFKA)
    s.do(0x73, *wreck.SWITCHES[0], 1, 1, wreck.SWITCH_KIND, SOUND, 0x15)
    s.flag(TUBE_LAID[n], False)
    if time == 0:
        s.move(LEADER, face(DOWN), rest(6), LAUGHS * 4, face(DOWN), rest(3), speed(3), walk(DOWN, 2), rest(3))
        s.say("KEFKA: Oh, that's GOOD! That's better than anything I ever got from Cid!")
        s.move(LEADER, face(LEFT), rest(3), face(RIGHT), rest(3), face(DOWN), rest(3))
        s.say("KEFKA: More! Who's next!?")
    elif time == 1:
        s.move(LEADER, face(DOWN), rest(14), speed(2), walk(DOWN, 2), rest(8))
        s.say("KEFKA: Cid! The next one!")
        s.move(LEADER, face(LEFT), rest(10), face(RIGHT), rest(10), face(DOWN), rest(12))
        s.say("KEFKA: …Cid?")
        s.quarters(5)
        s.move(LEADER, face(UP), rest(8))
        s.say("KEFKA: No. I sent them all away.")
    else:
        s.quarters(6)
        song(s, KEFKAS_THEME)
        s.quarters(4)
        s.move(LEADER, face(DOWN), rest(16), speed(1), walk(DOWN, 2), rest(16))
        s.say("KEFKA: How long was I standing there? A thousand years?")
        s.move(LEADER, face(LEFT), rest(12), face(RIGHT), rest(12), face(DOWN), rest(12))
        s.say("KEFKA: And never lifted a finger…")
        s.move(LEADER, face(UP), rest(12))
        s.say("KEFKA: There used to be a door by the switches.")
    play_on(s)


def way_up(s):
    s.label('wreck: up again')
    s.flag(ON_THE_WAY_UP)
    arrive(s, OUTSIDE, 27, 23, DOWN)
    fade_in(s)
    s.move(LEADER, speed(2), walk(DOWN, 1), rest(2))
    play_on(s)

    s.label('wreck: they come again')
    s.when(SWEPT_ASIDE, NOTHING)
    s.do(SOUND, CRASH, 0x58, 0xF3)
    s.quarters(1)
    s.do(0x58, 0)
    s.move(LEADER, rest(8), face(DOWN), rest(8))
    s.say("KEFKA: Oh. It's you.")
    s.flag(SWEPT_ASIDE)
    gate.fight(s, battles.AT_ONE_WORD)
    arrive(s, OUTSIDE, 30, 21, UP)
    fade_in(s)
    play_on(s)

    s.label('wreck: the top')
    s.when(ON_THE_WAY_UP, 'wreck: at the top')
    s.back()
    s.label('wreck: at the top')
    s.do(SONG_DIES_AWAY, 0xC0)
    s.move(LEADER, face(UP), rest(10), face(DOWN), rest(10))
    s.quarters(16)
    song(s, WIND)
    s.quarters(8)
    # The window waits for the button, and that is all there is to do.
    s.say("KEFKA: Just one finger…")
    s.quarters(3)
    s.move(LEADER, pose(0x16), rest(14))
    s.quarters(3)
    fade_out(s)
    s.quarters(3)
    s.do(0x6A, struct.pack('<H', 0x0401), 0x3F, 0x68, 0x01, 0xDD, 0xD1, FAR_LIGHT)
    s.do(0xD3, struct.pack('<H', OUTSIDE | DOWN << 12), 30, 12, 0xC0)
    s.do(0x41, LEADER)
    s.move(LEADER, face(DOWN))
    fade_in(s)
    s.quarters(12)
    s.move(LEADER, rest(10), LAUGHS * 2, wait=False)
    s.quarters(3)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 8, face(DOWN))
    s.quarters(14)
    s.do(0x5A, 4, 0x5C)
    s.quarters(8)
    s.flag(SONG_HELD, False)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')


FAR_LIGHT = 0xE1                        # a command of the world map's scripts (src/world/far_light.c)


def battles_of_its_own(pack, english):
    """What it adds to the battles."""
    battles.build(pack, english, SLOT)
