"""kefka_goddesses.py: the battles of The Day the World Fell (kefka_worldfall.py).

Three beasts are loose in the wreckage of Vector, which can be too much for him; later all of them come at once, and fall
at one word. The Statues he does not beat: he draws from them until the tube to his chair is full. How that goes is in
src/battle/kefka_worldfall.c, which knows the battles by their numbers; here is what the Statues do, and what is said.
"""

from . import bonus_words as words, kefka_battles as fights, kefka_slots, kefka_trials as trials
from .kefka_trials import (BATTLE, END, ONE_AND_A_HALF_BLOWS, PART_END, PAUSE, SPECIAL, not_yet, once, one_of,
                           struck_by_command)

SLOT = kefka_slots.WORLD_FALLS
BEASTS_BATTLES, AT_ONE_WORD, GODDESSES_BATTLES = SLOT.battles[0:3], SLOT.battles[3], SLOT.battles[4:7]
BEASTS, GODDESSES = SLOT.monsters[0:3], SLOT.monsters[3:6]
THE_WORD, DRAW = 26, 27                 # Health and Shock, whose places these commands have
PARTS = 6                               # as much as the tube holds
HER_OWN = 36                            # the script's variable in which the parts are counted
FIERCE_BATTLE, SONG_GOES_ON = 2, trials.SONG_GOES_ON

FIRE_BALL, BLIZZARD, RAID, BLAZE, SHRAPNEL, QUASAR = 0xB3, 0xBA, 0xBD, 0xE4, 0xD7, 0xA0
CHARM, CONDEMNED, NONE = 0xCE, 0x8B, 0xFE
# Bits of the script's variable 0, two of which the C knows too; the first ones are for what is said once.
OPEN_TO_BLOW, HAS_CAST, STUNNED = 3, 4, 5

# What the C says: what runs back, and what he says under the charm, and when he brought it on himself.
TEXTS = [('What was drawn runs back!',), ('KEFKA: Such…lovely…eyes…',), ('KEFKA: I…only wanted…a little…',)]


def line(*lines):
    TEXTS.append(lines)
    return kefka_slots.text(SLOT, len(TEXTS) - 1)


def note(bit, on=True):
    return 0xF9, 1 if on else 2, 0, bit


def noted(bit):
    return 0xFC, 0x14, 0, bit


def parts(least, most=None):
    return ((0xFC, 0x0D, HER_OWN, least),) + (((0xFC, 0x0C, HER_OWN, most + 1),) if most is not None else ())


def says(bit, order, *conditions):
    asked, done = once(bit)
    return asked, *conditions, done, order, PART_END


def struck_by_element(element):
    return 0xFC, 0x04, element, element


def turns(*acts):
    """One act a turn, and then from the first again. Whoever is stunned loses hers, and begins anew."""
    out = noted(STUNNED), note(STUNNED, False), note(OPEN_TO_BLOW, False), PART_END
    for n, act in enumerate(acts):
        out += (*((PAUSE,) if n else ()), *act)
    return out


# ---- the beasts ----

def beast(n, first, acts, answers=()):
    return ((*says(0, line(*first), fights.in_battle(BEASTS_BATTLES[n])),
             fights.in_battle(AT_ONE_WORD), (BATTLE,), PART_END, *acts, END),
            (*answers, END))


HOW_FULL = ('The tube is one-sixth full.', 'The tube is one-third full.', 'The tube is half full.',
            'The tube is two-thirds full.', 'The tube is almost full…')
filling = tuple(step for n, text in enumerate(HOW_FULL, 1)
                for step in (struck_by_command(DRAW), *parts(n, n), line(text), PART_END))


def answers(full, *others):
    """What comes first goes before the rest: only one part is carried out."""
    return (struck_by_command(DRAW), *parts(PARTS), line(*full), (0xFB, 2), PART_END, *others, *filling,
            struck_by_command(THE_WORD), note(STUNNED), note(HAS_CAST), PART_END, END)


gathers = line('Poltrgeist gathers its strength…'), note(OPEN_TO_BLOW, False)
both_hands, noted_once = once(1)

