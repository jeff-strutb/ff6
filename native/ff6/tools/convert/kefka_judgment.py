"""kefka_judgment.py: Life… Dreams… Hope….

A year after the world fell. Kefka has everything, and finds out from his lookouts that people go on living in it. He
turns the Light of Judgment on whoever offends him (src/world/kefka_light.c), and South Figaro is built up again after
he has burned it twice. Then the heroes come, those of the player's own saved game, and he sees to it himself that they are entertained:
three battles in the tower and the last one are fought from his side (kefka_judgment_battles.py). What he says at the
top of the tower is the original's, command for command.

One of the lookouts is the man whom the original has in Tzen: "I was on lookout duty for Kefka… But I lost my nerve…"
"""
import struct

from . import kefka_judgment_battles as fights, kefka_slots, story_choice
from .event_writer import CAMERA, DOWN, LEADER, LEFT, RIGHT, UP, UP_RIGHT, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, KEFKA, LAUGHS, NO_SONG, NOTHING, PRESENT, SONG, SONG_DIES_AWAY,
                           SONG_HELD, STARTS, arrive, fade_in, fade_out)
from .kefka_gate import AS_ON_THE_MAP, FIGHT, LEVEL, flags, prepare
from .kefka_study import LAYER_BYTES
from .kefka_wreck import NO_LAYER

SLOT = kefka_slots.JUDGMENT
CHAPTER = story_choice.JUDGMENT
KEFKAS_LEVEL, LEVEL_OF_THE_FOUR = 71, 45

# ---- what the engine is asked for (src/battle/kefka_judgment.h) ----

PARTY_TAKE, PARTY_RESTS, PARTY_COMES = range(3)
ALL_THREE = 0


def order(s, n, value=0):
    s.do(*kefka_slots.order(SLOT, n, value))


# ---- maps ----

SUMMIT, OF_INFERNO, OF_GUARDIAN, OF_ATMA = SLOT.maps[:4]
TOP_OF_THE_TOWER, SUMMIT_OPENS = 336, 0x0F28D
LOOKOUT, STATUES, OTHER_LOOKOUT = 0x10, range(0x11, 0x15), 0x15
IS_LOOKOUT, IS_OTHER_LOOKOUT = (0x36, 1), (0x18, 1)
# The one way up to the platform before his throne is in the middle; the heroes come by it too.
HIS_PLACE, COMES_UP, STANDS, OTHER_STANDS = (15, 13), (15, 27), (14, 20), (16, 20)
# Below the picture, and neither where the other one ends his way down: he would never get there.
WAITS, OTHER_WAITS = (15, 29), (15, 30)
STILL = [0] * 14                        # the rest of a map object that is nothing special


def of_the_original(number, *more):
    """The people of one of the original's maps, all but the sparks that are there after a battle."""
    def people(pack, row):
        first, end = struct.unpack_from('<2H', pack.data('map_object_starts'), 2 * number)
        there = [row.unpack_from(pack.data('map_objects'), n * row.size) for n in range(first, end)]
        return [(one[0] if one[18] else NOTHING, PRESENT, *one[2:]) for one in there if one[4] != SPARKS] + list(more)
    return people


SPARKS = 0x6F


def on_the_summit(pack, row):
    first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * TOP_OF_THE_TOWER)[0]
    statues = [row.unpack_from(pack.data('map_objects'), (first + n) * row.size) for n in range(1, 1 + len(STATUES))]

    def man(picture, at):
        return (NOTHING, PRESENT, *at, *picture, 2, 0, UP, *STILL)
    return [man(IS_LOOKOUT, WAITS), *((NOTHING, PRESENT, *one[2:]) for one in statues), man(IS_OTHER_LOOKOUT, OTHER_WAITS)]


def without_the_beam(pack, record):
    """The third layer is what is seen in the beam of the original's scene; without that it would lie over everything."""
    record = bytearray(record)
    struct.pack_into('<H', record, 2 * LAYER_BYTES, NO_LAYER)
    return record


MAPS = (
    kefka_slots.Map(SUMMIT, TOP_OF_THE_TOWER, SUMMIT_OPENS, on_the_summit, (), without_the_beam),
    kefka_slots.Map(OF_INFERNO, 410, NOTHING, of_the_original(410)),
    kefka_slots.Map(OF_GUARDIAN, 291, 0x211D2, of_the_original(291)),
    kefka_slots.Map(OF_ATMA, 331, NOTHING, of_the_original(331)),
)

# ---- music ----

