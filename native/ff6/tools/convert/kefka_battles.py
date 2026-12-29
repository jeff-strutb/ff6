"""kefka_battles.py: the battles of Kefka's fourth chapter: at the Sealed Gate, with the
Espers behind it, with General Leo in Thamasa, and with Shadow; and one of the second, with Sabin at the camp.

The first and the last but one are the original's own, played from the other side (src/battle/kefkas_side.c, which knows
the battles by their numbers): the heroes and Leo go by scripts and Kefka has the menu. The scenes in them are the
original's, step for step; only the number by which Kefka is known differs.
"""
import struct

from . import bonus_words as words, kefka_monsters as monsters, kefka_slots, kefka_trials as trials
from .kefka_trials import BATTLE, END, PART_END, PAUSE, one_of

FIRST = 649
AT_THE_GATE, GATE_OPENS, FIRST_ESPER, FLATTENED, WITH_LEO, WITH_SHADOW, WITH_SABIN = 649, 650, 651, 657, 658, 659, 660
COUNT = 661 - FIRST

# ---- the original's, that these are made from ----

GATE_BATTLE, LEOS_BATTLE, COLOSSEUM_SHADOW = 384, 388, 574
EMPTY_ONE, HIS_SHADOW = 379, 371        # monsters: the one nobody sees, and Kefka's shadow in Thamasa
TAUNTS, FLATTENS = 0x13, 0x14           # battle scenes
BREAKS_OFF, FIERCE_BATTLE = kefka_slots.GATE.scenes[:2]      # what they do to the song (kefka_gate.py)
FLATTENS_MIDDLE = 57                    # its first step after which he sees what is coming
OLD_KEFKA, KEFKA = 0x2A, 0x28           # by these numbers he is known in the original's battle, and here
SCENE_STEP, SCENE_END, SCENE_CLOSE, SCENE_OPEN = 8, 0, 4, 3
SCENES, PEOPLE = 33, 24                 # how many the original has
OWN_TAUNTS, OWN_OPENS, OWN_FLATTENED = range(SCENES, SCENES + 3)

# ---- people ----

GUEST = struct.Struct('<5B?2H')
NOBODY = (0xFF, 0, 0, 0xFF, 0xFF, False, 0, 0)
HIS_OWN, NO_SCRIPT, KEFKAS_PICTURE = 0xFF, 0xFF, 0x15
FACE_TO_FACE = 1                        # BattleRecord.ways


def guest(character, script=None, later=False, enemy=False, picture=HIS_OWN, at=None):
    return (character, later, enemy, picture, NO_SCRIPT if script is None else script - 0x100, at is not None,
            *(at or (0, 0)))


HEROES = 1, 4, 5
FIGHTERS = tuple(guest(who, script) for who, script in zip(HEROES, (monsters.LOCKE, monsters.EDGAR, monsters.SABIN)))
LEO, SHADOW = 0x0F, 0x03
GROUPS = (                              # by the numbers from PEOPLE on
    (*FIGHTERS, guest(KEFKA, enemy=True, picture=KEFKAS_PICTURE, at=(0xB8, 0x58))),
    (*(guest(who) for who in HEROES), guest(KEFKA, enemy=True, picture=KEFKAS_PICTURE, at=(0xB8, 0x60))),
    (guest(LEO, monsters.LEO), guest(KEFKA, enemy=True, picture=KEFKAS_PICTURE, at=(0xB0, 0x70)),
     guest(0x00, later=True, picture=KEFKAS_PICTURE, at=(0xF8, 0xC8)), NOBODY),
    (guest(SHADOW, monsters.SHADOW, picture=3), guest(KEFKA, enemy=True, picture=KEFKAS_PICTURE, at=(0xD0, 0x60)),
     NOBODY, NOBODY),
    # Replace the outgoing Gate party with one player-controlled, full-health Kefka.
    (guest(KEFKA, picture=KEFKAS_PICTURE), NOBODY, NOBODY, NOBODY),
    (guest(HEROES[2], monsters.PURSUER, picture=HEROES[2]), guest(KEFKA, enemy=True, picture=KEFKAS_PICTURE, at=(0xD0, 0x60)),
     NOBODY, NOBODY),
)
GATE_FIGHTERS, GATE_WATCHERS, IN_THAMASA, WITH_ASSASSIN, ALONE, PURSUED = range(PEOPLE, PEOPLE + len(GROUPS))

