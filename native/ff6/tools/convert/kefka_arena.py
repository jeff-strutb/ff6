"""kefka_arena.py: the arena in which Kefka teaches Terra to kill: five battles, one after the other without a pause.

She does what he does, heals them both when he orders it, and takes no commands (src/battle/kefkas_pupil.c, which knows the battles by their numbers). The
enemies are the Empire's own soldiers. Battles and texts stand in places that the original never uses.
"""
from . import bonus_words as words, kefka_monsters as monsters, kefka_trials as trials
from .kefka_trials import BATTLE, END, PART_END, PAUSE, SPECIAL, one_of

SOLDIER, TEMPLAR, ARMORED = monsters.SOLDIER, 380, monsters.ARMORED
ARENA = 566                             # the first; the others follow it
FIRST_TEXT = 172
TERRA_LEVEL, KEFKA_LEVEL = 6, 9
POTIONS = 8

TEK_LASER = 0xB5
ELEMENT_FIRE = 0x01
KNIFE = 0x01                            # Kefka's: a MithrilKnife

TEXTS = (
    ('SOLDIER: Stop, please!', 'We\'re on the same side!'),
    ('KEFKA: That\'s it!', 'Just do what I do!'),
    ('SOLDIER: Look at her eyes…', 'There\'s nobody in there!'),
    ('TEMPLAR: Kefka! We\'re the', 'Emperor\'s own men!'),
    ('KEFKA: So what?', 'He\'s got plenty more!'),
    ('KEFKA: Not one at a time!', 'ALL of them! Burn them ALL!'),
    ('PILOT: Sir Kefka, call her', 'off! PLEASE!'),
    ('KEFKA: Armor? Hee, hee!', 'You\'ll just cook in it!'),
)

# What he shouts when she is to heal them: src/battle/kefkas_pupil.c. The last two are for when only she is hurt.
FIRST_ORDER = 251
ORDERS = (
    ('KEFKA: Don\'t just STAND there!', 'Cure me!'),
    ('KEFKA: Ouch!! I\'m BLEEDING!', 'Heal me! NOW!'),
    ('KEFKA: What are you waiting', 'for!? Heal us!'),
    ('KEFKA: You\'re no use to me', 'dead! Heal us! NOW!'),
    ('KEFKA: Who said you could', 'die!? Use your Cure!'),
)


def in_battle(place):
    """Asks whether this is the arena's battle of that place, from 0."""
    number = ARENA + place
    return (0xFC, 0x1B, number & 0xFF, number >> 8)


def says(bit, texts, *conditions):
    asked, noted = trials.once(bit)
    return (asked, *conditions, noted, *((0xF3, FIRST_TEXT + text, 0) for text in texts), PART_END)


# One bit for each thing that is said: they last through all the battles.
LAST_ONE = (0xFC, 0x13, 1, 1)            # no other stands beside him
SCRIPTS = {                             # for its turns, and for when it was struck
    SOLDIER: ((*says(0, (0, 1), in_battle(0), LAST_ONE), *says(1, (2,), in_battle(1)), *says(3, (5,), in_battle(3)),
               one_of(BATTLE, BATTLE, SPECIAL), PAUSE, (BATTLE,), END), (END,)),
    TEMPLAR: ((*says(2, (3, 4), in_battle(2)), one_of(BATTLE, SPECIAL, SPECIAL), PAUSE, (BATTLE,), END), (END,)),
    ARMORED: ((*says(4, (6, 7), in_battle(4)), one_of(BATTLE, BATTLE, TEK_LASER), PAUSE,
               one_of(BATTLE, TEK_LASER, TEK_LASER), END), (END,)),
}
MONSTERS = {                            # what it is like, its name and its figures
    SOLDIER: (1, 'Soldier', dict(
        hp=240, level=7, speed=28, attack=11, special=trials.ONE_AND_A_HALF_BLOWS, defence=90, magic_defence=140,
        weak=ELEMENT_FIRE, guards=0)),
    TEMPLAR: (2, 'Templar', dict(
        hp=380, level=9, speed=30, attack=13, special=trials.ONE_AND_A_HALF_BLOWS, defence=110, magic_defence=140,
        weak=0, guards=0)),
    ARMORED: (66, 'M-TekArmor', dict(
        hp=500, level=10, speed=30, attack=15, special=trials.ONE_AND_A_HALF_BLOWS, defence=100, magic_defence=130,
        weak=0, guards=0)),
}
SONG = trials.SONG_GOES_ON              # the Empire's own
BATTLES = (                             # who is in it, how they stand, and the song
    ((SOLDIER, SOLDIER), (1, 3, 0, 0x18, 0x48, 0x58, 0x60), SONG),
    ((SOLDIER, SOLDIER, SOLDIER), (0, 7, 0, 0x18, 0x40, 0x38, 0x58, 0x48, 0x38), SONG),
    ((TEMPLAR, SOLDIER, SOLDIER), (0, 7, 0, 0x18, 0x48, 0x40, 0x60, 0x58, 0x40), SONG),
    ((TEMPLAR, TEMPLAR, SOLDIER, SOLDIER), (0, 15, 0, 0x18, 0x38, 0x28, 0x60, 0x48, 0x40, 0x58, 0x60), SONG),
    ((ARMORED, ARMORED), (0, 3, 0, 0x40, 0x30, 0x18, 0x50), SONG),
)


def build(packs):
    for pack in packs:
        size, _ = pack.shape('monster_records')
        for number, (like, _, figures) in MONSTERS.items():
            pack.put('monster_records', number,
                     trials.monster(pack.data('monster_records')[like * size:(like + 1) * size], **figures))
            trials.put_monster(pack, number, like)
            trials.put_script(pack, number, SCRIPTS[number])
        for place, battle in enumerate(BATTLES):
            trials.put_battle(pack, ARENA + place, *battle)
    english = packs[0]
    size, _ = english.shape('monster_names')
    for number, (like, name, _) in MONSTERS.items():
        letters = words.menu_codes(name, 'us', words.NAME_BLANK).ljust(trials.NAME_LETTERS, b'\xff')
        if number == ARMORED:           # spelt with a sign that has no letter of its own
            letters = english.data('monster_names')[like * size:(like + 1) * size]
        english.put('monster_names', number, letters)
    texts = english.blocks_of('enemy_texts')
    texts[FIRST_TEXT:FIRST_TEXT + len(TEXTS)] = [trials.said(lines) for lines in TEXTS]
    texts[FIRST_ORDER:FIRST_ORDER + len(ORDERS)] = [trials.said(lines) for lines in ORDERS]
    english.change_blocks('enemy_texts', texts)
