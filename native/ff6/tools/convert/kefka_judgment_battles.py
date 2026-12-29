"""kefka_judgment_battles.py: the battles of Kefka's last chapter: Inferno, the Guardian and Atma in the tower, and the
last battle of the original in its four stages.

The player has the monsters. They are the original's, with its figures, its pictures and its places, but each has four
attacks to choose from; their turns are not in any script. The heroes come out of the player's own saved game, and
src/battle/kefka_judgment.c, which knows the battles and the texts by their numbers, acts for them.
"""
import struct

from . import kefka_slots, kefka_trials as trials
from .kefka_battles import element
from .kefka_trials import BATTLE, SPECIAL

SLOT = kefka_slots.JUDGMENT
INFERNO, GUARDIAN, ATMA, STAGE_1, STAGE_2, STAGE_3, LAST_STAGE = SLOT.battles[:7]
NONE = 0xFF

# attacks
FIRE_3, ICE_3, FLARE, METEOR, ULTIMA, QUAKE, W_WIND, SLOW_2 = 0x09, 0x0A, 0x0F, 0x13, 0x14, 0x15, 0x16, 0x28
LAUNCHER, CONDEMNED, DELTA_HIT, ENTWINE, ATOMIC_RAY, TEK_LASER, DIFFUSER, WAVE_CANNON = (
    0xCD, 0x8B, 0xAF, 0xB0, 0xB4, 0xB5, 0xB6, 0xB7)
GIGA_VOLT, ABSOLUTE_0, MAGNITUDE_8, FLASH_RAIN, N_CROSS, FLARE_STAR, S_CROSS = 0xB9, 0xBB, 0xBC, 0xBE, 0xC5, 0xC6, 0xCC
TENTACLE, TRAIN, GRAV_BOMB, MISSILE, METEO, DREAD, SHOCK_WAVE = 0xD0, 0xD2, 0xD4, 0xDD, 0xDF, 0xE2, 0xE3
QUASAR = 0xA0

# ---- his monsters ----

# The original's number, and what it can be told to do. The Guardian has one attack of each of its battle programs.
MONSTERS = (
    (268, (SPECIAL, ATOMIC_RAY, GIGA_VOLT, SHOCK_WAVE)),
    (322, (BATTLE, TEK_LASER, NONE, NONE)),
    (321, (BATTLE, SPECIAL, NONE, NONE)),
    (274, (TENTACLE, SHOCK_WAVE, WAVE_CANNON, FLARE_STAR)),
    (381, (SPECIAL, S_CROSS, N_CROSS, ULTIMA)),
    (343, (BATTLE, SPECIAL, NONE, NONE)),
    (344, (SPECIAL, SHOCK_WAVE, NONE, NONE)),
    (345, (SPECIAL, MAGNITUDE_8, QUAKE, DREAD)),
    (349, (BATTLE, SPECIAL, NONE, NONE)),
    (346, (SPECIAL, S_CROSS, N_CROSS, FLARE_STAR)),
    (347, (DIFFUSER, ABSOLUTE_0, GRAV_BOMB, MISSILE)),
    (348, (FIRE_3, ICE_3, FLARE, SLOW_2)),
    (350, (SPECIAL, FLASH_RAIN, QUASAR, NONE)),
    (351, (SPECIAL, METEO, TRAIN, CONDEMNED)),
    (298, (BATTLE, NONE, NONE, NONE)),
)
OF = {like: SLOT.monsters[n] for n, (like, _) in enumerate(MONSTERS)}
KEFKA = 298

# The hit points of those that have not the original's: these battles are to be a quarter of an hour, not an hour.
POINTS = {268: 18000, 322: 5000, 321: 5000, 274: 26000, 381: 30000,
          343: 7000, 344: 7000, 345: 9000, 349: 6000, 346: 8000, 347: 6000, 348: 8000, 350: 9000, 351: 18000,
          298: 48000}
HP_AT = 12                              # in monster_records

WHEN_IT_FALLS, PART_END, END = (0xFC, 0x12, 0, 0), (0xFE,), (0xFF,)
FADES, FALLS_APART = ((0xF5, 0x0C, 0x01, 0xFF),), ((0xFA, 0x0D, 1, 0), (0xF5, 0x11, 0x01, 0xFF))
FALLS = {268: FADES, 274: FADES, 381: FADES, KEFKA: FALLS_APART}

# ---- the battles: the original's, for the record and the places ----

LIKE = {INFERNO: 484, GUARDIAN: 446, ATMA: 482, STAGE_1: 471, STAGE_2: 512, STAGE_3: 513, LAST_STAGE: 514}

# ---- what is said (the numbers are SAID() in kefka_judgment.c) ----

TEXTS = (
    # Inferno: they lie there, they get up; again
    ('KEFKA: That\'s the end of THEM!', 'Sweep them off my floor!'),
    ('KEFKA: What!?', 'They\'re getting UP!?'),
    ('KEFKA: Down! And stay there!'),
    ('KEFKA: How many times do I have', 'to kill these people!?'),
    # the Guardian
    ('KEFKA: Flattened!', 'It never fails!'),
    ('KEFKA: Not again!', 'What are these people made of!?'),
    # Atma
    ('KEFKA: So much for the last of', 'them. How disappointing!'),
    ('KEFKA: Why can\'t anybody', 'stay DEAD!?'),
    # the last battle, each time they get up
    ('KEFKA: You\'re still alive?', 'Whatever for!?'),
    ('KEFKA: Stay DOWN!', 'I just KILLED you!'),
    ('KEFKA: There\'s nothing left for', 'you to get up FOR!'),
    ('KEFKA: Stop it! Lie down and die', 'like everybody else!'),
    ('KEFKA: Why won\'t you DIE!?',),
    ('KEFKA: Die! Die! DIE!!',),
)


def build(pack, english):
    size, _ = pack.shape('monster_records')
    attacks, _ = pack.shape('control_attacks')
    for like, menu in MONSTERS:
        number = OF[like]
        record = bytearray(element(pack, 'monster_records', like))
        struct.pack_into('<H', record, HP_AT, POINTS[like])
        pack.put('monster_records', number, bytes(record))
        trials.put_monster(pack, number, like)
        pack.put('control_attacks', number, bytes(menu).ljust(attacks, b'\xff'))
        pack.put('monster_names', number, element(pack, 'monster_names', like))
        answer = (WHEN_IT_FALLS, *FALLS[like], END) if like in FALLS else (END,)
        trials.put_script(pack, number, (((BATTLE,), END), answer))
    for number, like in LIKE.items():
        put_battle(pack, number, like)
    if english:
        kefka_slots.put_texts(pack, SLOT, [trials.said((lines,) if isinstance(lines, str) else lines) for lines in TEXTS])


def put_battle(pack, number, like):
    """The original's battle with his monsters in the places of its own."""
    formation = struct.Struct('<6H2B')
    *who, present, more = formation.unpack(element(pack, 'formation_records', like))
    who = [OF.get(one, trials.EMPTY) for one in who]
    pack.put('formation_records', number, formation.pack(*who, present, more))
    pack.put('battle_formations', number, element(pack, 'battle_formations', like))
    record = bytearray(element(pack, 'battle_records', like))
    record[2] = 1                       # no tune and no scene after it
    record[8] = 1                       # and it is not noted
    pack.put('battle_records', number, bytes(record))