# ---- the monsters' and the others' scripts ----

STOP, FLARE, QUAKE, QUARTR, PEARL, SLOW, SAFE, HASTE, SHELL, DISPEL, CURE_2, REGEN = (
    0x20, 0x0F, 0x15, 0x11, 0x0E, 0x19, 0x1C, 0x1F, 0x25, 0x2C, 0x2E, 0x34)
AERO, LAND_SLIDE, GALE_CUT, PUMMEL, AURA_BOLT = 0x8F, 0x6D, 0xE6, 0x5D, 0x5E
SHOCK, NONE = 27, 0xFE
ITSELF = 0x36
FLIES_PAST, HIDE = 0x12, 3              # WAY_FLIES_PAST (src/data/btlgfx_enemies_tables.h)
AIM_AT_ITSELF, ENDS_PLAINLY = (0xF1, ITSELF), (0xFB, 2)
THE_DOOR_OPENS = 0x4B                   # a text of the original's
FIRST_TEXT, FIGHT_LASTS = 182, 42       # the time in halves of the battle's counts

TEXTS = []


def line(*lines):
    """A new text; its order."""
    TEXTS.append(lines)
    return 0xF3, FIRST_TEXT + len(TEXTS) - 1, 0


def in_battle(number):
    return 0xFC, 0x1B, number & 0xFF, number >> 8


def scene(number):
    return 0xF7, number


def once_says(bit, order, *conditions):
    asked, noted = trials.once(bit)
    return asked, *conditions, noted, order, PART_END


def flees(*last_words, before=()):
    return (0xFC, 0x12, 0, 0), *before, (0xF5, FLIES_PAST, HIDE, 0), line(*last_words), PART_END


def struck_by_any(attacks):
    """One part for each: what is asked for in one part has to be true together."""
    return [(0xFC, 0x02, attack, attack) for attack in attacks]


FIRES, ICES, BOLTS = (0, 5, 9), (1, 6, 10), (2, 7, 11)


def remarks(bit, order, attacks):
    asked, noted = trials.once(bit)
    return tuple(step for hit in struck_by_any(attacks) for step in (asked, hit, noted, order, PART_END))


def beaten_by(first_words, turns, last_words, answers=(), before=()):
    return ((*once_says(0, line(*first_words)), *turns, END), (*flees(*last_words, before=before), *answers, END))