LAST_DUNGEON, FANATICS, DARK_WORLD, DAY_AFTER = 0x4E, 0x4D, 0x4F, 0x34
SONG_AT = 0xEF                          # with a volume
SOFT, HARDLY, CLEARER, FULL = 0x80, 0x38, 0x80, 0xFF
SONG_VOLUME = 0xF6, 0x81                # over a time, to a volume: for a song that plays already

# ---- the light ----

STRUCK_IT, STRUCK_A_TOWN = SLOT.flags[15:17]            # kefka_light.c sets them
WORLD_OF_RUIN, IN_THE_AIR, THE_LIGHT = 1, 0x01, 0xF2
TOWER = 137, 197                        # on the ruined world
MARANDA, SOUTH_FIGARO, TZEN = range(3)  # in the list of kefka_light.c


def light(s, town, here, song_goes_on=False):
    """The player looks for a town, from the tower on. Afterwards the summit is there, in the dark."""
    fade_out(s)
    s.do(0x6B, struct.pack('<H', WORLD_OF_RUIN | 0x400), *TOWER, IN_THE_AIR, THE_LIGHT, town, song_goes_on)
    s.do(0xD3, struct.pack('<H', SUMMIT | DOWN << 12), *HIS_PLACE, 0xC0)
    s.do(0x41, LEADER)
    on_the_top(s, *here)


def on_the_top(s, *here):
    """The view, and who stands before him already. The others are not there."""
    s.do(0x38)
    s.move(CAMERA, speed(5), walk(DOWN, 2))
    for who, place in ((LOOKOUT, STANDS), (OTHER_LOOKOUT, OTHER_STANDS)):
        if who in here:
            s.move(who, put(*place), face(UP))


def to_the_top(s, *here):
    fade_out(s)
    arrive(s, SUMMIT, *HIS_PLACE, DOWN)
    on_the_top(s, *here)


def aside(who):
    """His side of the platform, and how he gets back from it."""
    return (LEFT, RIGHT) if who == LOOKOUT else (RIGHT, LEFT)


HEIGHT = COMES_UP[1] - STANDS[1]


def comes_up(s, who, wait=True, quick=3, behind=0):
    """By the way in the middle, so many turns behind another."""
    s.move(who, put(*COMES_UP), rest(behind) if behind else b'', speed(quick), walk(UP, HEIGHT), walk(aside(who)[0], 1),
           face(UP), wait=wait)


def goes_down(s, who, wait=True, quick=2):
    s.move(who, speed(quick), walk(aside(who)[1], 1), walk(DOWN, HEIGHT), wait=wait)


def says(s, *lines):
    for line in lines:
        s.say(line)


def strike(s, town, report, here, song=None, song_goes_on=False):
    """Until he has struck the town that was reported. A song that broke off begins again after a miss."""
    again, struck, other = s.own_label(), s.own_label(), s.own_label()
    s.label(again)
    light(s, town, here, song_goes_on)
    fade_in(s)
    s.when(STRUCK_IT, struck)
    s.quarters(2)
    if song:
        s.do(SONG_AT, *song)
    s.when(STRUCK_A_TOWN, other)
    s.say("KEFKA: Missed! Who moved that town!?")
    s.move(here[-1], STARTS, face(UP))
    s.say(report)
    s.go(again)
    s.label(other)
    s.say("KEFKA: Not THAT one!\n…Oh, well.")
    s.say(report)
    s.go(again)
    s.label(struck)


def laughs(s, times=3):
    s.move(LEADER, LAUGHS * times, face(DOWN))


def offended(s):
    s.move(LEADER, pose(0x16), rest(4), face(DOWN))


def turns_to_the_world(s):
    s.move(LEADER, face(UP), rest(4))


