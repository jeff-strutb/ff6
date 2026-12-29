"""kefka_statues.py: The Three Statues."""
import struct

from . import bonus_words as words, kefka_battles as fights, kefka_infusion as rig, kefka_slots, kefka_trials as trials, story_choice
from .event_writer import (CAMERA, DOWN, LEADER, LEFT, RIGHT, SHOW, UP, UP_LEFT, face, over_again, pose, put, rest, speed,
                           walk)
from .kefka_common import (AFTER_A_BATTLE, BOWS, BURNS, IS_FIRE, KEFKA, KNEELS, LAUGHS, NO_SONG, PRESENT, SONG,
                           SONG_DIES_AWAY, SONG_HELD, SOUND, fade_in, fade_out, play_on)
from .kefka_gate import AS_ON_THE_MAP, DEFEAT_LEADS_TO, FIGHT, LEVEL, flags, heroes, prepare

SLOT = kefka_slots.STATUES
CHAPTER = story_choice.STATUES
CONTINENT, BEFORE_THEM = 394, SLOT.maps[0]      # the original's, and the same before the heroes are there
OPENS_AS_EVER = 0x0F30A                 # the original's entrance script, and the way through the rocks in the hall
OPENS_THE_ROCKS = 0x0DD14
KEFKAS_LEVEL = 27
NEW_CONTINENT, DECISIVE_BATTLE, METAMORPHOSIS = 0x4B, 0x14, 0x1F
ARMS_UP, THROWN = 0x16, 0x18            # a pose of his, and the sound of what he throws

# ---- who is there ----

ATMA, KEFKA_THERE, SHADOW, GESTAHL, AIRSHIP = 0x10, 0x11, 0x1B, 0x1C, 0x23     # among the people of the original's map
PEOPLE_THERE = 0x24
FOES = range(PEOPLE_THERE, PEOPLE_THERE + 3)    # behind them, those who come up the paths
HIS_FIRE = FOES[-1] + 1
DRAGON_WITH_WINGS, GREEN, PURPLE, RED = 0x39, 4, 5, 2
SHADOW_THERE = 0x35E
NEVER = SLOT.flags[0]                   # an event flag that stays clear
FELLED = SLOT.flags[1:4]                # one for each of the FOES
LOOKING, NOT_PUSHED, CAUGHT = SLOT.flags[6:9]   # the Emperor is; the second is src/field/kefka_statues.c's
MAY_REST, RESTED = SLOT.flags[9:11]     # between two waves; he comes from the foot of the stairs
WAVES_OVER = SLOT.flags[11:14]          # one for each but the last
LABELS = {}                             # places in the script, for what the FOES do when they are met


def people(pack, row):
    first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * CONTINENT)[0]
    there = [row.unpack_from(pack.data('map_objects'), (first + n) * row.size) for n in range(PEOPLE_THERE - 0x10)]
    out = [(event, NEVER if 0x10 + n in (ATMA, SHADOW, AIRSHIP) else PRESENT, *others)
           for n, (event, _, *others) in enumerate(there)]
    out += [(LABELS['foe of no wave'], PRESENT, 76, 20 + n, DRAGON_WITH_WINGS, GREEN, 1, 0, DOWN, *[0] * 14)
            for n in range(len(FOES))]
    return out + [(LABELS['foe of no wave'], PRESENT, 76, 24, *IS_FIRE, 2, 0, DOWN, *BURNS, *[0] * 6)]


def opens(s):
    s.label('statues open')
    s.call(OPENS_AS_EVER)
    s.call(OPENS_THE_ROCKS)
    s.when(0x1B6, 'stays')
    for one in (*FOES, HIS_FIRE):
        s.goes(one)
    s.back()


def before_them(s, x, y, facing):
    flags(s, off=(SHADOW_THERE,))       # the original's entrance script looks at it
    s.map(BEFORE_THEM, x, y, facing)
    s.do(0x42, KEFKA_THERE, 0x41, LEADER)


# ---- "My Magicite" ----

