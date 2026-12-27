"""kefka_thamasa.py: the fourth chapter's last part: Thamasa, Shadow at the Sealed Gate, and the floating continent.

Thamasa is the original's, command for command, but for the battle with General Leo, which is played from the other
side (kefka_battles.py). So are the Emperor's words at the Gate and on the continent. Between them is what became of
Shadow, whom the heroes find there later on.
"""
from . import kefka_battles as fights, story_choice
from .event_writer import CAMERA, DOWN, LEADER, LEFT, RIGHT, SHOW, UP, face, pose, put, rest, speed, walk
from .kefka_common import KNEELS, SHOCKED, SOUND, fade_in, fade_out
from .kefka_gate import (AT_ONCE, KEFKAS_LEVEL, LEVEL, LOCKE, PICTURES, RELM, SHADOW, STRAGO, TERRA, THE_GATE, fight, flags,
                         heroes, kefka_leads)

LEOS_RECORD = 0x0E
KEFKA_THERE, GESTAHL = 0x16, 0x19       # among the people of the Gate's map
LIES_THERE = 0x28
CHAPTER = story_choice.GATE


def beginning(s, original):
    story_choice.narrate(s, "The Espers have fled to a village called Thamasa. General Leo and the heroes have gone there to "
                            "make peace.\fThe Emperor has sent Kefka after them, to bring him something else…")
    burning(s, original)
    general_leo(s, original)
    shadow(s)
    the_end(s, original)


def burning(s, original):
    heroes(s, TERRA, LOCKE, STRAGO, RELM)
    # What the original has set by now. 0x51F, 0x501: those who made peace; 0x51D: the Armor; 0x51E: the wounded;
    # 0x5F7: Magicite; 0x9B, 0xA4: how far the story is there.
    flags(s, on=(0x51F, 0x501), off=(0x51B, 0x51D, 0x51E, 0x5F7, 0x9B, 0xA4))
    s.do(original[0x1F8D1:0x1F8E8])     # the map, its song, and who is there
    s.do(0x38)
    s.move(CAMERA, speed(4), walk(RIGHT, 2))
    for who, x, y, facing in ((STRAGO, 25, 31, UP), (RELM, 27, 31, UP), (LOCKE, 27, 29, RIGHT), (TERRA, 25, 30, UP),
                              (0x11, 28, 29, LEFT), (0x13, 23, 28, RIGHT)):
        s.move(who, put(x, y), face(facing))
    s.do(0x59, 2, 0x5C)
    s.quarters(4)
    s.do(original[0x1F9C3:0x1FF1C])     # the peace, and what he does to it


def general_leo(s, original):
    s.do(original[0x1FF1C:0x1FF3F])     # nobody is left but the General
    s.do(LEVEL, LEOS_RECORD, KEFKAS_LEVEL)
    s.do(original[0x1FF3F:0x1FF6F])
    s.do(0x3B, 0x78, LEADER)
    s.move(LEADER, face(UP), rest(6), speed(2), walk(RIGHT, 2), walk(UP, 3), face(UP))
    s.do(0x36, LEADER)
    s.do(original[0x1FFF4:0x1FFFF])
    fight(s, fights.WITH_LEO)
    s.do(original[0x2001F:0x204C0])     # the Espers fly in, and he has his Magicite


def shadow(s):
    s.do(0xF2, 0x40)
    s.quarters(6)
    story_choice.narrate(s, "The heroes bury General Leo. The gate stands open, and nobody is left to guard it.\f"
                            "But somebody has followed Kefka from Thamasa…")
    kefka_leads(s)
    picture, palette = PICTURES[SHADOW]
    flags(s, off=(0x468, 0x46E, 0x46F, 0x470, 0x3FB, 0x3FF, 0x4FE))
    s.do(0x7F, SHADOW, SHADOW, 0x40, SHADOW, SHADOW, LEVEL, SHADOW, KEFKAS_LEVEL)
    s.map(THE_GATE, 8, 14, UP)
    s.do(0xF0, 0x39)
    s.do(0x3D, SHADOW, 0x37, SHADOW, picture, 0x43, SHADOW, palette)
    stand_there(s)
    s.move(SHADOW, put(8, 23), face(UP))
    fade_in(s)
    s.quarters(3)
    s.move(GESTAHL, face(DOWN), rest(6))
    s.say("GESTAHL: Kefka! We are not alone…")
    s.do(0x41, SHADOW, 0x78, SHADOW)
    s.move(SHADOW, speed(2), walk(UP, 4))
    s.move(KEFKA_THERE, face(DOWN), rest(4))
    s.quarters(3)
    s.say("SHADOW: Your men tried to kill me…")
    s.move(GESTAHL, face(LEFT), rest(6), face(DOWN))
    s.say("SHADOW: I did my job. Is this how the Empire pays?")
    s.move(KEFKA_THERE, face(RIGHT), rest(8), face(DOWN))
    s.say("GESTAHL: You have your money, assassin! What more do you want?")
    s.quarters(3)
    s.say("SHADOW: My dog was hurt.")
    s.move(SHADOW, rest(10))
    s.say("KEFKA: Your DOG!? Too bad they missed YOU!")
    s.move(SHADOW, speed(4), walk(UP, 1), wait=False)
    s.move(KEFKA_THERE, pose(SHOCKED), rest(3))
    s.do(SOUND, 0xBB)
    fade_out(s)
    fight(s, fights.WITH_SHADOW)
    # The map is as it was when they came: they have to be put where they stand once more.
    stand_there(s)
    s.do(0x3D, SHADOW, 0x78, SHADOW)
    s.move(SHADOW, put(8, 19), pose(LIES_THERE))
    s.do(0x41, SHADOW)
    fade_in(s)
    s.quarters(5)
    s.move(KEFKA_THERE, face(DOWN), rest(6))
    s.say("KEFKA: I fear you've outlived your usefulness……")
    s.move(GESTAHL, face(DOWN), rest(8))
    s.say("GESTAHL: Is he dead?")
    s.move(KEFKA_THERE, face(RIGHT), rest(3))
    s.move(KEFKA_THERE, face(DOWN), rest(12))
    s.say("KEFKA: He will be soon enough!")
    s.move(KEFKA_THERE, face(UP), rest(8))
    s.quarters(3)
    fade_out(s)


def stand_there(s):
    s.do(0x38, 0x42, LEADER)
    for who, x, y in ((GESTAHL, 8, 16), (KEFKA_THERE, 7, 17)):
        s.do(0x3D, who, 0x78, who)
        s.move(who, put(x, y), face(UP))
        s.do(0x41, who)
    s.move(CAMERA, put(8, 16))


def the_end(s, original):
    """The original's own, with Shadow where they left him."""
    s.do(original[0x05B05:0x05B2C], 0x42, LEADER)
    s.do(0x3D, SHADOW, 0x78, SHADOW)
    s.move(SHADOW, put(8, 19), pose(LIES_THERE))
    s.do(0x41, SHADOW)
    s.do(original[0x05B2C:0x05B6E])
    s.do(0x42, SHADOW, 0x3E, SHADOW)
    flags(s, on=(0x300, 0x35E, 0x35F, 0x632))
    s.do(original[0x05BCC:0x05D1C])     # the land rises, and the Emperor has what he wanted
    s.quarters(8)
    s.do(0x5A, 4, 0x5C, 0xF2, 0x80)
    s.quarters(8)
    s.do(0x76, CHAPTER)
    s.go('back to the choice')
