"""kefka_figaro_battles.py: the battles of Figaro: three with the guards, by night, and the one in the desert, in which
the player sits in a suit of Armor and has the heroes against him.

The last is the original's, played from the other side (src/battle/kefka_figaro.c, which knows it by its number): the
heroes go by scripts, and it lasts until Terra casts Fire. The scene that follows upon it is the original's.
"""
import struct

from . import bonus_words as words, kefka_battles as others, kefka_slots, kefka_trials as trials
from .kefka_battles import NONE, guest
from .kefka_trials import BATTLE, END, PART_END, PAUSE, SPECIAL, one_of

SLOT = kefka_slots.FIGARO
AT_THE_SIDE, AT_THE_LIBRARY, AT_THE_GATE, THE_ARMORS = SLOT.battles[:4]
GUARD, SENTRY, CAPTAIN, HIS_ARMOR, OTHER_ARMOR, LOCKE, EDGAR, TERRA = SLOT.monsters[:8]
CHASE = SLOT.people[0]
IN_THE_DESERT = 0x02                    # the background, as in the original
IN_ARMOR = 0x08                         # STATE_MAGITEK (src/battle/battle_rules.h)

# ---- the two soldiers ----

DRAKE_NAME, CUSTER_NAME = 52, 50        # names that the original has and never shows
DRAKE_FIGURES, CUSTER_FIGURES = 0x21, 0x20      # of Vicks and Wedge

# ---- what is said ----

TEXTS = []


def line(*lines):
    """A new text; its order."""
    TEXTS.append(lines)
    return kefka_slots.text(SLOT, len(TEXTS) - 1)


def says(bit, orders, *conditions):
    asked, noted = trials.once(bit)
    return (asked, *conditions, noted, *orders, PART_END)


def after(time):
    """So many halves of the battle's counts."""
    return 0xFC, 0x16, time, 0


def aim(whom):
    return 0xF1, whom


def use(thing):
    return 0xF6, 0, thing, thing


def vanish_in_fire(monsters):
    return 0xF5, FALLS_LIKE, FALL, monsters


ONE_OTHER_MONSTER, SECOND_MONSTER = 0x39, 0x31
FALLS_LIKE, FALL = 0, 5                 # like any monster that is beaten
LAST_ONE = 0xFC, 0x13, 1, 1             # no other stands beside him
MAGITEK_LASER = 0xB5
THE_FIRE_COMES, STARTS_TO_SMOKE = 42, 1

GUARDS_TURNS = (one_of(BATTLE, BATTLE, SPECIAL), PAUSE, (BATTLE,), PAUSE, one_of(BATTLE, SPECIAL, SPECIAL), END)
SCRIPTS = {                             # for its turns, and for when it was struck
    GUARD: ((*says(0, (line("GUARD: What are you doing!?", "Somebody! HELP!"),)), *GUARDS_TURNS),
            (*says(1, (line("KEFKA: Such a cold night!", "Let's have a little FIRE!"),),
                   trials.struck_by_command(trials.FIGHT)), END)),
    SENTRY: ((*says(0, (line("GUARD: Get some water! Hurry!"), line("KEFKA: Water? In a DESERT?"))), *GUARDS_TURNS),
             (END,)),
    CAPTAIN: (
        (*says(0, (line("CAPTAIN: Hold the gate, men!"),)),
         LAST_ONE, one_of(BATTLE, SPECIAL, SPECIAL), PART_END,
         (BATTLE,), PAUSE, one_of(BATTLE, SPECIAL, BATTLE), PAUSE,
         line("CAPTAIN: Here! Drink this!"), aim(ONE_OTHER_MONSTER), use(trials.POTION), END),
        (*says(2, (line("KEFKA: Not so loud now,", "are you, Captain?"),), LAST_ONE), END)),
    HIS_ARMOR: ((END,), (END,)),
    OTHER_ARMOR: ((one_of(BATTLE, MAGITEK_LASER, NONE), PAUSE, one_of(BATTLE, BATTLE, NONE), END), (END,)),
    LOCKE: (
        (*says(0, (line("LOCKE: Stay behind me, Terra!"),)),
         *says(1, (line("KEFKA: It's SMOKING, you dolt!", "Use the Heal Force!"),),
               (0xFC, 0x06, CUSTER_FIGURES, STARTS_TO_SMOKE)),
         aim(CUSTER_FIGURES), (BATTLE,), END),
        (END,)),
    EDGAR: (
        (*says(2, (line("EDGAR: Is that all the", "Empire has to offer?"),), after(8)),
         *says(3, (line("KEFKA: I want the girl ALIVE!", "Get the other two!"),), after(20)),
         (BATTLE,), END),
        (END,)),
    TERRA: (
        (after(THE_FIRE_COMES), *trials.once(4),
         line("TERRA: Leave us alone!!"), aim(SECOND_MONSTER), (trials.FIRE,), vanish_in_fire(1 << 1),
         line("LOCKE: M…M…M…", "MAGIC!?"), aim(CUSTER_FIGURES), (trials.FIRE,), vanish_in_fire(1 << 0), (0xFB, 2),
         PART_END,
         one_of(BATTLE, NONE, NONE), END),
        (END,)),
}