def make_yourself_useful(s):
    before_them(s, 59, 8, UP)
    fade_in(s)
    s.quarters(6)
    s.move(GESTAHL, face(DOWN), rest(6), face(UP), rest(6))
    s.say("GESTAHL: Look at them, Kefka! The power that made the Espers, and it's MINE!")
    s.move(GESTAHL, face(LEFT))
    s.say("GESTAHL: Leo gave me his men. Cid gave me his machines. Even that girl was good for opening a gate.")
    s.quarters(2)
    s.move(LEADER, face(RIGHT))
    s.say("KEFKA: And what about me, my Emperor?")
    s.move(GESTAHL, face(UP), rest(8))
    s.say("GESTAHL: You? You fetched my Magicite.")
    s.quarters(5)
    s.say("GESTAHL: This rock is crawling with monsters. I won't have a single one of them on those stairs!")
    s.move(GESTAHL, face(LEFT))
    s.say("GESTAHL: Kefka! Make yourself useful!")
    s.move(LEADER, rest(16), pose(BOWS), rest(12))
    s.say("KEFKA: Of course, my Emperor! Anything you say!")
    s.move(GESTAHL, face(UP))
    s.move(LEADER, face(DOWN), rest(3), speed(2), walk(DOWN, 1), walk(RIGHT, 1), walk(DOWN, 4), rest(6), face(UP), rest(10))
    s.say("KEFKA: Look at him! He thinks they're HIS! Hee, hee…")
    s.move(LEADER, face(DOWN), rest(2), speed(2), walk(DOWN, 10), walk(RIGHT, 2), walk(DOWN, 1), walk(RIGHT, 1),
           walk(DOWN, 5), walk(RIGHT, 4), face(DOWN), rest(4))
    s.say("KEFKA: Monsters to the left, monsters to the right! They can smell those Statues!\f"
          "KEFKA: Not one of them sets foot on the stairs! If anybody's going to lay a finger on them, it's ME!")


# ---- the defence ----

MISFITS, NINJAS, WINGED, BEHEMOTH, DRAGON = SLOT.battles[:5]
# From the brown land in the west and in the north, and out of the depths. The two on foot meet between the rocks, and there
# is one way for all of them from there: to the foot of the stairs, and up.
TO_THE_STAIRS = walk(LEFT, 1), walk(UP, 1), walk(LEFT, 2), rest(8), walk(UP, 8), rest(4), walk(UP, 1)
FROM_THE_WEST = (put(60, 39), walk(UP, 3), walk(RIGHT, 3), walk(UP, 2), rest(8), walk(UP, 3), rest(8), walk(UP, 3),
                 rest(8), walk(UP, 4), *TO_THE_STAIRS)
FROM_THE_NORTH = (put(80, 21), walk(LEFT, 10), walk(DOWN, 2), rest(8), walk(DOWN, 3), rest(8), walk(DOWN, 3),
                  walk(LEFT, 3), rest(8), walk(LEFT, 4), walk(UP, 5), *TO_THE_STAIRS)
OVER_ALL, BY_THE_GROUND = b'\xC8\x02', b'\xC8\x00'     # how deep in the picture he is
HE_IS_SEEN = 'he is seen'               # in a way: where a script begins, if there is one
OUT_OF_THE_DEPTHS = (put(69, 41), OVER_ALL, walk(UP, 7), rest(4), walk(UP, 3), rest(12), walk(UP, 2), HE_IS_SEEN, UP_LEFT,
                     rest(6), UP_LEFT * 4, BY_THE_GROUND, *TO_THE_STAIRS)
