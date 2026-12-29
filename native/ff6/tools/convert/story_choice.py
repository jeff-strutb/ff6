"""story_choice.py: whose story a game that was won goes on with.

When such a game is loaded a moogle stands between who leads its party and Kefka, as he does where the party splits up.
The one goes on with the saved game. The other has a list of the chapters of his story, each opens once the one
before it, or it itself, has been played to its end. What the commands do is in src/field/story_choice.c.
"""
import struct

from .event_writer import CAMERA, DOWN, DOWN_LEFT, DOWN_RIGHT, LEADER, NEW_LINE, face, speed, words, CHOICE as ANSWER
from .kefka_common import (CHOICE, IS_KEFKA, IS_MOOGLE, IS_SOLDIER, NO_BATTLES, NO_DASH, NO_MENU, NO_SONG, PRESENT, SONG,
                           arrive, fade_in, fade_out, play_on)

# Two more bits in chapters.sav mark stops within the Gate without completing it.
GATE, CELL_REACHED, THAMASA_REACHED = 3, 4, 5

CROWN, DOMA, FACTORY, STATUES, WORLD_FALLS, JUDGMENT, FIGARO, NARSHE = 1, 0, 2, 6, 7, 8, 9, 10
# In the order of the story: the answer, its script, the number it is kept under, which never changes (src/system/chapters.h),
# and those of the chapters of which one opens it. Figaro and Narshe came later: nobody has to go back for them.
CHAPTERS = (('The Slave Crown', 'crown', CROWN, ()), ('Figaro Castle', 'figaro chapter', FIGARO, (CROWN,)),
            ('The Poisoning of Doma', 'kefka', DOMA, (CROWN, FIGARO)),
            ('The Battle of Narshe', 'narshe chapter', NARSHE, (DOMA,)),
            ('The Magitek Factory', 'factory chapter', FACTORY, (DOMA, NARSHE)),
            ('The Sealed Gate', 'gate menu', GATE, (FACTORY,)),
            ('The Three Statues', 'statues chapter', STATUES, (GATE,)),
            ('The Day the World Fell', 'world falls', WORLD_FALLS, (STATUES,)),
            ('Life… Dreams… Hope…', 'judgment chapter', JUDGMENT, (WORLD_FALLS,)))
CHAPTERS_WON = 0xE1                     # event flags, one for each
ALWAYS_OPEN = 0x8000
CHOOSE_A_SCENARIO = 2956                # the moogle's words where the party splits up

THE_LEAD, KEFKA_HERE = 0x10, 0x11
PEOPLE = (5, 8, IS_SOLDIER, DOWN, 'the lead'), (11, 8, IS_KEFKA, DOWN, 'kefka\'s story')
MOOGLE, MOOGLE_RECORD = 0x0A, 0x0A
CHARACTERS = 16
A_GAME_WAS_LOADED = 0x2FF


def nobody(s):
    """Nobody is left of a party that was there."""
    for who in range(CHARACTERS):
        s.do(0x3F, who, 0, 0x3E, who)


def leads(s, who, name, figures, picture):
    """A party of one."""
    s.do(0x45, 0x7F, who, name, 0x40, who, figures, 0x3D, who, 0x3F, who, 1, 0x37, who, picture[0],
         0x43, who, picture[1], 0x3C, who, 0xFF, 0xFF, 0xFF, 0x46, 1, 0x45, 0x47)


def choice(s, new_games):
    """new_games: where the game's own scripts go on when no saved game was chosen, for each of its two load menus."""
    for menu, new_game in new_games.items():
        s.label('after the menu at %05X' % menu)
        s.when(A_GAME_WAS_LOADED, new_game, False)
        s.go('loaded')
    s.label('loaded')
    s.do(0x6E)
    s.to('choice')
    s.label('goes on')
    s.do(0xAC)
    s.back()

    s.label('choice')
    nobody(s)
    leads(s, MOOGLE, MOOGLE_RECORD, MOOGLE_RECORD, IS_MOOGLE)
    for number in (NO_MENU, NO_BATTLES, NO_DASH, PRESENT):
        s.flag(number)
    s.do(0xF2, 0x80)
    arrive(s, CHOICE, 8, 6, DOWN)
    fade_in(s)
    s.quarters(2)
    s.say(CHOOSE_A_SCENARIO)
    play_on(s)

    s.label('choice opens')
    s.do(0x6F, THE_LEAD)
    s.back()

    s.label('the lead')
    introduce(s, "Kefka rules a ruined world from his tower.\n"
                 "The heroes who are left have come to end it…", THE_LEAD, KEFKA_HERE, DOWN_LEFT)
    s.do(0x9F)
    s.go('goes on')

    s.label('kefka\'s story')
    s.do(0x9E, struct.pack('<H', CHAPTERS_WON))
    chapters(s)
    s.label('stays')
    s.back()

    s.label('back to the choice')
    s.do(0x6E)
    s.to('choice')
    s.do(0x66)                          # the title, if the saved game is no more


def introduce(s, text, who=KEFKA_HERE, other=THE_LEAD, way=DOWN_RIGHT):
    """As where the party splits up: the others are gone, who was chosen slides to the middle and up, and his story is
    told under him."""
    s.do(0x42, other, 0x42, LEADER, 0x38)
    s.move(who, face(DOWN))
    s.move(CAMERA, speed(1), way * 3)
    s.below = s.bare = True
    s.say(text)
    s.below = s.bare = False
    fade_out(s)
    s.do(0x42, who, 0x39)
    if who == KEFKA_HERE:
        s.do(SONG, NO_SONG)             # or a chapter that opens with the song the last one closed with would be silent


def narrate(s, text):
    """The same in the middle of a chapter."""
    fade_out(s)
    s.map(CHOICE, 8, 6, DOWN)
    s.do(0x42, THE_LEAD, 0x42, KEFKA_HERE, 0x42, LEADER)
    tells(s, text)


def tells(s, text):
    fade_in(s)
    s.bare = True
    s.say(text)
    s.bare = False
    fade_out(s)


def chapters(s):
    """A row for each, and the way out."""
    masks = struct.pack('<%dH' % len(CHAPTERS), *(sum(1 << one for one in (number, *before)) if before else ALWAYS_OPEN
                                                  for _, _, number, before in CHAPTERS))
    header = bytes((0x17, 0x18, CHAPTERS_WON)) + masks      # DialogOpenMessage
    answers = [chapter[:2] for chapter in CHAPTERS] + [('(Never mind)', 'stays')]
    lines = [ANSWER + words.codes(' ' + title, 'us') for title, _ in answers]
    s.do(0x4B, s.window(s.message(header + NEW_LINE.join(lines))), 0xB6)
    for _, label in answers:
        s.to(label)