def lookouts(s):
    both = LOOKOUT, OTHER_LOOKOUT
    to_the_top(s)
    s.do(SONG, FANATICS)
    fade_in(s)
    s.quarters(4)
    comes_up(s, LOOKOUT, wait=False)
    comes_up(s, OTHER_LOOKOUT, behind=6)
    s.until_done(LOOKOUT)
    says(s, "LOOKOUT: Sir! We've been keeping an eye on the towns, just as you ordered!",
         "KEFKA: And they're all praying to me!",
         "LOOKOUT: Yes, Sir. Some of them have built a whole tower to do it in.",
         "KEFKA: They do that every day! I want to hear about the ones who DON'T!")
    s.move(LOOKOUT, face(RIGHT), rest(4))
    s.move(OTHER_LOOKOUT, face(LEFT), rest(4), face(UP))
    s.move(LOOKOUT, face(UP), rest(2))
    s.say("LOOKOUT: There's a man in Maranda, Sir… He put a feather in his hair and hopped around the square.\f"
          "Everybody laughed.")
    offended(s)
    says(s, "KEFKA: I do NOT hop!", "LOOKOUT: No, Sir!")
    maranda = ("LOOKOUT: Maranda is far to the west, Sir, at the end of a narrow strip of land. "
               "There's sand just south of it.")
    s.say(maranda)
    s.do(SONG_DIES_AWAY, 0x40)
    s.move(LEADER, face(UP), rest(8))
    s.say("KEFKA: Let's see… Hold still, little town!")
    s.flag(SONG_HELD)
    s.do(SONG_AT, DARK_WORLD, SOFT)
    s.bare = True
    s.say("Move the light with the Control Pad.\nHold down the A Button to burn what is under it.")
    s.bare = False
    strike(s, MARANDA, maranda, both, (DARK_WORLD, SOFT))
    s.quarters(4)
    s.do(SONG_AT, DARK_WORLD, SOFT)
    s.say("KEFKA: There!\n…I don't hear anybody laughing!")
    laughs(s)
    s.move(LOOKOUT, STARTS, face(UP))
    says(s, "LOOKOUT: Th…there were people in those houses, Sir.",
         "KEFKA: Of course there were! Where's the fun in burning EMPTY ones!?\n…Next!")
    s.move(OTHER_LOOKOUT, face(LEFT), rest(3), face(UP))
    says(s, "LOOKOUT: South Figaro, Sir. When the light goes by, everybody gets down on his knees.\f"
            "There they didn't even look up.",
         "KEFKA: They didn't look UP!?\nWhat could they have to look at that's better than ME!?",
         "LOOKOUT: They were mending a boat, Sir.")
    south_figaro = "LOOKOUT: It's far to the north, Sir, across the sea. By the shore, to the east of the great desert."
    s.say(south_figaro)
    turns_to_the_world(s)
    strike(s, SOUTH_FIGARO, south_figaro, both, (DARK_WORLD, SOFT))
    s.quarters(4)
    s.do(SONG_AT, DARK_WORLD, SOFT)
    s.say("KEFKA: They're looking up NOW!")
    laughs(s)
    s.move(LOOKOUT, face(DOWN), rest(6), face(UP))
    says(s, "LOOKOUT: Sir… May I go below?\nI don't feel well…",
         "KEFKA: Nobody feels well! That's what I made this world FOR!")
    s.move(LOOKOUT, face(DOWN), rest(6))
    s.quarters(2)


def the_other_alone(s):
    here = OTHER_LOOKOUT,
    to_the_top(s)
    fade_in(s)
    s.quarters(2)
    comes_up(s, OTHER_LOOKOUT, quick=2)
    s.move(LEADER, face(LEFT), rest(4), face(DOWN))
    says(s, "KEFKA: There were two of you yesterday!",
         "LOOKOUT: He… He lost his nerve, Sir. He ran away in the night. Somebody saw him in Tzen.",
         "KEFKA: And they took him IN!?")
    tzen = "LOOKOUT: It isn't far, Sir. Just north of the tower, at the foot of the mountains."
    says(s, tzen, "KEFKA: Then let's all wave good-bye to him!")
    turns_to_the_world(s)
    strike(s, TZEN, tzen, here, (DARK_WORLD, SOFT))
    s.quarters(4)
    s.do(SONG_AT, DARK_WORLD, SOFT)
    s.say("KEFKA: Did I get him?")
    s.move(OTHER_LOOKOUT, face(DOWN), rest(6), face(UP))
    says(s, "LOOKOUT: I can't tell, Sir.\nThere's too much smoke…",
         "KEFKA: Hmph! If he's alive, he can tell everybody what it was like!")
    laughs(s)
    s.do(SONG_DIES_AWAY, 0x60)
    goes_down(s, OTHER_LOOKOUT)