WAVES = (                               # the battle, its colour on the map, its way, and the turns before it sets out
    ((MISFITS, GREEN, FROM_THE_WEST, 1), (NINJAS, GREEN, FROM_THE_NORTH, 40)),
    ((WINGED, GREEN, OUT_OF_THE_DEPTHS, 1), (MISFITS, GREEN, FROM_THE_NORTH, 10)),
    ((NINJAS, GREEN, FROM_THE_WEST, 1), (WINGED, GREEN, OUT_OF_THE_DEPTHS, 50), (BEHEMOTH, PURPLE, FROM_THE_NORTH, 60)),
    ((DRAGON, RED, FROM_THE_WEST, 40),),
)
FIRST_FLYERS, THE_DRAGONS = 1, 3        # the waves in which one comes over the edge for the first time, and the Dragon alone
DOWN_THE_PATH = 19                      # from the foot of the stairs to where the Dragon sets out
AFTER_WAVES = (
    "KEFKA: Look at my boots! Monster, all over them!\f"
    "KEFKA: 'Make yourself useful,' he says! Hmph! I'll sit down at the foot of the stairs before the next ones come!",
    "KEFKA: Over the rocks! They might at least have used the path, like everybody else!\f"
    "KEFKA: Now back to the foot of the stairs, and off my feet!",
    "KEFKA: That's what they send soldiers for…\f"
    "KEFKA: Quick, one more rest at the foot of the stairs! I don't like the noise down there!",
    "KEFKA: Not one of them got past me!\f"
    "KEFKA: Now I'll go and see how MY Statues are doing!",
)
AFTER_A_REST = (
    "KEFKA: That's better! …What? MORE of them!?",
    "KEFKA: That's better! And here they come again…",
    "KEFKA: That's better! …What's THAT!?",
)
AFTER_A_DEFEAT = (                      # what each of them cannot stand
    "KEFKA: Owww! What am I poking at them for!? Fire for the Misfits, and lightning for those Ninjas!",
    "KEFKA: Owww! Those wings! I'll burn the Misfits, and keep a Cure 2 ready for the ones that fly!",
    "KEFKA: Owww! That Behemoth hits HARD! …But I'll bet it can't stand the cold. Let's try Ice 3!",
    "KEFKA: Owww! It BIT me! …Dragons hate lightning. Bolt 3, and Cure 2 before it bites again!",
)
FOOT_OF_THE_STAIRS = (60, 15), (59, 16), (60, 16), (61, 16)
# Where he turns back by himself: the stairs down on both sides, and those up to the Emperor.
TURNS_BACK = (((63, 32),), UP, "KEFKA: I'm not going all the way down there! Let THEM come to ME!"), \
             (((70, 27),), DOWN, "KEFKA: I'm not going all the way up there! Let THEM come to ME!"), \
             (((60, 14),), DOWN, "KEFKA: Back to HIM? I'd rather look at monsters!")
SQUARES = [(x, y, 'statues turns back %d' % n) for n, (places, _, _) in enumerate(TURNS_BACK) for x, y in places]
SQUARES += [(x, y, 'statues foot of the stairs') for x, y in FOOT_OF_THE_STAIRS]


def is_well_again(s):
    s.do(0x88, KEFKA, 0, 0, 0x8B, KEFKA, 0x7F, 0x8C, KEFKA, 0x7F)


def stands_guard(s):
    flags(s, off=(MAY_REST, RESTED))
    is_well_again(s)
    before_them(s, 67, 29, DOWN)


def interrupts(s):
    """One of the FOES has begun the script: the player leads no longer, and Kefka comes to a tile's middle."""
    s.do(0x3B)
    s.move(LEADER, rest(1))


def calls_out(s, text):
    s.shout(text, 8)
    s.do(0x49)


def sets_out(s, foe, way, turns, arrives, seen=None):
    """He goes on by himself; when he is on the stairs a script begins, and one when he is seen if need be."""
    place, *steps = way
    s.do(0x3D, foe)
    moves = [place, SHOW, speed(1), rest(turns), *(step for step in steps if step is not HE_IS_SEEN or seen)]
    s.do(foe, sum(4 if step is HE_IS_SEEN else len(step) for step in moves) + 5)
    for step in moves:
        if step is HE_IS_SEEN:
            s.do(0xF9)
            s.to(seen)
        else:
            s.do(step)
    s.do(0xF9)
    s.to(arrives)
    s.do(0xFF, 0x7C, foe)