# ---- who is in them ----

FIGAROS_GUARD, NARSHES_MARSHAL, ARMOR = 0, 100, 66      # whom they are like
ELEMENT_FIRE = 0x01
MONSTERS = {                            # what it is like, its name and its figures
    GUARD: (FIGAROS_GUARD, 'Guard', dict(
        hp=150, level=7, speed=26, attack=45, special=trials.ONE_AND_A_HALF_BLOWS, defence=90, magic_defence=130,
        weak=0, guards=0)),
    SENTRY: (FIGAROS_GUARD, 'Guard', dict(
        hp=190, level=8, speed=28, attack=70, special=trials.ONE_AND_A_HALF_BLOWS, defence=95, magic_defence=130,
        weak=0, guards=0)),
    CAPTAIN: (NARSHES_MARSHAL, 'Captain', dict(
        hp=560, level=10, speed=30, attack=52, special=trials.ONE_AND_A_HALF_BLOWS, defence=110, magic_defence=130,
        weak=0, guards=0)),
    HIS_ARMOR: (ARMOR, None, dict(
        hp=9999, level=8, speed=1, attack=1, special=0, defence=250, magic_defence=250, weak=0, guards=0)),
    OTHER_ARMOR: (ARMOR, None, dict(
        hp=1200, level=8, speed=25, attack=11, special=trials.ONE_AND_A_HALF_BLOWS, defence=100, magic_defence=110,
        weak=0, guards=0)),
}
FOES = {LOCKE: 'Locke', EDGAR: 'Edgar', TERRA: 'Terra'}
NAME_HIDDEN, NATURE_AT = 0x04, 20 + 16
MAGIC_POINTS_AT, FOR_THE_LASER = 14, 250     # as the original's have
IN_REACH_AT = 3                         # of a record of party_battles: the monsters that can be aimed at
PLACES = (0x40, 0x30), (0x18, 0x50)     # of the two Armors, as in the original
HE_SITS_AT = 0xD0, 0x50

BATTLES = {
    AT_THE_SIDE: ((GUARD, GUARD), (1, 3, 0, 0x18, 0x48, 0x58, 0x60), trials.SONG_GOES_ON),
    AT_THE_LIBRARY: ((SENTRY,) * 3, (0, 7, 0, 0x18, 0x40, 0x38, 0x58, 0x48, 0x38), trials.SONG_GOES_ON),
    AT_THE_GATE: ((CAPTAIN, SENTRY, SENTRY), (0, 7, 0, 0x18, 0x48, 0x48, 0x60, 0x58, 0x40), trials.COMMON_SONG),
}


def build(pack, english):
    size, _ = pack.shape('monster_records')
    for number, (like, _, figures) in MONSTERS.items():
        record = bytearray(trials.monster(pack.data('monster_records')[like * size:(like + 1) * size], **figures))
        if number == HIS_ARMOR:
            record[NATURE_AT] |= NAME_HIDDEN
        elif number == OTHER_ARMOR:
            struct.pack_into('<H', record, MAGIC_POINTS_AT, FOR_THE_LASER)
        pack.put('monster_records', number, bytes(record))
        trials.put_monster(pack, number, like)
    for number, scripts in SCRIPTS.items():
        trials.put_script(pack, number, scripts)
    for number, battle in BATTLES.items():
        trials.put_battle(pack, number, *battle)

    who = (guest(0x01, LOCKE), guest(0x04, EDGAR), guest(0x00, TERRA),
           guest(CUSTER_FIGURES, enemy=True, at=HE_SITS_AT))
    pack.put('party_battles', CHASE, bytes((1, 0, 0xFF, 1 << 1, 0xFF, 0))
             + b''.join(others.GUEST.pack(*one) for one in who))
    trials.put_battle(pack, THE_ARMORS, (HIS_ARMOR, OTHER_ARMOR), (0, 3, 0, *PLACES[0], *PLACES[1]), trials.STRONG_SONG,
                      party=CHASE)

    kefka_slots.put_texts(pack, SLOT, [trials.said(lines) for lines in TEXTS])
    if english:
        size, _ = pack.shape('monster_names')
        for number, name in ((*((number, name) for number, (_, name, _) in MONSTERS.items()), *FOES.items())):
            if name is None:            # spelt with a sign that has no letter of its own
                letters = pack.data('monster_names')[ARMOR * size:(ARMOR + 1) * size]
            else:
                letters = words.menu_codes(name, 'us', words.NAME_BLANK).ljust(trials.NAME_LETTERS, b'\xff')
            pack.put('monster_names', number, letters)
