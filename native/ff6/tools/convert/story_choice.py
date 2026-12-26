"""story_choice.py: whose story a game that was won goes on with.

When such a game is loaded a moogle stands between who leads its party and Kefka, as he does where the party splits up.
The one goes on with the saved game. The other has a list of the chapters of his story: each is there once the one
before it, or it itself, has been played to its end. What the commands do is in src/field/story_choice.c.
"""
import struct

from .event_writer import DOWN, LEADER
from .kefka_common import (CHOICE, IS_KEFKA, IS_MOOGLE, IS_SOLDIER, NO_BATTLES, NO_DASH, NO_MENU, PRESENT, arrive,
                           fade_in, fade_out, play_on)

# In the order of the story: the answer, its script, and the number it is kept under, which never changes.
CHAPTERS = (('The Slave Crown', 'crown', 1), ('The poisoning of Doma', 'kefka', 0),
            ('The Magitek Factory', 'factory chapter', 2), ('The Sealed Gate', 'gate chapter', 3))
CHAPTERS_WON = 0x48                     # event flags, one for each
A_PAGE = 3                              # chapters listed at a time, above the last answer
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
    fade_out(s)
    s.do(0x9F)
    s.go('goes on')

    s.label('kefka\'s story')
    s.do(0x9E, struct.pack('<H', CHAPTERS_WON))
    chapters(s, 0)
    s.label('stays')
    s.back()

    s.label('back to the choice')
    s.do(0x6E)
    s.to('choice')
    s.do(0x66)                          # the title, if the saved game is no more


def introduce(s, text):
    """Keep the scenario map's black backdrop, with only the narration visible."""
    fade_out(s)
    s.do(0x42, THE_LEAD, 0x42, KEFKA_HERE, 0x42, LEADER)
    tells(s, text)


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


def chapters(s, first):
    """A page of the list. As many are on it as may be played by now."""
    s.label('chapters from %d' % first)
    here = CHAPTERS[first:first + A_PAGE]
    behind = first + A_PAGE < len(CHAPTERS)
    for count in range(len(here), 0, -1):
        fewer = s.own_label()
        if first + count > 1:
            before, itself = (CHAPTERS_WON + CHAPTERS[first + count - n][2] for n in (2, 1))
            there = s.own_label()
            s.when(before, there)
            s.when(itself, fewer, False)
            s.label(there)
        answers = [chapter[:2] for chapter in here[:count]]
        if behind and count == A_PAGE:
            for chapter in (first + count - 1, first + count):      # the next one is there, too
                other = s.own_label()
                s.when(CHAPTERS_WON + CHAPTERS[chapter][2], other, False)
                s.ask(None, *answers, ('(More)', 'chapters from %d' % (first + A_PAGE)))
                s.label(other)
        s.ask(None, *answers, ('(Never mind)', 'stays'))
        s.label(fewer)
    if behind:
        chapters(s, first + A_PAGE)