def defence(s):
    for n, wave in enumerate(WAVES):
        s.label('statues wave %d' % n)
        s.do(DEFEAT_LEADS_TO)
        s.to('statues fell %d' % n)
        flags(s, off=FELLED)
        for foe, (battle, colour, way, turns) in zip(FOES, wave):
            s.do(0x43, foe, colour, 0x7A, foe)
            s.to('statues %d met in wave %d' % (foe, n))
            sets_out(s, foe, way, turns, 'statues lost %d' % n, 'statues they fly' if n == FIRST_FLYERS else None)
        if n == THE_DRAGONS:
            s.call('statues dragon comes')
        play_on(s)
        for (foe, felled), (battle, *_) in zip(zip(FOES, FELLED), wave):
            s.label('statues %d met in wave %d' % (foe, n))
            s.do(FIGHT, 0, AS_ON_THE_MAP, struct.pack('<H', battle))
            s.call(AFTER_A_BATTLE)
            s.goes(foe)
            s.flag(felled)
            for other in FELLED[:len(wave)]:
                s.when(other, 'statues still some', False)
            s.go('statues wave %d over' % n)

        s.label('statues lost %d' % n)
        interrupts(s)
        s.say("KEFKA: They're after MY Statues! Watch the stairs!")
        fade_out(s)
        s.call('statues dragons song ends')
        stands_guard(s)
        fade_in(s)
        s.go('statues wave %d' % n)
        s.label('statues fell %d' % n)
        s.call('statues dragons song ends')
        s.do(SONG, NO_SONG)
        stands_guard(s)
        fade_in(s)
        s.move(LEADER, pose(KNEELS), rest(12), face(DOWN))
        s.say(AFTER_A_DEFEAT[n])
        s.go('statues wave %d' % n)

        s.label('statues wave %d over' % n)
        if n == THE_DRAGONS:
            s.call('statues dragons song ends')
            s.do(SONG, NEW_CONTINENT)
        fade_in(s)
        s.quarters(2)
        s.say(AFTER_WAVES[n])
        if n == THE_DRAGONS:
            s.go('statues are safe')
        else:
            flags(s, on=(MAY_REST, WAVES_OVER[n]))
            play_on(s)

    # He sits down, and only then the next ones come.
    s.label('statues foot of the stairs')
    s.when(MAY_REST, 'foe of no wave', False)
    flags(s, on=(RESTED,), off=(MAY_REST,))
    s.move(LEADER, face(DOWN), rest(4), pose(KNEELS), rest(8))
    fade_out(s)
    is_well_again(s)
    s.quarters(6)
    fade_in(s)
    s.move(LEADER, rest(6), face(DOWN), rest(4))
    for n in reversed(range(len(WAVES_OVER))):
        s.when(WAVES_OVER[n], 'statues rested %d' % n)
    s.back()
    for n, text in enumerate(AFTER_A_REST):
        s.label('statues rested %d' % n)
        s.say(text)
        s.go('statues wave %d' % (n + 1))

    s.label('statues still some')
    fade_in(s)
    s.do(0x7B)
    play_on(s)
    s.label('foe of no wave')
    s.back()
    s.label('statues they fly')
    interrupts(s)
    calls_out(s, "KEFKA: They're FLYING!? That's CHEATING!")
    play_on(s)

    # From the stairs he looks down the path; from where he stands guard he need not.
    s.label('statues dragon comes')
    s.do(SONG_DIES_AWAY, 0x40)
    s.when(RESTED, 'statues dragon is near', False)
    s.do(0x38)
    s.move(CAMERA, speed(4), walk(DOWN, DOWN_THE_PATH))
    dragon_is_there(s)
    s.move(CAMERA, speed(4), walk(UP, DOWN_THE_PATH))
    s.do(0x39)
    s.back()
    s.label('statues dragon is near')
    s.quarters(4)
    dragon_is_there(s)
    s.back()
    s.label('statues dragons song ends')
    s.when(SONG_HELD, 'foe of no wave', False)
    s.do(SONG_DIES_AWAY, 0x40)
    s.quarters(5)
    s.do(SONG, NO_SONG)
    s.flag(SONG_HELD, False)
    s.back()

    for n, (_, way, text) in enumerate(TURNS_BACK):
        s.label('statues turns back %d' % n)
        s.move(LEADER, face(way))
        s.say(text)
        s.do(0x78, LEADER)
        s.move(LEADER, walk(way, 1))
        s.do(0x36, LEADER)
        play_on(s)


def dragon_is_there(s):
    s.quarters(1)
    s.flag(SONG_HELD)                   # through the battle, after which the map would begin its own
    s.do(SONG, DECISIVE_BATTLE)
    calls_out(s, "KEFKA: A Dragon! …And I suppose that's MY job, too!")


# ---- the missing spell ----