SCRIPTS = {
    monsters.AT_THE_GATE: (
        ((0xFB, 7, ITSELF),
         in_battle(AT_THE_GATE), scene(OWN_TAUNTS), (0xF5, 0, 1, 1), PART_END,
         in_battle(GATE_OPENS), scene(OWN_OPENS), ENDS_PLAINLY, PART_END,
         in_battle(FLATTENED), scene(OWN_FLATTENED), ENDS_PLAINLY, END),
        (END,)),
    monsters.LOCKE: (
        ((0xFC, 0x16, FIGHT_LASTS, 0), (0xF3, THE_DOOR_OPENS, 0), ENDS_PLAINLY, PART_END,
         *once_says(0, line('LOCKE: Keep him busy!', 'Terra needs time!')),
         *once_says(1, line('EDGAR: The Gate…', "It's moving!"), (0xFC, 0x16, FIGHT_LASTS // 2, 0)),
         one_of(BATTLE, BATTLE, NONE), END),
        (END,)),
    monsters.EDGAR: ((one_of(BATTLE, BATTLE, NONE), END), (END,)),
    monsters.SABIN: ((one_of(BATTLE, PUMMEL, NONE), PAUSE, one_of(BATTLE, AURA_BOLT, NONE), END), (END,)),
    monsters.FENRIR: beaten_by(
        ('KEFKA: Look at them all!', 'And they\'re ALL mine!'),
        ((BATTLE,), PAUSE, one_of(STOP, BATTLE, BATTLE), PAUSE, (BATTLE,), (BATTLE,)),
        ('KEFKA: Down, boy!',),
        remarks(1, line("KEFKA: Burn! BURN!!"), FIRES)),
    monsters.TERRATO: beaten_by(
        ('KEFKA: The ground…!',),
        ((BATTLE,), PAUSE, one_of(QUAKE, LAND_SLIDE, BATTLE), PAUSE, one_of(LAND_SLIDE, QUARTR, BATTLE)),
        ('KEFKA: Wait! Come back!',),
        remarks(1, line("KEFKA: Don't like the cold?"), ICES)),
    monsters.PALIDOR: beaten_by(
        ('KEFKA: Hold still!',),
        ((0xFC, 0x15, 0, 2), (0xF9, 1, 0, 2), AIM_AT_ITSELF, (HASTE,), PART_END,
         one_of(AERO, SLOW, BATTLE), PAUSE, one_of(GALE_CUT, AERO, BATTLE), PAUSE, (BATTLE,)),
        ('KEFKA: Another one gone…',),
        remarks(1, line('KEFKA: Got you!'), BOLTS)),
    monsters.STARLET: beaten_by(
        ('KEFKA: A healer!', 'Better Slow her down!'),
        ((0xFC, 0x15, 0, 2), (0xF9, 1, 0, 2), AIM_AT_ITSELF, (REGEN,), PART_END,
         (BATTLE,), PAUSE, (BATTLE,), (BATTLE,), PAUSE, one_of(BATTLE, SLOW, BATTLE)),
        ('KEFKA: I wasn\'t FINISHED!',),
        # Slow spends her one chance to heal before she reaches 1536 HP.
        (trials.not_yet(3), trials.struck_by(SLOW), (0xF9, 1, 0, 3),
         line('KEFKA: Too late to Cure!'), PART_END,
         trials.not_yet(3), trials.nearly_down(12), (0xF9, 1, 0, 3), AIM_AT_ITSELF, (CURE_2,), PART_END)),
    monsters.ALEXANDR: beaten_by(
        ('KEFKA: A castle? Hah!', 'I took care of Doma, too!'),
        ((0xFC, 0x15, 0, 2), (0xF9, 1, 0, 2), AIM_AT_ITSELF, (SAFE,), (SHELL,), PART_END,
         (PEARL,), PAUSE, one_of(BATTLE, DISPEL, PEARL), PAUSE, (BATTLE,)),
        ('KEFKA: …What was that?',), before=(scene(BREAKS_OFF),)),
    # He comes into the silence.
    monsters.BAHAMUT: (
        (*trials.once(0), scene(FIERCE_BATTLE), line('KEFKA: …Back!'), PART_END,
         (0xFC, 0x16, 60, 0), *trials.once(2), line('KEFKA: I said BACK!!'),
         (FLARE,), PART_END,
         (0xFC, 0x16, 75, 0), (FLARE,), (FLARE,), PART_END,
         (BATTLE,), PAUSE, (FLARE,), PAUSE, (BATTLE,), (BATTLE,), END),
        (*once_says(1, line('KEFKA: It didn\'t even', 'FEEL that!'), (0xFC, 0x01, 2, 2)), END)),
    monsters.LEO: (((BATTLE,), PAUSE, one_of(BATTLE, BATTLE, NONE), PAUSE, (0xF4, SHOCK, SHOCK, NONE), END), (END,)),
    monsters.SHADOW: (
        ((0xFC, 0x15, 0, 0), (BATTLE,), (0xF9, 1, 0, 0),
         line('KEFKA: Ouch!! Why, you…!'), PART_END,
         (0xFC, 0x06, ITSELF, 1), (0xFC, 0x15, 0, 2), (0xF9, 1, 0, 2), line("SHADOW: I'm not finished yet…"),
         line('KEFKA: Stay DOWN, will you!?'), (BATTLE,), PART_END,
         one_of(BATTLE, NONE, NONE), END),
        (END,)),
    # Nothing touches him, and Kefka has no magic left (src/battle/kefkas_side.c): there is only running away, and what is
    # said tells him so, more plainly each turn.
    monsters.PURSUER: (
        (trials.once(0)[0], trials.once(0)[1], line("SABIN: You're not going", 'anywhere, Kefka!'),
         line('KEFKA: Not NOW! That poison', 'took ALL of my magic!'), PART_END,
         (BATTLE,), PAUSE, line("KEFKA: I can't touch him!", "I'd better RUN for it!"),
         (BATTLE,), PAUSE, line('KEFKA: No magic, no Tinctures…', 'Nothing left to do but RUN!'),
         one_of(BATTLE, PUMMEL, BATTLE), PAUSE, line('KEFKA: Stay and fight? ME!?', "I'm RUNNING!"), END),
        (*once_says(1, line('SABIN: Is that the best', 'you can do?'), trials.struck_by_command(trials.FIGHT)), END)),
}

# ---- the monsters ----

FIRE, ICE, BOLT, WIND, HOLY, EARTH = 0x01, 0x02, 0x04, 0x10, 0x20, 0x40
NO_AILMENT = 0x10FDFF                   # they can be slowed
NAME_HIDDEN, NATURE, TRAITS = 0x04, 23, 24
KEFKAS_LEVEL = 25
UMARO = 272                             # what a blow looks like
ESPERS = {                              # name, picture, whether it is turned round; place; what it is like
    monsters.FENRIR: ('Fenrir', 408, True, (48, 40), dict(hp=4600, attack=24, magic=5, weak=FIRE)),
    monsters.TERRATO: ('Terrato', 388, False, (24, 64), dict(hp=5000, attack=24, magic=2, weak=ICE, absorbs=EARTH)),
    monsters.PALIDOR: ('Palidor', 393, True, (16, 40), dict(hp=4400, attack=20, magic=6, weak=BOLT, absorbs=WIND)),
    monsters.STARLET: ('Starlet', 409, False, (40, 32), dict(hp=3600, attack=20, magic=5)),
    monsters.ALEXANDR: ('Alexandr', 398, False, (16, 10), dict(hp=4000, attack=24, magic=1, absorbs=HOLY)),
    monsters.BAHAMUT: ('Bahamut', 397, False, (16, 8), dict(
        hp=30000, attack=22, magic=7, level=KEFKAS_LEVEL + 10, defence=230, magic_defence=250)),
}
OTHERS = {monsters.LOCKE: 'Locke', monsters.EDGAR: 'Edgar', monsters.SABIN: 'Sabin', monsters.LEO: 'Leo',
          monsters.SHADOW: 'Shadow', monsters.PURSUER: 'Sabin'}
PUT_TOGETHER = {398: 262, 397: 281}     # whose pictures are in pieces, and the animation that has them whole


def esper_record(like, hp, attack, magic, weak=0, absorbs=0, level=KEFKAS_LEVEL, defence=110, magic_defence=140):
    record = list(trials.MONSTER.unpack(like))
    record[0:7] = NO_AILMENT, 0, 0, hp, 9999, 0, 0
    record[7:19] = level, 33, attack, 100, 0, 0, defence, magic_defence, magic, absorbs, 0, weak
    record[NATURE] = 0
    record[TRAITS] = 0x08 | 0x10 | 0x20 | 0x80      # no running, scanning, sketching, controlling
    return trials.MONSTER.pack(*record)


# ---- their pictures ----

TILE = 64
SIDE = 16


def sheet_of(pack, number):
    """The tiles of a picture by their places in 16 rows of 16, its colours and its size."""
    size, _ = pack.shape('enemy_pictures')
    record = pack.data('enemy_pictures')[number * size:(number + 1) * size]
    first, colours, width, height = struct.unpack_from('<IHBB', record)
    rows, tiles, at = struct.unpack_from('<16H', record, 8), {}, first * TILE
    data = pack.data('enemy_picture_tiles')
    for place in range(SIDE * SIDE):
        if rows[place // SIDE] >> place % SIDE & 1:
            tiles[place] = data[at:at + TILE]
            at += TILE
    return tiles, colours, width, height


def turned(tile, across, down=False):
    rows = [tile[n:n + 8] for n in range(0, TILE, 8)]
    if across:
        rows = [row[::-1] for row in rows]
    return b''.join(rows[::-1] if down else rows)


def put_together(pack, tiles, animation):
    """The picture as an animation's first whole frame has it, from pieces of two by two tiles."""
    _, _, _, frame, _, width, height = struct.unpack_from('<IIHHBBB', pack.data('anim_pictures'), animation * 16)
    first, end = struct.unpack_from('<2I', pack.data('anim_frame_starts'), frame * 4)
    whole = {}
    for part in range(first, end):
        column, row, tile, across, down = struct.unpack_from('<3B2?', pack.data('anim_frame_parts'), part * 5)
        for corner in range(4):
            x, y = corner % 2, corner // 2
            piece = tiles.get(tile + x + SIDE * y)
            if piece and any(piece):
                to = (row * 2 + (1 - y if down else y)) * SIDE + column * 2 + (1 - x if across else x)
                whole[to] = turned(piece, across, down)
    return whole, width * 2, height * 2


def put_picture(pack, number, of, turn):
    tiles, colours, width, height = sheet_of(pack, of)
    if of in PUT_TOGETHER:
        tiles, width, height = put_together(pack, tiles, PUT_TOGETHER[of])
    if turn:
        tiles = {place // SIDE * SIDE + width - 1 - place % SIDE: turned(tile, True) for place, tile in tiles.items()}
    rows = [0] * SIDE
    for place in tiles:
        rows[place // SIDE] |= 1 << place % SIDE
    first = pack.shape('enemy_picture_tiles')[1]
    pack.add('enemy_picture_tiles', b''.join(tiles[place] for place in sorted(tiles)))
    pack.put('enemy_pictures', monsters.picture_of(number),
             struct.pack('<IHBB16H', first, colours, width, height, *rows))


# ---- into the game's data ----

def element(pack, name, number):
    size, _ = pack.shape(name)
    return pack.data(name)[number * size:(number + 1) * size]


def put_scenes(pack):
    """The original's two scenes at the Gate, the second in two parts: between them he is with the Espers."""
    starts = struct.unpack('<%dH' % SCENES, pack.data('battle_scenes'))

    def steps_of(number):
        data, at, steps = pack.data('scene_steps'), starts[number], []
        while not steps or steps[-1][0] != SCENE_END:
            step = bytearray(data[at * SCENE_STEP:(at + 1) * SCENE_STEP])
            if step[2] == OLD_KEFKA:
                step[2] = KEFKA
            steps.append(bytes(step))
            at += 1
        return steps

    def bare(kind):
        return bytes((kind,)).ljust(SCENE_STEP, b'\0')

    second = steps_of(FLATTENS)
    if second[FLATTENS_MIDDLE - 4][0] != 5 or second[FLATTENS_MIDDLE][0] != 5:
        raise ValueError('the scene at the Gate is not what it was')
    for steps in (steps_of(TAUNTS), second[:FLATTENS_MIDDLE] + [bare(SCENE_CLOSE), bare(SCENE_END)],
                  [bare(SCENE_OPEN)] + second[FLATTENS_MIDDLE:]):
        pack.add('battle_scenes', struct.pack('<H', pack.shape('scene_steps')[1]))
        pack.add('scene_steps', b''.join(steps))


def like_the_original(pack, number, original, people=None, monster=None, place=0):
    """A battle with the record and the formation of one of the original's."""
    for name in ('formation_records', 'battle_records', 'battle_formations'):
        pack.put(name, number, element(pack, name, original))
    record = bytearray(element(pack, 'battle_records', number))
    record[2] = 1                       # no tune and no scene after it
    record[8] = 1                       # and it is not noted
    record[0] = FACE_TO_FACE            # he on the left; at the Gate the original has him come up behind them
    if people is not None:
        record[5:7] = 1, people
    pack.put('battle_records', number, record)
    if monster is not None:
        who = [trials.EMPTY] * 6
        who[place] = monster
        pack.put('formation_records', number, struct.pack('<6H2B', *who, 1 << place, 0))


def build(pack, english):
    """Behind the battles of the chapter before."""
    for name in ('formation_records', 'battle_records', 'battle_formations'):
        size, count = pack.shape(name)
        if count != FIRST:
            raise ValueError('unexpected formation count')
        pack.add(name, bytes(COUNT * size))
    for group in GROUPS:
        pack.add('party_battles', bytes((1, 0, 0xFF, 0xFF, 0xFF, 0)) + b''.join(GUEST.pack(*one) for one in group))
    put_scenes(pack)

    for number, like in ((monsters.AT_THE_GATE, EMPTY_ONE), (monsters.KEFKAS_SHADOW, HIS_SHADOW)):
        record = bytearray(element(pack, 'monster_records', like))
        record[20 + 16] |= NAME_HIDDEN
        pack.put('monster_records', number, record)
        trials.put_monster(pack, number, like)
    answer = element(pack, 'monster_scripts', HIS_SHADOW)[2:]       # it does nothing by itself, but falls as it did
    pack.put('monster_scripts', monsters.KEFKAS_SHADOW, struct.pack('<H', nothing_to_do(pack)) + answer)

    like = element(pack, 'monster_records', UMARO)
    for number, (_, picture, turn, _, figures) in ESPERS.items():
        pack.put('monster_records', number, esper_record(like, **figures))
        trials.put_monster(pack, number, UMARO)
        put_picture(pack, number, picture, turn)
    for number, scripts in SCRIPTS.items():
        trials.put_script(pack, number, scripts)

    like_the_original(pack, AT_THE_GATE, GATE_BATTLE, GATE_FIGHTERS, monsters.AT_THE_GATE)
    for number in (GATE_OPENS, FLATTENED):
        like_the_original(pack, number, GATE_BATTLE + 1, GATE_WATCHERS, monsters.AT_THE_GATE)
    for n, (number, (_, _, _, place, _)) in enumerate(ESPERS.items()):
        trials.put_battle(pack, FIRST_ESPER + n, (number,), (6, 1, 0, *place), trials.STRONG_SONG, party=ALONE)
    like_the_original(pack, WITH_LEO, LEOS_BATTLE, IN_THAMASA, monsters.KEFKAS_SHADOW, 1)
    like_the_original(pack, WITH_SHADOW, COLOSSEUM_SHADOW, WITH_ASSASSIN)
    like_the_original(pack, WITH_SABIN, COLOSSEUM_SHADOW, PURSUED)

    texts = pack.blocks_of('enemy_texts')
    texts[FIRST_TEXT:FIRST_TEXT + len(TEXTS)] = [trials.said(lines) for lines in TEXTS]
    if len(texts) != 256:
        raise ValueError('too many texts')
    pack.change_blocks('enemy_texts', texts)
    if english:
        for number, name in [(number, one[0]) for number, one in ESPERS.items()] + list(OTHERS.items()):
            pack.put('monster_names', number,
                     words.menu_codes(name, 'us', words.NAME_BLANK).ljust(trials.NAME_LETTERS, b'\xff'))


def nothing_to_do(pack):
    """A script without anything in it."""
    pack.add('script_steps', bytes((0xFF,)).ljust(4, b'\0'))
    return pack.shape('script_steps')[1] - 1