def rebuilding(s):
    """South Figaro once more, and then not again. What is heard there comes up to him, a little clearer each time."""
    here = OTHER_LOOKOUT,
    where = "LOOKOUT: South Figaro, Sir. Far to the north, by the shore, to the east of the great desert."
    to_the_top(s)
    fade_in(s)
    s.quarters(3)
    comes_up(s, OTHER_LOOKOUT, quick=2)
    s.quarters(1)
    s.say("LOOKOUT: It's South Figaro, Sir…")
    s.do(SONG_AT, DAY_AFTER, HARDLY)
    s.quarters(3)
    s.say("LOOKOUT: They're rebuilding, Sir…")
    offended(s)
    says(s, "KEFKA: Rebuilding!?\nI burned that town YESTERDAY!",
         "LOOKOUT: They began before the ashes were cold, Sir.")
    s.do(*SONG_VOLUME, 0x60, CLEARER)
    turns_to_the_world(s)
    strike(s, SOUTH_FIGARO, where, here, song_goes_on=True)
    s.quarters(4)
    s.say("KEFKA: There! Let them rebuild THAT!")
    laughs(s, 2)
    s.move(LEADER, rest(6), face(LEFT), rest(4), face(RIGHT), rest(4), face(DOWN))      # it still plays
    s.quarters(2)
    goes_down(s, OTHER_LOOKOUT)

    to_the_top(s)
    s.do(*SONG_VOLUME, 0x40, FULL)
    fade_in(s)
    s.quarters(6)
    comes_up(s, OTHER_LOOKOUT, quick=1)
    s.quarters(3)
    says(s, "LOOKOUT: South Figaro, Sir…",
         "LOOKOUT: There's a man down there. He says you can burn the town down 100 times…\f"
         "They'll rebuild it 100 times.")
    s.quarters(8)
    s.move(LEADER, face(LEFT), rest(10), face(UP))
    s.quarters(8)
    s.move(OTHER_LOOKOUT, face(DOWN), rest(4))
    goes_down(s, OTHER_LOOKOUT, quick=1)
    s.do(SONG_DIES_AWAY, 0x80)
    s.quarters(6)
    s.flag(SONG_HELD, False)


# ---- suitable entertainment ----

THE_FOUR = ((0, 0, 2), (6, 6, 0), (1, 1, 1), (4, 4, 0))        # Terra, Celes, Locke, Edgar: picture and palette
HEROES = range(14)


def heroes_set_out(s):
    """Those of the saved game, rested. The four are there in case it has too few; src/battle/kefka_judgment.c, which
    decides that, gives them arms and magic."""
    for who, picture, palette in THE_FOUR:
        s.do(0x7F, who, who, 0x40, who, who, LEVEL, who, LEVEL_OF_THE_FOUR, 0x37, who, picture, 0x43, who, palette)
    order(s, PARTY_TAKE)
    for who in HEROES:
        s.do(0x8B, who, 0x7F, 0x8C, who, 0x7F)


def his_battle(s, battle, how=AS_ON_THE_MAP):
    s.do(FIGHT, 0, how, struct.pack('<H', battle))
    s.call(AFTER_A_BATTLE)
    order(s, PARTY_RESTS)


def party_comes(s, which):
    story_choice.nobody(s)
    order(s, PARTY_COMES, which)
    s.do(0x46, 1, 0x45, 0x47, 0x39)


def they_go_on(s, *moves):
    """Past what they have beaten, until it is dark."""
    fade_in(s)
    s.move(LEADER, rest(5), speed(2), *moves, wait=False)
    s.quarters(4)
    fade_out(s)
    s.until_done(LEADER)


def back_to_him(s, *here):
    """The tower's song goes on up here too."""
    prepare_him(s)
    s.flag(SONG_HELD)
    to_the_top(s, *here)
    fade_in(s)