SKY = 56, 8                             # where the Emperor watches it, at the edge and in nobody's way
TOP_OF_THE_STAIRS = 11
IN_FRONT_OF_THEM = 7
SQUARES += [(x, IN_FRONT_OF_THEM, 'statues before them') for x in range(57, 63)]
SQUARES += [(x, TOP_OF_THE_STAIRS + 1, 'statues stays up here') for x in range(59, 62)]
CLEAR_FLAG, SET_FLAG = 0xE5, 0xE2       # an object's own commands, for the flags from 0x100
SONG_VOLUME = 0xF6, 0x81                # over a time, to a volume
FLASH = 0x55
RISES_FROM_HIM = b'\xD7'                # to where the leader is


def emperor_watches_the_sky(s):
    s.move(GESTAHL, over_again(b''.join((
        face(LEFT), bytes((CLEAR_FLAG, LOOKING & 0xFF)), rest(5) * 9, face(DOWN), rest(6), bytes((SET_FLAG, LOOKING & 0xFF)),
        face(RIGHT), rest(4) * 6, face(DOWN), rest(5)))), wait=False)


def missing_spell(s):
    s.label('statues are safe')
    fade_out(s)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    flags(s, off=(LOOKING, CAUGHT))
    before_them(s, 60, 16, UP)
    s.move(GESTAHL, put(*SKY), face(LEFT))
    fade_in(s)
    s.move(LEADER, walk(UP, 7), rest(4))
    s.say("KEFKA: The monsters are gone, my Emperor!")
    s.move(GESTAHL, face(RIGHT), rest(4))
    s.say("GESTAHL: Hm? Oh, it's you. Stand over there and be quiet.")
    s.move(GESTAHL, face(LEFT), rest(4))
    s.say("GESTAHL: Every king down there is looking up at ME right now!")
    s.quarters(3)
    s.move(LEADER, face(UP), rest(8))
    s.say("KEFKA: Down there my magic's as strong as ever. Up here I can hardly feel it… As if something were EATING it!\f"
          "KEFKA: One little spell at those Statues, and I'll know! But not while the old man's looking!")
    emperor_watches_the_sky(s)
    play_on(s)

    s.label('statues stays up here')
    s.move(LEADER, face(UP))
    s.say("KEFKA: Leave? NOW? Not before I've had a good look at those Statues!")
    s.move(LEADER, walk(UP, 1))
    play_on(s)

    s.label('statues before them')
    s.move(LEADER, face(UP))
    s.below = True
    s.ask(None, ("Throw a spell at them", 'statues throws'), ("Admire the view", 'statues waits'))
    s.label('statues waits')
    s.move(LEADER, walk(DOWN, 1))
    play_on(s)

    s.label('statues throws')
    s.when(LOOKING, 'statues throws unseen', False)
    s.move(GESTAHL, face(RIGHT))
    s.move(LEADER, face(DOWN), rest(2))
    s.when(CAUGHT, 'statues caught again')
    s.flag(CAUGHT)
    s.say("GESTAHL: Kefka! What are you doing there?")
    s.say("KEFKA: Admiring the view, my Emperor!")
    s.go('statues he looks away')
    s.label('statues caught again')
    s.say("GESTAHL: Kefka! Must you fidget?")
    s.say("KEFKA: It's such a LOVELY view, my Emperor!")
    s.label('statues he looks away')
    s.move(GESTAHL, face(LEFT), rest(4))
    s.move(LEADER, walk(DOWN, 1))
    s.say("KEFKA: Grrr… I'll have to wait till he's staring at the sky again!")
    emperor_watches_the_sky(s)
    play_on(s)

    s.label('statues throws unseen')
    s.move(GESTAHL, face(LEFT))
    s.move(LEADER, rest(3))
    s.say("KEFKA: Fire 3!")
    s.move(LEADER, pose(ARMS_UP), wait=False)
    s.do(SOUND, THROWN, FLASH, rig.RED, 0x78, HIS_FIRE)
    s.appears(HIS_FIRE)
    s.move(HIS_FIRE, RISES_FROM_HIM, speed(3), walk(UP, 3), wait=False)
    s.do(*SONG_VOLUME, 0x10, 0x10)
    s.until_done(HIS_FIRE)
    s.goes(HIS_FIRE)
    s.do(SOUND, 0x05)
    s.quarters(8)
    s.move(LEADER, face(UP), rest(6), face(LEFT), rest(5), face(RIGHT), rest(5), face(UP), rest(6))
    s.say("KEFKA: …Where'd it go?")
    s.quarters(3)
    s.move(LEADER, LAUGHS * 3, face(UP))
    s.say("KEFKA: Hee, hee… So THAT'S how they work!")
    s.move(GESTAHL, face(DOWN), rest(2), face(RIGHT))
    s.do(*SONG_VOLUME, 0x20, 0xFF)
    s.say("GESTAHL: What was that?")
    s.move(LEADER, face(DOWN), rest(2), pose(BOWS), rest(8))
    s.say("KEFKA: Nothing, my Emperor! Just the wind!")
    s.move(GESTAHL, rest(8), face(LEFT))
    s.say("GESTAHL: The wind! Soon even THAT will blow when I tell it to.")
    s.quarters(2)
    s.move(LEADER, face(LEFT), rest(10), face(UP), rest(10))
    s.below = False