SCRIPTS = dict(zip((*BEASTS, *GODDESSES), (
    beast(0, ('KEFKA: Sit! …SIT, I said!',),
          (one_of(BATTLE, BATTLE, SPECIAL), PAUSE, one_of(BLIZZARD, BATTLE, SPECIAL), PAUSE, (BATTLE,)),
          says(1, line('KEFKA: Burn, burn, BURN!'), struck_by_element(fights.FIRE))),
    beast(1, ('KEFKA: Those are MY pillows', "you're chewing!"),
          (one_of(BATTLE, SPECIAL, BATTLE), PAUSE, (RAID,), PAUSE, one_of(BATTLE, RAID, SPECIAL)),
          says(1, line('KEFKA: How do you like THAT,', 'you mangy thing!?'), struck_by_element(fights.BOLT))),
    beast(2, ('KEFKA: This is a throne room,', 'not a CAVE!'),
          ((BATTLE,), PAUSE, (FIRE_BALL,), PAUSE, one_of(SPECIAL, FIRE_BALL, BATTLE), PAUSE, (SPECIAL,)),
          says(1, line('KEFKA: Has your fire gone out?', 'What a pity!'), struck_by_element(fights.ICE))),

    # Before each great blow it gathers itself, and the turn between is no time to draw. Who drew earlier is on his
    # guard again by then.
    ((*says(0, line('KEFKA: Glare all you like!', 'Just stand still and DRAW…')),
      *turns(((BATTLE,),), gathers, ((BLAZE,),), (one_of(BATTLE, SPECIAL, BATTLE),), gathers, ((SHRAPNEL,),)), END),
     answers(("KEFKA: Full! Now it's MINE!",),
             both_hands, struck_by_command(DRAW), noted_once, line(HOW_FULL[0]),
             line('KEFKA: This takes BOTH hands!', 'If it hits me now…'), PART_END)),

    # Her eyes are the harder to bear for whoever draws while they are on him. Once she has cast it there are three
    # turns before she raises them again.
    ((*says(0, line('KEFKA: Stop looking at me', 'like that! I mean it!')),
      *turns(((BATTLE,),), (note(HAS_CAST), (CHARM,)), (one_of(BATTLE, NONE, BATTLE),),
             (one_of(BATTLE, SPECIAL, BATTLE),),
             ((BATTLE,), note(HAS_CAST, False), line('The Goddess raises her eyes…'))), END),
     answers(('KEFKA: Full! Go and smile', 'at somebody else!'),
             struck_by_command(DRAW), not_yet(HAS_CAST), (CHARM,), PART_END)),

    ((not_yet(1), note(1), line('Doom raises one finger.'), (CONDEMNED,),
      line("KEFKA: What's that number!?", 'Get it off my head!'), PART_END,
      *turns((one_of(BATTLE, SPECIAL, BATTLE),), (one_of(QUASAR, BATTLE, BATTLE),), ((BATTLE,),),
             (one_of(SPECIAL, BATTLE, QUASAR),)), END),
     answers(('KEFKA: Full! And I can still', 'count!'))),
)))

# ---- their figures ----

FIRE, ICE, BOLT = fights.FIRE, fights.ICE, fights.BOLT
NAMES = 'Nastidon', 'Baskervor', 'Doom Drgn', 'Poltrgeist', 'Goddess', 'Doom'
LIKE = 206, 29, 37, 297, 296, 295       # the original's monsters: picture, name and what a blow looks like
# The beasts can take three or four of his strongest spells of the right kind, and he three or four of their blows.
# None has more points than one word can take.
FIGURES = (
    dict(hp=7600, attack=38, magic=5, weak=FIRE, level=27, magic_defence=170),
    dict(hp=8400, attack=38, magic=5, weak=BOLT, level=28, magic_defence=170),
    dict(hp=9600, attack=38, magic=6, weak=ICE, absorbs=FIRE, level=29, magic_defence=170),
    dict(hp=58000, attack=22, magic=5, level=30),
    dict(hp=44000, attack=22, magic=5, level=30),
    dict(hp=63000, attack=24, magic=5, level=30),
)
SPECIAL_PLACE = 20                      # in a monster's record
ALONE_AT = (56, 56), (56, 48), (48, 32), (32, 16), (40, 16), (24, 16)
# All three have room among the pictures only with the tall one first (enemy_rooms).
ALL_OF_THEM, ALL_AT, THREE_ROOMS, ONE_ROOM = (2, 0, 1), ((8, 24), (88, 24), (72, 80)), 5, 6


def build(pack, english, slot):
    for number, like, name, figures in zip((*BEASTS, *GODDESSES), LIKE, NAMES, FIGURES):
        record = fights.esper_record(fights.element(pack, 'monster_records', like), **figures)
        values = list(trials.MONSTER.unpack(record))
        values[SPECIAL_PLACE] = ONE_AND_A_HALF_BLOWS
        pack.put('monster_records', number, trials.MONSTER.pack(*values))
        trials.put_monster(pack, number, like)
        trials.put_script(pack, number, SCRIPTS[number])
        if english:
            pack.put('monster_names', number,
                     words.menu_codes(name, 'us', words.NAME_BLANK).ljust(trials.NAME_LETTERS, b'\xff'))
    for battle, one, at in zip(BEASTS_BATTLES, BEASTS, ALONE_AT):
        trials.put_battle(pack, battle, (one,), (ONE_ROOM, 1, 0, *at), SONG_GOES_ON, party=fights.ALONE)
    for battle, one, at in zip(GODDESSES_BATTLES, GODDESSES, ALONE_AT[3:]):
        trials.put_battle(pack, battle, (one,), (ONE_ROOM, 1, 0, *at), FIERCE_BATTLE, party=fights.ALONE)
    places = THREE_ROOMS, 0b111, 0, *(n for at in ALL_AT for n in at)
    trials.put_battle(pack, AT_ONE_WORD, tuple(BEASTS[n] for n in ALL_OF_THEM), places, SONG_GOES_ON, party=fights.ALONE)
    kefka_slots.put_texts(pack, slot, [trials.said(lines) for lines in TEXTS])