def entertainment(s, original):
    here = OTHER_LOOKOUT,
    to_the_top(s)
    s.do(SONG, FANATICS)
    fade_in(s)
    s.quarters(3)
    comes_up(s, OTHER_LOOKOUT, quick=4)
    says(s, "LOOKOUT: Sir! An airship!\nIt's coming straight for the tower!")
    s.move(LEADER, face(DOWN), rest(4))
    says(s, "KEFKA: At last! What took them so long!?")
    s.move(OTHER_LOOKOUT, face(DOWN), rest(5), face(UP))
    s.do(SONG, LAST_DUNGEON)
    s.flag(SONG_HELD)
    says(s, "LOOKOUT: They're jumping, Sir! In three parties! What do we do!?",
         "KEFKA: They've come all this way to see me! We can't let our friends be bored, now, can we?",
         "LOOKOUT: Sh…shall I call the guards?",
         "KEFKA: What guards!? I'll see to it MYSELF!")
    laughs(s)

    # Up the stairs, as far as where Inferno jumps down in the original, and on past it.
    fade_out(s)
    party_comes(s, 1)
    arrive(s, OF_INFERNO, 27, 21, RIGHT)
    fade_in(s)
    s.move(LEADER, speed(2), UP_RIGHT * 3, walk(RIGHT, 1))
    s.do(original[0x21878:0x218A3])
    his_battle(s, fights.INFERNO)
    s.do(0x42, 0x10)
    they_go_on(s, walk(RIGHT, 4))

    back_to_him(s, *here)
    says(s, "KEFKA: They went right THROUGH it!",
         "LOOKOUT: The second party's at the old gate, Sir. The one from Vector.",
         "KEFKA: Then they won't get far! Nobody has ever gotten past THAT thing!")

    fade_out(s)
    party_comes(s, 2)
    arrive(s, OF_GUARDIAN, 12, 15, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 1))
    s.do(original[0x2182D:0x2184A])
    his_battle(s, fights.GUARDIAN)
    s.do(*(byte for part in range(0x10, 0x19) for byte in (0x42, part)), 0x45)
    they_go_on(s, walk(UP, 5))

    back_to_him(s)
    s.quarters(3)
    says(s, "KEFKA: Useless heap of scrap!\nYou there! Where's the third party?")
    s.move(LEADER, rest(6), face(LEFT), rest(5), face(RIGHT), rest(5), face(DOWN), rest(3))
    s.quarters(4)
    says(s, "KEFKA: Hmph! So he's run off, too!\nWho needs him!? I've still got the best one!")

    # Atma is in the first of three cells, and there is nothing to be seen of the way there but the hall before them.
    fade_out(s)
    party_comes(s, 3)
    arrive(s, OF_ATMA, 81, 59, UP)
    fade_in(s)
    s.move(LEADER, speed(3), walk(UP, 2), walk(LEFT, 5), speed(2), walk(UP, 5))
    s.quarters(2)
    his_battle(s, fights.ATMA)
    s.do(0x42, 0x10)
    they_go_on(s, walk(DOWN, 5), walk(RIGHT, 5))

    back_to_him(s)
    s.quarters(3)
    says(s, "KEFKA: All right! ALL right!\nLet them come up!")
    turns_to_the_world(s)
    s.quarters(3)
    s.do(SONG_DIES_AWAY, 0x40)
    s.quarters(6)


# ---- the top of the tower ----

WELCOME, WITHOUT_TERRA, TERRA_CALLED, FRONT_ROW_SAID, CHANGES, CHANGES_END = (
    0x0057D, 0x00E89, 0x00E8F, 0x00F48, 0x00F4F, 0x00F6D)
TERRA_THERE = 0x2F0


def welcome(s, original):
    """All of it, but for the menu in which the player puts his party in order; here he is on the other side. In the
    original only the scene in which Terra comes flying ends with the front-row seat. Here he always promises it."""
    if (original[WITHOUT_TERRA:TERRA_CALLED] != bytes.fromhex('c0f0824b0f00')
            or original[FRONT_ROW_SAID:CHANGES] != bytes.fromhex('4bcacb9df00096')):
        raise ValueError('the scene at the top of the tower is not what it was')
    fade_out(s)
    party_comes(s, ALL_THREE)
    s.do(original[WELCOME:WITHOUT_TERRA])
    s.when(TERRA_THERE, 'front row')
    s.do(original[TERRA_CALLED:FRONT_ROW_SAID])
    s.label('front row')
    s.do(original[FRONT_ROW_SAID:FRONT_ROW_SAID + 3])
    s.do(SONG, NO_SONG)
    s.do(original[CHANGES:CHANGES_END])


def last_battle(s):
    """Its first background is the original's, and the song's parts hang on those that follow. Nothing is heard after it."""
    s.flag(SONG_HELD)
    s.do(FIGHT, 0, FIRST_BACKGROUND, struct.pack('<H', fights.STAGE_1))
    s.call(AFTER_A_BATTLE)
    s.do(0x39)
    s.flag(SONG_HELD, False)


FIRST_BACKGROUND, LAST_BACKGROUND = 0x33, 0x36


def prepare_him(s):
    prepare(s, ())
    s.do(LEVEL, KEFKA, KEFKAS_LEVEL)


def beginning(s, original):
    s.label('judgment chapter')
    story_choice.introduce(s, "A year has gone by since the world fell apart. From the top of his tower, Kefka looks "
                              "down on what's left of it…")
    s.label('tower begins')
    prepare_him(s)
    flags(s, off=SLOT.flags)
    lookouts(s)
    s.label('he has fled')
    the_other_alone(s)
    s.label('they rebuild')
    rebuilding(s)
    s.label('they come')
    heroes_set_out(s)
    entertainment(s, original)
    s.label('welcome, friends')
    welcome(s, original)
    last_battle(s)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')


def battles_of_its_own(pack, english):
    fights.build(pack, english)