# ---- as the original has it: Celes, the Emperor, Shadow ----

LOCKE, TERRA, EDGAR, CELES = 1, 0, 4, 6
CELES_COLOURS = 0
SHADOWS_NAME = 3                         # only his name is wanted: the original's words have it
# Its song, which it begins at 0xDD1E, is left out: New Continent goes on. Celes comes up last.
FROM_THE_ORIGINAL = ((0xDD22, 0xDD23), (0xDD31, 0xDD44), (0xDD4A, 0xDD84), (0xDD8A, 0xE075))
# Where each begins and where the Statues stand still again; whether it is to the left; and how the ground shakes
# meanwhile and afterwards: a little more every time.
SHAKES, LITTLE, MORE, MOST, NOT_AT_ALL = 0x58, 0xFD, 0xFE, 0xFF, 0
PUSHES = ((0xE112, 0xE12C, True, LITTLE, LITTLE), (0xE157, 0xE170, False, MORE, LITTLE),
          (0xE17E, 0xE197, True, MORE, MORE), (0xE1A4, 0xE1B6, False, MOST, MORE))
ITS_END = 0xE3D8


def as_it_was(s, original):
    s.do(SONG_DIES_AWAY, 0x40)
    s.quarters(5)
    s.do(SONG, NO_SONG)
    story_choice.narrate(s, "The Returners have fought their way across the Floating Continent.\f"
                            "There is nobody left between them and the Statues…")
    heroes(s, LOCKE, TERRA, EDGAR)
    s.do(0x7F, CELES, CELES, 0x40, CELES, CELES, LEVEL, CELES, KEFKAS_LEVEL, 0x37, CELES, CELES, 0x43, CELES, CELES_COLOURS,
         0x7F, SHADOWS_NAME, SHADOWS_NAME)
    flags(s, on=(0x300,), off=(SHADOW_THERE, 0x35F, 0x632, 0x1A6, 0x266, 0x127, SONG_HELD))
    s.map(CONTINENT, 60, 16, UP)
    s.do(0x41, LEADER)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 5))
    for start, end in FROM_THE_ORIGINAL:
        s.do(original[start:end])
    s.do(FIGHT, 0, AS_ON_THE_MAP, struct.pack('<H', WITH_EMPEROR))
    s.call(AFTER_A_BATTLE)
    at = 0xE078
    for n, (push, still, to_the_left, meanwhile, afterwards) in enumerate(PUSHES):
        s.do(original[at:push])
        at = still
        if n == 0:
            s.say("KEFKA: Nobody ignores ME! Move! MOVE!!")
        s.label('statues push %d' % n)
        s.do(*kefka_slots.order(SLOT, 0, to_the_left))
        s.when(NOT_PUSHED, 'statues pushed %d' % n, False)
        s.shout("KEFKA: PUSH! Down and to the %s!" % ('left' if to_the_left else 'right'), 6)
        s.go('statues push %d' % n)
        s.label('statues pushed %d' % n)
        s.do(SHAKES, meanwhile, original[push:still], SHAKES, afterwards)
    s.do(original[at:ITS_END], SHAKES, NOT_AT_ALL)


def world_breaks(s):
    flags(s, off=(SONG_HELD,))
    s.do(SONG, METAMORPHOSIS, 0xAD)
    s.do(0x6B, 0x03, 0x24, 8, 16, 0x40)     # the dark place of the original's, and its words
    s.do(0x48, 0x77, 0x48, 0xB5, 8, 0x59, 8, 0xB5, 32, SONG_DIES_AWAY, 0x80, 0x5A, 8, 0x5C)
    s.quarters(8)
    s.do(SONG, NO_SONG)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')


# ---- the chapter ----

def beginning(s, original):
    opens(s)
    s.label('statues chapter')
    story_choice.introduce(s, "Behind the Sealed Gate the Emperor and Kefka found the three Statues.\f"
                              "A whole continent tore loose from the earth and rose into the sky…")
    prepare(s, rig.NARSHE + rig.FACTORY + rig.LAST)
    s.do(LEVEL, KEFKA, KEFKAS_LEVEL)
    flags(s, off=SLOT.flags)
    is_well_again(s)
    make_yourself_useful(s)
    defence(s)
    missing_spell(s)
    s.label('statues as it was')
    as_it_was(s, original)
    world_breaks(s)
    LABELS.update(s.labels)


MAPS = (kefka_slots.Map(BEFORE_THEM, CONTINENT, 'statues open', people, SQUARES),)


# ---- the battles ----

# Those who come up the paths are the original's, but that Kefka gets nothing for them and cannot run:
# whoever has been met is off the path. And he is alone where the original has four: they strike as
# hard as one can bear for some three blows.
OWN_MISFIT, OWN_NINJA, OWN_WINGED, OWN_BEHEMOTH, OWN_DRAGON, OPENS_THE_SCENE, SPOT, EMPEROR = SLOT.monsters[:8]
ORIGINALS = {OWN_MISFIT: 164, OWN_NINJA: 3, OWN_WINGED: 216, OWN_BEHEMOTH: 32, OWN_DRAGON: 131}
EXPERIENCE, MONEY, TRAITS = 5, 6, 24    # in a monster's record
ATTACK, MAGIC_POWER, SPECIAL_ATTACK = 9, 15, 20
HALF_AS_MUCH_AGAIN = 0x21               # a special attack that does so
NOT_AS_HARD = {OWN_MISFIT: {ATTACK: 12}, OWN_NINJA: {ATTACK: 8, MAGIC_POWER: 1}, OWN_WINGED: {ATTACK: 10},
               OWN_BEHEMOTH: {ATTACK: 14, SPECIAL_ATTACK: HALF_AS_MUCH_AGAIN},
               OWN_DRAGON: {ATTACK: 20, SPECIAL_ATTACK: HALF_AS_MUCH_AGAIN}}
NO_RUNNING = 0x08                       # among the traits
DEFENCE = {                             # who is in them, and how they stand
    MISFITS: ((OWN_MISFIT, OWN_MISFIT), (0, 3, 0, 0x20, 0x40, 0x58, 0x40)),
    NINJAS: ((OWN_NINJA, OWN_NINJA), (0, 3, 0, 0x20, 0x40, 0x58, 0x40)),
    WINGED: ((OWN_WINGED, OWN_WINGED), (0, 3, 0, 0x18, 0x10, 0x58, 0x18)),
    BEHEMOTH: ((OWN_BEHEMOTH,), (3, 1, 0, 0x38, 0x28)),
    DRAGON: ((OWN_DRAGON,), (7, 1, 0, 0x28, 0x28)),
}

# With the Emperor: the original's scene in the parts that src/battle/kefka_statues.c counts, and where they begin in it.
# Its Kefka and its Emperor go by the numbers of others there.
WITH_EMPEROR, THE_ORIGINALS, HIS_SCENE, ITS_SCENE = 680, 393, SLOT.scenes[0], 30
PARTS = (0, 21), (21, 115), (115, 128), (128, 140), (140, 148), (148, 154), (154, 182)
THE_BOLT_FALLS = 148, 149, 150          # the steps in PARTS[5] that have only to do with the bolt
OLD_KEFKA, OLD_EMPEROR, KEFKA_HERE, EMPEROR_HERE = 0, 1, trials.KEFKA_FIGURES, 1
SPOTS = (40, 104), (112, 104), (184, 104)       # where the hand can point


def scene_step(kind, group=0, who=0, number=0, aim=0):
    return struct.pack('<5BxH', kind, group, who, False, aim, number)


END, SAYS, OPENS, CLOSES, READY, PLAYS, ACTS = 0, 2, 3, 4, 5, 6, 7
MORE_TO_THE_RIGHT, WAY_OFF = 236, 235   # texts of the original's


def put_scene(pack):
    first = struct.unpack_from('<H', pack.data('battle_scenes'), 2 * ITS_SCENE)[0]
    size, _ = pack.shape('scene_steps')

    def part(start, end):
        out = []
        for n in range(first + start, first + end):
            step = bytearray(pack.data('scene_steps')[n * size:(n + 1) * size])
            step[2] = {OLD_KEFKA: KEFKA_HERE, OLD_EMPEROR: EMPEROR_HERE}[step[2]]
            out.append(bytes(step))
        return out

    parts = [part(*one) for one in PARTS]
    parts[0] = parts[0][1:]
    parts[5] += [scene_step(READY), scene_step(ACTS, who=EMPEROR_HERE, number=52276), scene_step(PLAYS)]
    for bolt, text in ((52485, MORE_TO_THE_RIGHT), (52524, MORE_TO_THE_RIGHT), (52543, WAY_OFF)):
        ready, attack, falls = part(148, 151)
        parts.append([ready, attack, falls[:6] + struct.pack('<H', bolt), scene_step(PLAYS), scene_step(SAYS, number=text)])
    pack.put('battle_scenes', HIS_SCENE, struct.pack('<H', pack.shape('scene_steps')[1]))
    for steps in parts:
        pack.add('scene_steps', b''.join([scene_step(OPENS), *steps, scene_step(CLOSES), scene_step(END)]))


def battles_of_its_own(pack, english):
    """What it adds to the battles."""
    for number, original in ORIGINALS.items():
        record = list(trials.MONSTER.unpack(fights.element(pack, 'monster_records', original)))
        record[EXPERIENCE] = record[MONEY] = 0
        record[TRAITS] |= NO_RUNNING
        for place, value in NOT_AS_HARD[number].items():
            record[place] = value
        pack.put('monster_records', number, trials.MONSTER.pack(*record))
        trials.put_monster(pack, number, original)
        for name in ('monster_scripts', 'monster_names'):
            pack.put(name, number, fights.element(pack, name, original))
    for number, (monsters, places) in DEFENCE.items():
        trials.put_battle(pack, number, monsters, places, trials.SONG_GOES_ON)

    put_scene(pack)
    for number in (OPENS_THE_SCENE, SPOT):
        record = bytearray(fights.element(pack, 'monster_records', fights.EMPTY_ONE))
        record[20 + 16] |= fights.NAME_HIDDEN
        pack.put('monster_records', number, record)
        trials.put_monster(pack, number, fights.EMPTY_ONE)
    trials.put_script(pack, OPENS_THE_SCENE, (
        ((0xFB, 7, trials.ITSELF), fights.scene(HIS_SCENE), (0xF9, 1, 0, 0), (0xF5, 0, 1, 1), trials.END), (trials.END,)))
    trials.put_script(pack, SPOT, ((trials.END,), (trials.END,)))
    trials.put_battle(pack, WITH_EMPEROR, (OPENS_THE_SCENE, SPOT, SPOT, SPOT),
                      (0, 15, 0, 96, 48, *(dots for spot in SPOTS for dots in spot)), trials.SONG_GOES_ON, party=SLOT.people[0])
    people = bytearray(fights.element(pack, 'party_battles', 19))
    people[1] = 0                       # Kefka is listed
    people[6], people[16] = KEFKA_HERE, EMPEROR_HERE
    people[20] = SPOT - 0x100           # a script in which he does nothing
    pack.put('party_battles', SLOT.people[0], people)
    if english:
        pack.put('monster_names', EMPEROR, words.menu_codes('Gestahl', 'us', words.NAME_BLANK).ljust(trials.NAME_LETTERS, b'\xff'))
