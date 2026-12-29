"""kefka_factory.py: the Magitek Factory, on the night before the heroes come: how Kefka takes Ifrit and Shiva out of it.

His captive has nothing left (kefka_room.py), and Cid lets nobody near the six Espers in the hall. So Kefka finds out in
Cid's workroom what would bring him out of there, and tells him a lie. By night his own men put two Espers that are used
up into the tubes of the two he wants, and those ride down to his chamber on the factory's belts: he has to be at each
switch before they are, and the last of them is the crane (src/field/kefka_factory.c). In his chamber he does it himself.
In the morning the two have to go; from there on it is the original's, down to the laboratory.
"""
import struct

from . import (kefka_crown, kefka_gate, kefka_infusion as rig, kefka_room, kefka_slots, kefka_study as study,
               kefka_trials as trials, kefka_workrooms as rooms, story_choice)
from .event_writer import (CAMERA, DOWN, DOWN_LEFT, HIDE, JUMP, JUMP_HIGH, LEADER, LEFT, RIGHT, SHOW, UP, face, pose, put,
                           rest, speed, walk)
from .kefka_common import (AFTER_A_BATTLE, BUTTON_A, FACES, FAMOUS_LAUGH, FLOOR, FROM_LEFT, IS_CID, IS_KEFKA,
                           IS_SOLDIER, KEFKA, KEFKAS_THEME, KNEELS, LAUGHS, LIES, NO_DASH, NO_SONG, NOTHING, PRESENT,
                           SHOCKED, SONG, SONG_DIES_AWAY, SONG_HELD, SOUND, STARTS, STUDY, WORKROOM, arrive, fade_in,
                           fade_out, play_on)

# ---- the maps ----

NIGHT, HALL, SHOP, CHAMBER = 446, 447, 448, 449         # src/field/kefka_factory.c and infusion.c have the first and the last
FACTORY_ITSELF, HALL_ITSELF = 263, 274  # as the heroes know them

(MAN, IFRIT, SHIVA, OPERATOR, SCOUT, THIEF, GENERAL, LIFT) = range(0x10, 0x18)      # in the morning
(ESPERS, HIS_CAPTIVES_PLACE, OUT_OF_THE_CELLS) = 0x10, 0x11, 0x14       # in the hall: six, and the tubes of Ifrit and Shiva
CID, CELES, LOCKE, WEST, EAST, THIRD_MAN, FOURTH_MAN, SPENT_1, SPENT_2 = range(0x1C, 0x25)
# On the night. The first are the pieces that ride the belts of the original.
(IFRIT_RIDES, SHIVA_RIDES, MISSED, CREWMAN, GOSSIP_1, GOSSIP_2, FOREMAN, MECHANIC, ARMOR) = range(0x17, 0x20)
PIECES = 7
(CAPTIVE, IFRIT_LIES, SHIVA_WAITS, GUARD_1, GUARD_2, MESSENGER) = range(0x10, 0x16)       # in the chamber
IS_LOCKE, IS_CELES = (1, 1), (6, 0)
IFRITS_LOOK, SHIVAS_LOOK = (0x48, 3), (0x4A, 0)
EMPTY_ARMOR = 0x40
OF_IFRIT, OF_SHIVA = 8, 9               # among the original factory's objects

FLOOR_PEOPLE = ((42, 31, IS_SOLDIER, LEFT, 'searchers'), (38, 35, IS_SOLDIER, DOWN, 'operator'),
                (46, 37, IS_SOLDIER, LEFT, NOTHING), (36, 33, IS_LOCKE, RIGHT, NOTHING), (37, 33, IS_CELES, RIGHT, NOTHING))
FLOOR_SQUARES = tuple((x, 38, 'at the chute') for x in range(39, 42))
OFFICE_PEOPLE = OFFICE_SQUARES = RESEARCH_PEOPLE = LAB_SQUARES = ()  # nobody goes there any more
HALL_PEOPLE = ((10, 12, IS_CID, UP, 'cid'), (10, 14, IS_CELES, DOWN, NOTHING), (9, 13, IS_LOCKE, RIGHT, NOTHING),
               (9, 21, IS_SOLDIER, RIGHT, 'attendant'), (18, 11, IS_SOLDIER, LEFT, 'belt guard'),
               (9, 18, IS_SOLDIER, UP, NOTHING), (11, 18, IS_SOLDIER, UP, NOTHING))
HALL_SQUARES = ((10, 26, 'leaves the hall'), (8, 18, 'looks at ifrit'),
                (12, 18, 'looks at shiva'), (13, 18, 'looks at shiva'), (10, 9, 'main switch'))
DOOR = rooms.WORKROOM_DOOR, rooms.FLOOR - 1
SHOP_SQUARES = ((*DOOR, 'leaves the workroom'),
                *((x, y, ('her papers' if x < 14 else 'orders to sign') + where)
                  for x in range(12, 16) for y, where in ((12, ' from above'), (15, ''))),
                *((x, 12, 'reports') for x in (10, 11)), (6, 14, 'his notes'), (6, 15, 'his notes'))
NIGHT_PEOPLE = ((1, 1, IS_SOLDIER, DOWN, 'past the switch'), (11, 9, IS_SOLDIER, RIGHT, 'crewman'),
                (22, 20, IS_SOLDIER, DOWN, NOTHING), (22, 21, IS_SOLDIER, UP, NOTHING),
                (31, 21, IS_SOLDIER, LEFT, 'foreman'), (39, 42, IS_SOLDIER, UP, 'mechanic'),
                (37, 41, IS_SOLDIER, DOWN, NOTHING))
NIGHT_SQUARES = (*((20, 20 + n, 'gossips from %d' % n) for n in range(3)),
                 *((29, y, 'foreman') for y in (20, 21, 22)), *((x, 38, 'mechanic') for x in range(39, 42)))
CHAMBER_PEOPLE = ((12, 16, IFRITS_LOOK, DOWN, NOTHING), (11, 16, SHIVAS_LOOK, DOWN, NOTHING),
                  (10, 17, IS_SOLDIER, RIGHT, NOTHING), (11, 17, IS_SOLDIER, UP, NOTHING),
                  (*study.DOOR, IS_SOLDIER, UP, NOTHING))

# ---- event flags ----

# TALKED: Cid will not go. PAPERS: what he keeps of Celes's. SIGNED: an order with his name to it. SWAPPED: the two are
# out of the hall. IN_THE_LAB: the heroes are there.
(FIRST_SWITCH, SECOND_SWITCH, THIRD_SWITCH, ONE_FELL, FROM_IFRIT, FROM_SHIVA) = range(0x3A1, 0x3A7)
TALKED, PAPERS, SIGNED, BOOTS = range(0xEC, 0xF0)
(SWAPPED, IN_THE_LAB, BY_THE_CRANE) = 0x3A7, 0x3A8, 0x3A9
SWITCHES = FIRST_SWITCH, SECOND_SWITCH, THIRD_SWITCH
FLAGS = *range(0x3A1, 0x3AA), *range(0xEC, 0xF0)

# ---- orders to src/field/kefka_factory.c ----

BELT_STARTS, BELT_STOPS, BELT_WAITS, CRANE, CRANE_STANDS = range(5)
FROM_THE_GATE, FROM_THE_FIRST_SWITCH, IN_THE_LOWER_ROOM = 0 | 2 << 8, 0 | 17 << 8, 1
AT_THE_CRANE = 28, 52

# ---- music and sounds ----

DEVILS_LAB, GESTAHLS, CELESS = 0x47, 0x1B, 0x12
AT_A_VOLUME, SOUND_REQUEST, SONG_VOLUME = 0xEF, 0xF6, 0x81
SOFT = 0x60
LEVER, CLANG, CRASH, CURRENT, MOTOR = 0x15, 0xBA, 0xBB, 0x50, 0xDF
RED, BLUE, PURPLE = 0x20, 0x80, 0xA0        # of a flash
KEFKAS_LEVEL = 21
STANDS_STILL, WALKS = b'\xC7', b'\xC6'     # while he moves
DEFEAT_LEADS_TO = kefka_gate.DEFEAT_LEADS_TO
COMMANDS, ARMS_OUT = 0x17, 0x16         # poses


def order(s, number, value=0):
    s.do(*kefka_slots.order(kefka_slots.FACTORY, number, value))


def silence(s):
    s.do(SONG, NO_SONG)


def shakes(s, quarters=2, sound=CRASH):
    s.do(SOUND, sound, 0x58, 0xF2)      # one jolt, which dies away
    s.quarters(quarters)


# ---- into the game's data ----

def persons(rows):
    return [(event, PRESENT, x, y, *picture, 2, 0, facing, *[0] * 14) for x, y, picture, facing, event in rows]


def of_the_original(pack, row, number, which):
    first = struct.unpack_from('<H', pack.data('map_object_starts'), 2 * number)[0]
    return [(NOTHING, PRESENT, *row.unpack_from(pack.data('map_objects'), (first + n) * row.size)[2:]) for n in which]


def hall_people(pack, row):
    # Those that go back into the tubes lie in the aisle for a moment.
    lying = of_the_original(pack, row, HALL_ITSELF, (HIS_CAPTIVES_PLACE - ESPERS, OUT_OF_THE_CELLS - ESPERS))
    return (of_the_original(pack, row, HALL_ITSELF, range(2 * kefka_crown.ESPERS)) + persons(HALL_PEOPLE)
            + [(event, PRESENT, x, 17, *rest_of_it) for x, (event, _, _, _, *rest_of_it) in zip((9, 11), lying)])


def night_people(pack, row):
    return (of_the_original(pack, row, FACTORY_ITSELF, (*range(PIECES), OF_IFRIT, OF_SHIVA)) + persons(NIGHT_PEOPLE))


def chamber_people(pack, row):
    return study.people(pack, row) + persons(CHAMBER_PEOPLE)


def workroom(pack, record):
    """Cid's workroom, as it was put together, but that somebody can walk about in it: its floor was a wall to everybody."""
    FLOOR_BYTES, BY_THE_WALLS = (0x02, 0x8F), (0x03, 0x8F)
    size, _ = pack.shape('map_tile_properties')
    at = record[study.TILE_PROPERTIES] * size
    properties = bytearray(pack.data('map_tile_properties'))
    layout = pack.blocks_of('map_layouts')[struct.unpack_from('<H', record)[0]]
    for x, y, values in (*((x, y, FLOOR_BYTES) for x in (8, 9) for y in (17, 18)), (*DOOR, BY_THE_WALLS)):
        kind = layout[y * study.SIDE + x]
        properties[at + kind], properties[at + 256 + kind] = values
    pack.change('map_tile_properties', bytes(properties))
    return record


MAPS = (kefka_slots.Map(NIGHT, FACTORY_ITSELF, 'night opens', night_people, NIGHT_SQUARES, None, 62),
        kefka_slots.Map(HALL, HALL_ITSELF, 'hall opens', hall_people, HALL_SQUARES, None, 51),
        kefka_slots.Map(SHOP, WORKROOM, 'shop opens', (), SHOP_SQUARES, workroom),
        kefka_slots.Map(CHAMBER, STUDY, 'chamber opens', chamber_people))


def battles(pack):
    # Append to the bonus formations. Even an empty slot can have engine
    # semantics (574 and 575 are the Colosseum).
    for name in ('formation_records', 'battle_records', 'battle_formations'):
        size, count = pack.shape(name)
        if count != 645:
            raise ValueError('unexpected formation count')
        pack.add(name, bytes(4 * size))
    # Separate from the pair's switching script in the pit. Match in_tube in monster_setup.c.
    for n, monster in enumerate((265, 264)):
        trials.put_battle(pack, WITH_IFRIT + n, (monster,), (0, 1, 0, 0x40, 0x30), 1)
        index = pack.shape('monster_scripts')[1]
        pack.add('monster_scripts', bytes(4))
        asked, noted = trials.once(0)
        speech = (asked, noted, (0xF3, 180 + n, 0), trials.PART_END)
        trials.put_script(pack, index, (((n,), trials.PAUSE, *speech, (trials.BATTLE,), trials.END), (trials.END,)))
    # The machine's own script and picture, and the music of the night goes on.
    trials.put_battle(pack, WITH_ARMOR, (159,), (0, 1, 0, 0x40, 0x30), trials.SONG_GOES_ON)
    texts = pack.blocks_of('enemy_texts')
    texts[180:182] = [trials.said(lines) for lines in (
        ("IFRIT: Enough, human!", "I'll burn you to ashes!"),
        ("SHIVA: You lied to me!", "I'll freeze your heart!"))]
    pack.change_blocks('enemy_texts', texts)


WITH_IFRIT, WITH_SHIVA, _, WITH_ARMOR = range(645, 649)
IN_THE_FACTORY, IN_THE_CASTLE = 29, 20  # what is behind a battle


def fight(s, formation, ground, lost):
    """lost: the script that begins if he is beaten."""
    s.do(DEFEAT_LEADS_TO)
    s.to(lost)
    s.do(0x69, 0, ground, struct.pack('<H', formation))
    s.call(AFTER_A_BATTLE)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    recovers(s)


def recovers(s):
    s.do(0x88, LEADER, 0, 0, 0x8B, LEADER, 0x7F, 0x8C, LEADER, 0x7F)


def beaten(s, label):
    """After a lost battle; the picture is dark, and there is no music."""
    s.label(label)
    recovers(s)
    s.flag(SONG_HELD)
    silence(s)


# ---- the chapter ----

def beginning(s, original):
    s.label('factory chapter')
    story_choice.introduce(s, "Narshe has held out, and the frozen Esper with it.\n"
                              "Kefka comes home to Vector empty-handed…")
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, 0x29, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(0xA4, KEFKA, KEFKAS_LEVEL, 0x7F, 1, 1, 0x7F, 6, 6)
    for spell in rig.NARSHE:
        kefka_room.teach(s, spell)
    for flag in (SONG_HELD, NO_DASH, *FLAGS, *rig.FLAGS):
        s.flag(flag, False)
    s.flag(rig.CHAIR_GONE)              # it has not stood in the hall since he took his own away
    order(s, BELT_STOPS)
    s.do(DEFEAT_LEADS_TO)
    s.to('back to the choice')
    chamber(s)
    hall_by_day(s)
    the_lie(s)
    the_workroom(s)
    night_shift(s)
    with_ifrit_and_shiva(s)
    morning(s, original)
    on_the_ledge(s)
    laboratory(s, original)
    entrances(s, original)


def chamber(s):
    """Back from Narshe. There is nothing left in his captive."""
    s.label('from chamber')
    s.do(AT_A_VOLUME, GESTAHLS, SOFT)
    arrive(s, CHAMBER, *study.ENTERS_AT, UP)
    s.do(0x42, IFRIT_LIES, 0x42, SHIVA_WAITS, 0x42, GUARD_1, 0x42, GUARD_2)
    s.below = True                      # the window, for the Esper is high on the screen
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, study.ENTERS_AT[1] - study.STANDS_AT[1]), rest(4), face(DOWN), rest(4))
    s.say("KEFKA: Three days on the road, and I STILL can't feel my toes!")
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(4))
    s.say("KEFKA: One little Esper in a block of ice, and those Returners wouldn't let me have it!")
    s.move(LEADER, face(UP), rest(4))
    study.look_up(s, 1)
    s.say("KEFKA: But YOU'LL help me, won't you? You always do!")
    s.do(SONG_DIES_AWAY, 0x60)
    s.quarters(6)
    s.say("The Esper hangs still in the glass.")
    s.move(LEADER, walk(UP, 1), pose(kefka_room.REACHES), rest(8), face(UP), rest(4))
    s.say("KEFKA: Not a spark! Not even enough to light a candle!")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Cid has six of them… Ifrit! With all that fire, I'd have melted that whole mountain! And Shiva…")
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(DOWN))
    s.say("KEFKA: And he won't let a soul go near them! We'll see about THAT!")
    study.look_down(s, 1)
    s.do(0x39)
    s.below = False
    s.move(LEADER, speed(2), walk(DOWN, 5))     # through the door
    fade_out(s)
    silence(s)


# ---- Cid's hall ----

def hall_by_day(s):
    s.label('from hall')
    arrive(s, HALL, 10, 25, UP, name=True)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 3))
    s.label('the hall is his')
    play_on(s)

    s.label('attendant')
    s.when(PAPERS, 'attendant wonders')
    s.when(TALKED, 'attendant knows')
    s.say("SOLDIER: The Professor hasn't left this hall for nine days, Sir. He sleeps on the floor.")
    s.back()
    s.label('attendant knows')
    s.say("SOLDIER: His workroom, Sir? It's the first door outside. He never locks it.")
    s.back()
    s.label('attendant wonders')
    s.say("SOLDIER: Poor Professor. He talks to those Espers as if they could hear him…")
    s.back()

    s.label('belt guard')
    s.say("SOLDIER: The belts are down that way, Sir. When an Esper's used up, that's where it goes.")
    s.say("SOLDIER: There was one the Professor couldn't bring himself to throw out. It's down in the cells, what's left of it.")
    s.back()

    for name, ways, first, answer in (
            ('ifrit', (LEFT, UP), "IFRIT\nToo weak. No more drawing.\n                         Cid",
             "KEFKA: Too weak? I can feel the heat from HERE!"),
            ('shiva', (RIGHT, UP), "SHIVA\nToo weak. No more drawing.\n                         Cid",
             "She isn't looking at him. She's watching the tube across the hall.")):
        s.label('looks at ' + name)
        s.when(BUTTON_A, NOTHING, False)
        s.when(FACES + ways[0], 'reads of ' + name)
        s.when(FACES + ways[1], NOTHING, False)
        s.label('reads of ' + name)
        s.say(first)
        s.say(answer)
        s.back()

    s.label('main switch')
    s.when(BUTTON_A, NOTHING, False)
    s.when(FACES + UP, NOTHING, False)
    s.say("The main switch. Somebody has shut it off.")
    s.say("KEFKA: So THAT'S why it's so quiet in here!")
    s.back()

    s.label('leaves the hall')
    s.when(TALKED, 'to the workroom')
    s.say("KEFKA: Not so fast! I came here to have a word with the Professor!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()
    s.label('to the workroom')
    fade_out(s)
    s.label('from shop')
    arrive(s, SHOP, rooms.WORKROOM_DOOR, rooms.FLOOR, DOWN)
    fade_in(s)
    s.move(LEADER, speed(2), walk(DOWN, 1))
    play_on(s)
    s.label('from talked')
    s.go('from hall')


def the_lie(s):
    s.label('from lie')
    s.go('from hall')
    s.label('cid')
    s.when(TALKED, 'cid again')
    s.flag(TALKED)
    s.say("CID: I've stopped the drawing. Those two are dying. Nobody lays a hand on them.")
    s.say("KEFKA: And a good day to YOU, Professor!")
    s.move(CID, STARTS, face(UP), rest(6))
    s.say("CID: …Kefka.")
    s.move(LEADER, rest(6))
    s.say("KEFKA: What's the matter? You can't even look at me! And I'm your finest work!")
    s.quarters(4)
    s.say("CID: What do you want?")
    s.say("KEFKA: Why, nothing! You look tired, that's all! Go on home. I'll look after them for you!")
    s.say("CID: I'm not leaving this hall. Not while they're still breathing.")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Hmph! There must be SOMETHING he'd come running for…")
    s.say("KEFKA: Now, what does he keep in that workroom of his?")
    s.back()

    s.label('cid again')
    s.say("CID: Leave me alone, Kefka. I have work to do.")
    s.when(PAPERS, 'three baits')
    s.ask(None, ("The Emperor wants you!", 'bait emperor'), ("Your workroom's on fire!", 'bait fire'),
          ("(Leave him)", NOTHING))
    s.label('three baits')
    s.ask(None, ("The Emperor wants you!", 'bait emperor'), ("Your workroom's on fire!", 'bait fire'),
          ("Celes is back!", 'bait celes'), ("(Leave him)", NOTHING))
    s.label('bait emperor')
    s.say("CID: Then let him send a guard for me. He'd never send YOU.")
    s.go('no bait')
    s.label('bait fire')
    s.say("CID: The stove's been out for nine days, Kefka.")
    s.label('no bait')
    s.move(LEADER, face(DOWN), rest(6))
    s.when(PAPERS, 'he has read them')
    s.say("KEFKA: Stubborn old goat! There must be something he cares about. I'd better go through his workroom!")
    s.back()
    s.label('he has read them')
    s.say("KEFKA: No, no… Think! What did he keep in that folder?")
    s.back()

    s.label('bait celes')
    s.say("KEFKA: Celes is back, Professor!")
    silence(s)
    s.say("KEFKA: She's asking for you!")
    s.quarters(3)
    s.move(CID, STARTS, face(DOWN), rest(6))
    s.say("CID: Celes…?\nIs she hurt!?")
    s.quarters(2)
    s.say("KEFKA: She's down at the gate. They say she's a spy now. But YOU don't believe that, do you?")
    s.quarters(3)
    s.say("CID: Celes, a spy…? No! Let me through!")
    s.do(0x78, CID, 0x78, LEADER)
    s.when(FACES + UP, 'round him')
    s.move(CID, speed(3), walk(DOWN, 14), HIDE, wait=False)
    s.go('he runs')
    s.label('round him')
    s.move(CID, speed(3), walk(RIGHT, 1), walk(DOWN, 9), walk(LEFT, 1), walk(DOWN, 5), HIDE, wait=False)
    s.label('he runs')
    s.quarters(3)
    s.move(LEADER, face(DOWN))
    s.until_done(CID)
    s.quarters(3)
    s.do(SONG, DEVILS_LAB)
    s.flag(SONG_HELD)
    s.move(LEADER, LAUGHS * 4, face(DOWN), rest(4))
    s.say("KEFKA: Look at him go! And he never even asked who told me!")
    s.move(LEADER, face(LEFT), rest(4))
    s.say("KEFKA: You there! Fetch my men! And get that wreck out of the cells!")
    s.say("SOLDIER: But, Sir… The Professor's orders…")
    s.say("KEFKA: The Professor has gone for the night! Would YOU like to go with him?")
    the_swap(s)


def the_workroom(s):
    s.label('leaves the workroom')
    s.when(PAPERS, 'back to the hall')
    s.say("KEFKA: There must be something in here that would get him out of that hall…")
    s.ask(None, ("Look around", 'looks around'), ("Go back", 'back to the hall'))
    s.label('looks around')
    s.move(LEADER, speed(2), walk(DOWN, 1))
    s.back()
    s.label('back to the hall')
    fade_out(s)
    arrive(s, HALL, 10, 25, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 3))
    play_on(s)

    def at_the_bench(name):
        """With the A button, from either side."""
        for where, way in ((' from above', DOWN), ('', UP)):
            s.label(name + where)
            s.when(BUTTON_A, NOTHING, False)
            s.when(FACES + way, name + ', read')
            s.back()
        s.label(name + ', read')

    at_the_bench('her papers')
    s.when(PAPERS, 'papers again')
    s.do(SONG_DIES_AWAY, 0x40)
    s.say("A thick folder, tied with a ribbon. There's only one word on the cover…\n            CELES")
    s.quarters(3)
    silence(s)
    s.do(AT_A_VOLUME, CELESS, SOFT)
    s.quarters(2)
    s.say("“She took her first steps today. Straight up to the biggest machine in the hall. She patted it.”")
    s.say("“Six years old. She froze her soup at the table and laughed so hard she fell off her chair.”")
    s.say("“She leaves for Maranda in the morning. A general! She asked me if I was proud. I said that I was.”")
    s.say("“They tell me she's turned traitor. If I could only talk to her…”")
    s.move(LEADER, rest(10), face(LEFT), rest(8), face(RIGHT), rest(6))
    s.say("KEFKA: He wrote down her first steps… And what did he write about ME? “No more subjects”!")
    s.quarters(3)
    s.move(LEADER, rest(8), face(DOWN), rest(6))
    silence(s)
    s.say("KEFKA: ……Wait! So THAT'S who he'd come running for!")
    s.flag(PAPERS)
    s.back()
    s.label('papers again')
    s.say("KEFKA: Celes, Celes, Celes! What did she ever do to deserve a RIBBON!?")
    s.back()

    at_the_bench('orders to sign')
    s.when(SIGNED, NOTHING)
    s.say("Transfer orders. The Professor has signed the whole pile, and left the rest for his men to fill in.")
    s.say("KEFKA: Tsk, tsk! How careless, Professor!")
    s.say("Took a signed order!")
    s.flag(SIGNED)
    s.back()

    s.label('reports')
    s.when(BUTTON_A, NOTHING, False)
    s.when(FACES + UP, NOTHING, False)
    s.say("Reports on the Magitek Knights, in order. The first one is missing.")
    s.say("KEFKA: Of course it's missing! I burned it!")
    s.back()

    s.label('his notes')
    s.when(BUTTON_A, NOTHING, False)
    s.when(FACES + LEFT, NOTHING, False)
    s.say("“Ifrit and Shiva grow weaker every day. If one is moved, the other will not eat or sleep.\fI never asked them why.”")
    s.back()


def the_swap(s):
    """By night: the captive and the one out of the cells are put where Ifrit and Shiva were."""
    fade_out(s)
    s.label('from swap')
    s.do(SONG, DEVILS_LAB)
    s.flag(SONG_HELD)
    arrive(s, HALL, 10, 15, DOWN)
    s.do(0x42, CID, 0x41, THIRD_MAN, 0x41, FOURTH_MAN, 0x41, SPENT_1, 0x41, SPENT_2)
    s.quarters(4)
    fade_in(s)
    s.quarters(2)
    s.say("SOLDIER: Here they are, Sir. The one from your chamber, and the one from the cells. They weigh next to nothing…")
    s.move(LEADER, speed(2), walk(DOWN, 2), face(LEFT), rest(6))
    s.say("KEFKA: You wanted me to take you back, didn't you? Well, here we ARE!")
    s.move(LEADER, rest(10), face(RIGHT), rest(3), face(DOWN), rest(3))
    s.say("KEFKA: Well? What are you two waiting for? Out with the fresh ones, and in with these!")
    s.say("SOLDIER: But, Sir, in the morning the Professor's going to see that…")
    s.say("KEFKA: Shhhh! Put out the lights, and get to work!")
    fade_out(s)
    s.quarters(3)
    s.do(SOUND, LEVER)
    s.quarters(3)
    s.do(SOUND, CLANG)
    s.quarters(4)
    s.flag(SWAPPED)
    arrive(s, HALL, 10, 15, UP)
    s.do(0x42, CID, 0x41, THIRD_MAN, 0x41, FOURTH_MAN)
    fade_in(s)
    s.move(LEADER, face(LEFT), rest(8), face(RIGHT), rest(8), face(UP))
    s.say("KEFKA: Six tubes and six Espers! He'll never know the difference!")
    s.move(LEADER, face(DOWN), rest(4))
    s.say("SOLDIER: The other two are on the belt, Sir. But if nobody throws the switches, they'll end up in the scrap!")
    s.say("KEFKA: Then I'll throw them MYSELF! Start it up!")
    fade_out(s)
    s.go('from night')


# ---- the night shift ----

def night_shift(s):
    s.label('from night')
    s.flag(SONG_HELD)
    s.do(SONG, DEVILS_LAB)
    arrive(s, NIGHT, 12, 7, DOWN)
    order(s, BELT_STARTS, FROM_THE_GATE)
    fade_in(s)
    s.move(LEADER, speed(2), walk(DOWN, 2), face(RIGHT))
    s.say("IFRIT: Shiva…\nAre you there…?")
    s.say("SHIVA: I'm right behind you.")
    s.move(CREWMAN, face(RIGHT), rest(2))
    s.say("SOLDIER: There they go, Sir! The first switch is by the scrap pit, on the lower floor. Two of our men are on duty there.")
    s.move(LEADER, face(LEFT), rest(2))
    s.say("KEFKA: They'd better be awake!")
    play_on(s)

    s.label('crewman')
    s.when(FIRST_SWITCH, 'crewman points on')
    s.say("SOLDIER: Down the stairs and across the floor, Sir! You've got to be at the switch before they are!")
    s.back()
    s.label('crewman points on')
    s.say("SOLDIER: The foreman has the next switch, Sir. All the way down, at the end of the corridor.")
    s.back()

    the_gossips(s)
    the_foreman(s)
    the_armor(s)
    the_crane(s)
    too_late(s)


def the_gossips(s):
    """Two soldiers by the belt talk about Narshe. Whatever he does to them, nobody guards it from then on."""
    for n in (2, 1, 0):                 # so many tiles below the lever's row
        s.label('gossips from %d' % n)
        s.when(FIRST_SWITCH, NOTHING)
        if n:
            s.move(LEADER, speed(2), walk(UP, n))
            s.go('gossips')
    s.label('gossips')
    s.move(LEADER, face(RIGHT), rest(3))
    s.say("SOLDIER: Fifty men he took to Narshe! And you know what he came back with?")
    s.say("SOLDIER: The Esper?")
    s.say("SOLDIER: A head cold!")
    s.quarters(2)
    s.say("SOLDIER: I heard he ran the whole way down the mountain!")
    s.move(LEADER, pose(SHOCKED), rest(5), face(RIGHT))
    s.say("KEFKA: I did NOT run!\nI was in a hurry!")
    s.move(GOSSIP_1, STARTS, rest(4), face(LEFT), wait=False)
    s.move(GOSSIP_2, STARTS, rest(4), face(LEFT))
    s.say("SOLDIER: S…Sir Kefka! We were just watching the belt!")
    s.ask(None, ("Go and guard Narshe!", 'to narshe on foot'), ("Give me your boots!", 'boots'))
    s.label('to narshe on foot')
    s.say("SOLDIER: Narshe? But, Sir, the transport doesn't leave until…")
    s.say("KEFKA: Who said anything about a transport? You like running so much!")
    s.go('gossips leave')
    s.label('boots')
    s.flag(BOOTS)
    s.say("SOLDIER: Our boots, Sir? But the floor's all grating…")
    s.say("KEFKA: Then you'd better not run!")
    s.do(SOUND, CLANG)
    s.quarters(2)
    s.say("Kefka drops two pairs of boots into the machinery.")
    s.label('gossips leave')
    s.move(GOSSIP_1, face(DOWN), rest(6), wait=False)
    s.move(GOSSIP_2, face(DOWN), rest(6))
    s.say("SOLDIER: ……Yes, Sir.")
    s.do(0x78, GOSSIP_1, 0x78, GOSSIP_2)
    out = walk(LEFT, 7), walk(DOWN, 8), HIDE        # along the corridor and down the ladder
    s.move(GOSSIP_2, speed(2), walk(DOWN, 1), *out, wait=False)
    s.move(GOSSIP_1, rest(2), speed(2), walk(DOWN, 2), *out, wait=False)
    s.quarters(3)
    s.move(LEADER, speed(2), walk(RIGHT, 1), face(UP), rest(2))
    s.do(SOUND, LEVER)
    s.flag(FIRST_SWITCH)
    s.quarters(1)
    s.say("KEFKA: There! And now for the next one, down the corridor!")
    s.until_done(GOSSIP_1)
    s.until_done(GOSSIP_2)
    play_on(s)


def the_foreman(s):
    s.label('foreman')
    s.when(SECOND_SWITCH, 'foreman agrees')
    s.when(FIRST_SWITCH, 'no order no switch', False)
    s.move(LEADER, face(RIGHT), rest(2))
    s.say("FOREMAN: Halt! Nothing goes through here at night. Not without an order!")
    s.label('what he says to him')
    s.when(SIGNED, 'with an order')
    s.ask(None, ("Remember the last two!", 'last two'), ("Do you know who I am!?", 'who he is'))
    s.label('with an order')
    s.ask(None, ("Here's your order!", 'shows it'), ("Remember the last two!", 'last two'),
          ("Do you know who I am!?", 'who he is'))
    s.label('who he is')
    s.say("FOREMAN: Yes, Sir. And I know the rules, too. No order, no switch.")
    order(s, BELT_WAITS, 0)
    s.move(LEADER, pose(SHOCKED), rest(5), face(RIGHT))
    s.quarters(6)
    order(s, BELT_WAITS, 1)
    s.say("KEFKA: Grrr… And that belt's still moving!")
    s.go('what he says to him')
    s.label('shows it')
    s.say("FOREMAN: “Move two…” It's the Professor's signature, all right.")
    s.say("KEFKA: Can you read it, or shall I sing it to you?")
    s.go('foreman gives in')
    s.label('last two')
    s.move(FOREMAN, rest(6), face(DOWN), rest(6), face(LEFT))
    s.when(BOOTS, 'without their boots')
    s.say("FOREMAN: The two from the pit, Sir? I heard they're walking to Narshe…")
    s.go('and what else')
    s.label('without their boots')
    s.say("FOREMAN: The two from the pit, Sir? They came past here. …They weren't wearing any boots.")
    s.label('and what else')
    s.say("KEFKA: Well? Shall I ask you for something, too?")
    s.label('foreman gives in')
    s.move(FOREMAN, face(DOWN), rest(8), face(UP), rest(3))
    s.do(SOUND, LEVER)
    s.flag(SECOND_SWITCH)
    s.quarters(1)
    s.move(FOREMAN, face(LEFT))
    s.say("FOREMAN: Go right ahead, Sir. They'll come out on the floor below. But watch out! There's an Armor loose down there!")
    s.say("KEFKA: Then hold that belt till I'm down there! I'm going first!")
    fade_out(s)
    s.go('from lower')
    s.label('foreman agrees')
    s.say("FOREMAN: I never saw a thing, Sir!")
    s.back()
    s.label('no order no switch')
    s.when(BUTTON_A, NOTHING, False)
    s.say("KEFKA: One thing at a time! The first switch is back there, by the pit!")
    s.back()


def the_armor(s):
    s.label('from lower')
    s.flag(SONG_HELD)
    s.do(SONG, DEVILS_LAB)
    arrive(s, NIGHT, 40, 29, DOWN)
    order(s, BELT_STARTS, IN_THE_LOWER_ROOM)
    fade_in(s)
    s.move(LEADER, speed(2), walk(DOWN, 1), rest(2))
    s.say("SOLDIER: Over here, Sir! It's gone berserk! It won't let me near the switch!")
    play_on(s)

    s.label('mechanic')
    s.when(THIRD_SWITCH, 'mechanic is glad')
    s.move(LEADER, face(DOWN), rest(2))
    s.say("SOLDIER: Stay back, Sir! If that belt isn't slowed down, they'll go straight into the pit!")
    s.say("KEFKA: I'll slow it down for you! Out of my way, you tin can!")
    s.do(0x78, ARMOR)
    s.do(SOUND, CRASH, 0x58, 0xF2)
    s.move(ARMOR, speed(2), walk(RIGHT, 1))
    fight(s, WITH_ARMOR, IN_THE_FACTORY, 'the armor has won')
    s.flag(THIRD_SWITCH)
    s.do(0x42, ARMOR)
    order(s, BELT_WAITS, 1)
    fade_in(s)
    s.quarters(2)
    s.do(SOUND, LEVER)
    s.quarters(1)
    s.say("SOLDIER: You did it, Sir! The belt's down to a crawl. Now somebody's got to catch them with the crane!")
    s.when(BOOTS, 'the crane man has no boots')
    s.say("KEFKA: So who works the crane?\fSOLDIER: …You just sent him to Narshe, Sir.")
    s.go('he does it himself')
    s.label('the crane man has no boots')
    s.say("KEFKA: So who works the crane?\fSOLDIER: …He went to look for his boots, Sir.")
    s.label('he does it himself')
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: Do I have to do EVERYTHING myself!?")
    fade_out(s)
    s.go('from crane')
    s.label('mechanic is glad')
    s.back()

    beaten(s, 'the armor has won')
    s.do(SONG, DEVILS_LAB)
    arrive(s, NIGHT, 40, 36, DOWN)
    order(s, BELT_STARTS, IN_THE_LOWER_ROOM)
    s.move(LEADER, pose(KNEELS))
    fade_in(s)
    s.quarters(3)
    s.say("SOLDIER: Sir! Are you all right? We've put those two back up at the top!")
    s.move(LEADER, rest(4), face(DOWN), rest(3))
    s.say("KEFKA: Ow, ow, OW! …It's a machine! And what's bad for machines? BOLT!")
    play_on(s)


def the_crane(s):
    s.label('from crane')
    s.flag(SONG_HELD)
    s.do(SONG, DEVILS_LAB)
    order(s, BELT_STOPS)
    s.flag(BY_THE_CRANE)
    arrive(s, NIGHT, *AT_THE_CRANE, UP)
    s.do(0x38)
    s.move(CAMERA, b'\xC5', walk(UP, 4))
    order(s, CRANE_STANDS, 1)
    fade_in(s)
    s.quarters(2)
    s.say("KEFKA: Over the pit, and down on the other side. That's where my chamber is!")
    s.say("Left and right move the crane.\nThe A button lowers the hook.")
    s.flag(ONE_FELL, False)
    order(s, CRANE)
    s.label('crane has stopped')
    s.when(ONE_FELL, 'one fell')
    s.do(SONG_DIES_AWAY, 0x30)
    shakes(s, 2, MOTOR)
    s.do(SOUND_REQUEST, 0xF2, 0, 0)
    s.quarters(4)
    silence(s)
    s.do(SONG, KEFKAS_THEME)
    s.quarters(3)
    s.move(LEADER, LAUGHS * 4, face(UP), rest(4))
    s.say("KEFKA: Mine! They're MINE! And not a soul in the whole Empire knows it!")
    fade_out(s)
    order(s, BELT_STOPS)
    s.do(0x39)
    s.flag(BY_THE_CRANE, False)
    s.go('from ifrit')

    s.label('one fell')
    shakes(s, 2)
    s.move(LEADER, pose(SHOCKED), rest(6), face(UP))
    s.say("KEFKA: Butterfingers! …Well? Don't just stand there! Get down there and put it back on the belt!")
    fade_out(s)
    order(s, CRANE_STANDS)
    s.flag(ONE_FELL, False)
    s.quarters(4)
    fade_in(s)
    s.say("KEFKA: The hook has to be down there BEFORE they get to the edge!")
    order(s, CRANE)
    s.go('crane has stopped')


def too_late(s):
    """They have come to a switch before him. His men bring them back, and it begins again there."""
    s.label('past the switch')
    s.do(0x78, IFRIT_RIDES, 0x78, SHIVA_RIDES)
    shakes(s, 2, CLANG)
    s.when(SECOND_SWITCH, 'into the pit')
    s.when(FIRST_SWITCH, 'against the wall')
    s.say("VOICE: Sir! They went into the scrap!")
    fade_out(s)
    s.quarters(3)
    arrive(s, NIGHT, 12, 9, DOWN)
    order(s, BELT_STARTS, FROM_THE_GATE)
    fade_in(s)
    s.move(CREWMAN, face(RIGHT))
    s.say("SOLDIER: We've fished them out, Sir. They're on the belt again.")
    s.move(LEADER, face(LEFT), rest(3))
    s.say("KEFKA: The switch, you fools! BEFORE they get there!")
    s.say("SOLDIER: It's down on the floor, Sir, right by the pit where the belt turns off. Take the stairs!")
    play_on(s)

    s.label('against the wall')
    s.say("VOICE: Sir! They're stuck! It's still set for the scrap!")
    fade_out(s)
    s.quarters(3)
    arrive(s, NIGHT, 23, 22, RIGHT)
    order(s, BELT_STARTS, FROM_THE_FIRST_SWITCH)
    fade_in(s)
    s.say("KEFKA: That foreman, half asleep at the end of the corridor! I'll have to be there BEFORE they are!")
    play_on(s)

    s.label('into the pit')
    s.say("SOLDIER: They went over the edge, Sir!")
    fade_out(s)
    s.quarters(3)
    arrive(s, NIGHT, 40, 30, DOWN)
    order(s, BELT_STARTS, IN_THE_LOWER_ROOM)
    fade_in(s)
    s.say("SOLDIER: We've got them back up to the top, Sir!")
    s.say("KEFKA: Then that Armor has to go! I'll get to that switch BEFORE they do, if I have to melt it!")
    play_on(s)


# ---- his chamber ----

def in_the_tube(s, look):
    """Its colours in a set of its own: Ifrit's are Kefka's too, and the light goes through them one after the other."""
    s.do(0x37, CAPTIVE, look[0], 0x60, 0x08 + CAPTIVE_PALETTE, look[1], 0x43, CAPTIVE, CAPTIVE_PALETTE)


def draws(s, source, light, flash, name, spell):
    """As at Doma: his own switch, his own chair. source: the flag of what runs in the tube."""
    (x, y), (at_x, at_y), (chair_x, chair_y) = study.STANDS_AT, study.AT_THE_SWITCH, study.CHAIR
    s.move(LEADER, speed(2), walk(RIGHT, at_x - x), walk(UP, y - at_y), rest(4))
    study.throws(s, True)
    s.do(SOUND, LEVER)
    s.move(LEADER, rest(3), speed(3), walk(DOWN, chair_y - at_y), walk(LEFT, at_x - chair_x), face(LEFT), rest(4))
    s.flag(source)
    s.flag(FROM_LEFT)
    s.do(SOUND, CURRENT)
    kefka_room.light_through(s, CAPTIVE_PALETTE, light, 2)
    kefka_room.light_through(s, IS_KEFKA[1], light, 2)
    s.move(LEADER, pose(SHOCKED), rest(4))
    s.do(SOUND, kefka_room.LEARNS, 0x55, flash)
    s.move(LEADER, face(LEFT), rest(6))
    kefka_room.teach(s, spell)
    s.say('KEFKA learned %s!' % name)


def shuts_off(s, source):
    (x, y), (at_x, at_y), (chair_x, chair_y) = study.STANDS_AT, study.AT_THE_SWITCH, study.CHAIR
    s.move(LEADER, speed(2), walk(RIGHT, at_x - chair_x), walk(UP, chair_y - at_y), rest(3))
    study.throws(s, False)
    s.do(SOUND, LEVER)
    s.flag(FROM_LEFT, False)
    s.move(LEADER, rest(4), walk(DOWN, y - at_y), walk(LEFT, at_x - x), face(UP), rest(3))
    s.flag(source, False)


RED_LIGHT, BLUE_LIGHT, PURPLE_LIGHT = 0x0F, 0x1B, 0x0B         # what is taken away, as in kefka_room.LIGHTS


def with_ifrit_and_shiva(s):
    s.label('from ifrit')
    s.flag(SONG_HELD)
    s.do(SONG, KEFKAS_THEME)
    arrive(s, CHAMBER, *study.STANDS_AT, UP)
    in_the_tube(s, IFRITS_LOOK)
    s.do(0x42, IFRIT_LIES, 0x42, MESSENGER)
    s.below = True
    fade_in(s)
    study.look_up(s, 1)
    s.quarters(3)
    s.say("KEFKA: Welcome, welcome! No Professor! No gauges! And nobody to hear you!")
    s.say("IFRIT: You… The laugh behind the wall…")
    s.say("KEFKA: Why, you've HEARD of me! I'm flattered!")
    s.move(LEADER, face(LEFT), rest(6), face(UP))
    s.say("KEFKA: Now, then. Where are you hiding all that fire?")
    study.look_down(s, 1)
    s.do(0x39)
    draws(s, FROM_IFRIT, RED_LIGHT, RED, 'Fire 2', rig.FIRE2)
    s.move(LEADER, face(LEFT), rest(6))
    s.say("KEFKA: Ooh, that BURNS! …Don't stop! More! MORE!!")
    s.flag(rig.OVERLOAD)
    s.do(SOUND, CURRENT)
    kefka_room.light_through(s, CAPTIVE_PALETTE, RED_LIGHT, 2)
    silence(s)
    s.do(SOUND, 0x51, 0x55, RED)
    shakes(s, 3)
    s.say("IFRIT: ENOUGH!!")
    s.label('ifrit fights')
    fight(s, WITH_IFRIT, IN_THE_CASTLE, 'ifrit has won')
    s.flag(rig.OVERLOAD, False)
    s.flag(FROM_LEFT, False)
    s.flag(FROM_IFRIT, False)

    s.label('from deal')
    s.flag(SONG_HELD)
    silence(s)
    arrive(s, CHAMBER, 14, 17, LEFT)
    study.throws(s, False)
    s.do(0x42, CAPTIVE, 0x42, MESSENGER)
    s.below = True
    fade_in(s)
    s.quarters(4)
    s.say("KEFKA: Is that ALL? Come on, get up! I'm not through with you!")
    s.do(0x78, SHIVA_WAITS)
    s.say("SHIVA: Leave him alone!")
    s.quarters(3)
    s.say("SHIVA: Take my power. All of it. I won't fight you. …Only let him go.")
    s.move(LEADER, face(DOWN), rest(10), face(LEFT), rest(4))
    s.say("KEFKA: It's a deal! If only they were ALL so helpful!")
    s.move(GUARD_2, face(RIGHT), rest(4))
    s.say("SOLDIER: On your feet. You're going.")
    s.do(0x78, IFRIT_LIES, 0x78, GUARD_1, 0x78, GUARD_2)
    s.say("IFRIT: Shiva… Don't…")
    s.move(LEADER, speed(2), walk(RIGHT, 3), face(LEFT))
    # Out by the door.
    s.move(IFRIT_LIES, speed(1), walk(DOWN, 1), walk(RIGHT, 2), walk(DOWN, 3), HIDE, wait=False)
    s.move(GUARD_2, rest(8), speed(1), walk(RIGHT, 3), walk(DOWN, 3), HIDE, wait=False)
    s.until_done(IFRIT_LIES)
    s.until_done(GUARD_2)
    s.quarters(3)
    fade_out(s)
    arrive(s, CHAMBER, *study.STANDS_AT, UP)
    in_the_tube(s, SHIVAS_LOOK)
    s.do(0x42, IFRIT_LIES, 0x42, SHIVA_WAITS, 0x42, GUARD_1, 0x42, GUARD_2)
    fade_in(s)
    s.quarters(3)
    s.say("SHIVA: ……Go on.")
    draws(s, FROM_SHIVA, BLUE_LIGHT, BLUE, 'Slow', rig.SLOW)
    s.do(0x78, MESSENGER, 0x41, MESSENGER)
    s.move(MESSENGER, speed(2), walk(UP, 3))
    s.say("SOLDIER: Where shall we let him go, Sir? At the gate?")
    s.move(LEADER, face(DOWN), rest(4))
    s.say("KEFKA: Let him GO!? Whatever for? He's going on the scrap heap in the morning, and so is she!")
    s.quarters(4)
    s.say("SHIVA: You promised…")
    s.quarters(2)
    s.move(LEADER, face(LEFT), rest(5))
    s.say("KEFKA: Did I? How careless of me!")
    s.do(0x55, BLUE)
    shakes(s, 2, 0x51)
    s.label('shiva fights')
    fight(s, WITH_SHIVA, IN_THE_CASTLE, 'shiva has won')
    s.flag(FROM_LEFT, False)

    s.label('from broken')
    s.flag(SONG_HELD)
    silence(s)
    s.flag(FROM_SHIVA)
    arrive(s, CHAMBER, *study.STANDS_AT, UP)
    in_the_tube(s, SHIVAS_LOOK)
    study.throws(s, False)
    s.do(0x42, IFRIT_LIES, 0x42, SHIVA_WAITS, 0x42, GUARD_1, 0x42, GUARD_2, 0x42, MESSENGER)
    s.below = True
    fade_in(s)
    s.quarters(3)
    s.say("KEFKA: Temper, temper! And now I'll have the rest of it!")
    s.flag(rig.DARK)                    # the current is purple
    draws(s, FROM_SHIVA, PURPLE_LIGHT, PURPLE, 'Rasp', rig.RASP)
    s.quarters(2)
    shuts_off(s, FROM_SHIVA)
    s.flag(rig.DARK, False)
    s.move(LEADER, face(DOWN), rest(6))
    s.say("KEFKA: Fire and ice! I could bring down this whole castle, if I felt like it!")
    s.do(0x78, MESSENGER, 0x41, MESSENGER)
    s.move(MESSENGER, speed(3), walk(UP, 3))
    s.say("SOLDIER: Sir! It's morning! The Professor's back! He stood at that gate all night!")
    s.say("SOLDIER: He says somebody lied to him. And he's got men searching every room in the place!")
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5), face(DOWN))
    s.say("KEFKA: Then we'd better tidy up! Get those two down to the scrap chute. I'll see them off myself!")
    s.below = False
    fade_out(s)
    s.go('from morning')

    stands_up_again(s, 'ifrit', IFRITS_LOOK, FROM_IFRIT, RED,
                    "KEFKA: Ugh… Fire only makes him stronger! Ice, then! Lots and LOTS of ice!",
                    "IFRIT: You can still stand, human!?")
    stands_up_again(s, 'shiva', SHIVAS_LOOK, FROM_SHIVA, BLUE,
                    "KEFKA: Brrr! Ice, ice, nothing but ice! …But I've got Ifrit's FIRE now! Let's see how she likes THAT!",
                    "SHIVA: You won't touch him again!")


def stands_up_again(s, who, look, source, flash, hint, answer):
    """The battle begins again from where he fell."""
    beaten(s, who + ' has won')
    for flag in (rig.OVERLOAD, FROM_LEFT):
        s.flag(flag, False)
    s.flag(source)
    arrive(s, CHAMBER, *study.STANDS_AT, UP)
    in_the_tube(s, look)
    s.do(0x42, IFRIT_LIES)
    if source == FROM_SHIVA:
        s.do(0x42, SHIVA_WAITS, 0x42, GUARD_1, 0x42, GUARD_2)
    s.move(LEADER, pose(KNEELS))
    s.below = True
    fade_in(s)
    s.quarters(4)
    s.say(hint)
    s.move(LEADER, rest(4), face(UP), rest(4))
    s.say(answer)
    s.do(0x55, flash)
    shakes(s, 2, 0x51)
    s.below = False
    s.go(who + ' fights')


CAPTIVE_PALETTE = study.CAPTIVE_PALETTE


# ---- the morning ----

def morning(s, original):
    s.label('from morning')
    s.flag(SONG_HELD, False)
    s.flag(rig.CHAIR_GONE)
    s.do(SONG, NO_SONG)
    arrive(s, FLOOR, 40, 30, DOWN, name=True)
    fade_in(s)
    s.quarters(9)                       # the place's name has the window for as long
    s.say("SOLDIER: They're on the stairs already, Sir! Hurry! The two are down at the other end, by the chute!")
    play_on(s)

    s.label('searchers')
    s.say("SOLDIER: The chute's at the far end of the room, Sir. I'll keep them talking as long as I can!")
    s.back()
    s.label('operator')
    s.say("SOLDIER: She hasn't let go of his hand, Sir…\fKEFKA: Who cares!?")
    s.back()

    s.label('at the chute')
    fade_out(s)
    arrive(s, FLOOR, 38, 40, LEFT)
    s.do(0x42, OPERATOR, 0x78, LEADER)
    fade_in(s)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 6, face(LEFT))
    s.say(1372)
    # The belt sequence up to Ifrit falling. Keep the camera on Kefka.
    actors = {0x17: LEADER, 0x18: IFRIT, 0x19: SHIVA}
    at = 0x274B8
    while at < 0x2753B:
        op = original[at]
        if op in actors or op == 0x30:
            end = at + 2 + (original[at + 1] & 0x7F)
            if op in actors:
                s.do(actors[op], original[at + 1:end])
        elif op == 0x42:
            s.do(op, actors[original[at + 1]])
            end = at + 2
        else:
            end = at + {0x4B: 3, 0x58: 2, 0x92: 1, 0x94: 1, SOUND: 2}[op]
            s.do(original[at:end])
        at = end
    s.do(0x58, 0)
    s.move(LEADER, face(UP), rest(6), face(DOWN), rest(4))
    s.say("KEFKA: There! What the Professor doesn't find won't hurt him!")
    fade_out(s)


# As the heroes slide in the original, and out of the picture.
DOWN_THE_CHUTE = STANDS_STILL, pose(KNEELS), speed(2), walk(DOWN, 3), walk(LEFT, 3), DOWN_LEFT * 3, HIDE


def on_the_ledge(s):
    """The lift is the original's. From the ledge he sees the two come out from where they hid from him."""
    s.label('from ledge')
    arrive(s, FLOOR, 42, 41, UP)
    s.do(0x42, IFRIT, 0x42, SHIVA, 0x42, OPERATOR, 0x42, MAN,
         0x78, THIEF, 0x78, GENERAL, 0x41, SCOUT, 0x41, THIEF, 0x41, GENERAL)
    for who in (THIEF, GENERAL):        # behind the crates, as the heroes hide there
        s.move(who, pose(KNEELS))
    s.do(SOUND_REQUEST, SONG_VOLUME, 0x40, 0x60)
    fade_in(s)
    s.quarters(2)
    s.do(SOUND, MOTOR, 0x78, LEADER)
    s.move(LEADER, STANDS_STILL, speed(1), walk(UP, 2), wait=False)
    s.move(LIFT, speed(1), walk(UP, 2))
    s.until_done(LEADER)
    s.do(SOUND_REQUEST, 0xF2, 0, 0)
    s.move(LEADER, speed(2), WALKS, JUMP, walk(UP, 1), face(RIGHT))
    s.move(SCOUT, face(LEFT), rest(2))  # nearer to the lift the railing would hide him
    s.say("SOLDIER: Sir Kefka! There are intruders in the factory! They came in right over the parts belt!")
    s.move(LEADER, pose(SHOCKED), rest(6), face(RIGHT))
    s.say("KEFKA: Over the belt!? And who was guarding it!?")
    s.quarters(3)
    s.when(BOOTS, 'no boots')
    s.say("SOLDIER: …You sent them to Narshe, Sir.")
    s.go('nobody guarded it')
    s.label('no boots')
    s.say("SOLDIER: …You took their boots, Sir.")
    s.label('nobody guarded it')
    s.move(LEADER, face(DOWN), rest(12))
    s.say("KEFKA: ……")
    s.move(SCOUT, face(DOWN), rest(3))
    s.say("SOLDIER: Look, Sir! Down there, behind the crates!")
    s.do(0x38)
    s.move(CAMERA, speed(2), walk(LEFT, 4), walk(UP, 1))
    s.move(THIEF, rest(5), face(RIGHT), wait=False)
    s.move(GENERAL, face(LEFT), rest(6), face(RIGHT), rest(4))
    s.below = True
    s.say("SOLDIER: But that's… That's General Celes!")
    s.move(LEADER, face(LEFT), rest(8))
    s.say("KEFKA: Celes is BACK!? But I made that UP!")
    s.below = False
    s.move(CAMERA, speed(2), walk(DOWN, 4), wait=False)
    s.move(GENERAL, speed(2), walk(DOWN, 3), walk(RIGHT, 2), walk(DOWN, 5), walk(LEFT, 2), walk(DOWN, 1), wait=False)
    s.move(THIEF, rest(6), speed(2), walk(DOWN, 3), walk(RIGHT, 3), walk(DOWN, 4), face(DOWN))
    s.until_done(GENERAL)
    s.move(GENERAL, face(UP), rest(10))
    s.quarters(3)
    s.move(GENERAL, face(DOWN), rest(4), speed(3), JUMP, walk(DOWN, 2), *DOWN_THE_CHUTE, wait=False)
    s.move(THIEF, rest(10), speed(3), walk(DOWN, 1), walk(LEFT, 2), JUMP, walk(DOWN, 3), *DOWN_THE_CHUTE)
    s.until_done(GENERAL)
    s.move(CAMERA, speed(2), walk(UP, 3), walk(RIGHT, 4))
    s.do(0x39)
    s.say("KEFKA: Did you see that? He made her go first…")
    s.quarters(3)
    s.say("KEFKA: Hee, hee, hee!\nHe doesn't trust her!")
    s.move(LEADER, face(RIGHT), rest(3))
    s.say("SOLDIER: That chute comes out right under the laboratory, Sir. Shall I sound the alarm?")
    s.say("KEFKA: Shhhh! I don't need an army! One little lie will do. It did for Cid!")
    fade_out(s)


# ---- the laboratory ----

def laboratory(s, original):
    """He listens at the door, and comes in where he does in the original."""
    s.label('from lab')
    s.flag(IN_THE_LAB)
    s.flag(SONG_HELD, False)
    arrive(s, HALL, 10, 25, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 2))
    s.quarters(2)
    s.do(0x38)
    s.move(CAMERA, speed(2), walk(UP, 10))
    s.do(0x55, 0x80, SOUND, 0x50)
    for who in range(ESPERS, ESPERS + kefka_crown.ESPERS):
        s.do(0x42, who, 0x41, who + kefka_crown.ESPERS)
    s.quarters(5)
    s.move(CID, STARTS, face(DOWN), rest(2))
    s.say(1384)
    s.say(1385)
    s.move(CELES, face(UP))
    # Break the glass and carry the six stones to the party. Leave out Cid's
    # two walks (he is already beside Celes) and the party's inventory changes.
    s.do(original[0x27B36:0x27BDC], original[0x27BE3:0x27C45], original[0x27C4B:0x27C6A])
    s.move(CID, face(DOWN), rest(2))
    s.say(1387)
    s.say(1388)
    s.move(LOCKE, pose(SHOCKED), rest(6), face(RIGHT))
    s.move(CELES, face(LEFT))
    s.say(1390)
    s.quarters(2)
    s.do(SOUND, FAMOUS_LAUGH, 0x94, SOUND, FAMOUS_LAUGH)
    s.move(CELES, face(DOWN), wait=False)
    s.move(LOCKE, face(DOWN), wait=False)
    s.do(0x78, CID)
    s.move(CID, speed(2), walk(RIGHT, 1), face(DOWN))
    s.move(LEADER, speed(2), walk(UP, 6), rest(2))
    s.say(1391)
    s.move(LEADER, rest(3), STANDS_STILL, JUMP, walk(UP, 1), WALKS, rest(3))
    s.say(1392)
    s.move(LOCKE, pose(SHOCKED), rest(6), face(RIGHT))
    s.move(CELES, face(LEFT))
    s.say(1393)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 5, face(UP))
    s.say(1395)
    s.say(1396)
    s.move(LEADER, face(DOWN), rest(4), face(UP), rest(2))
    s.say(1397)
    s.do(0x78, WEST, 0x78, EAST)        # in by the door
    s.move(WEST, put(10, 26), SHOW, speed(3), walk(UP, 3), walk(LEFT, 1), walk(UP, 6), wait=False)
    s.move(EAST, put(10, 27), SHOW, speed(3), walk(UP, 4), walk(RIGHT, 1), walk(UP, 6))
    s.move(LOCKE, face(DOWN), wait=False)
    s.move(CELES, face(DOWN))
    s.say(1398)
    they_strike(s, original)
    # Her words to Locke, in silence. Then her spell.
    s.do(original[0x27DE7:0x27DEF], SONG_DIES_AWAY, 0x80)
    s.quarters(3)
    s.move(CELES, JUMP, walk(LEFT, 1), speed(1), walk(UP, 3), face(LEFT))
    s.say(1399)
    s.move(CELES, rest(4), face(RIGHT), rest(1), face(DOWN), rest(6), pose(ARMS_OUT))
    s.do(original[0x27E14:0x27E25])
    s.say(1389)
    s.do(0x55, 0x80, SOUND, 0x51, 0x62, 1)
    s.quarters(3)
    for who, distance in ((CELES, 6), (WEST, 8), (EAST, 10), (LEADER, 12)):       # out of the picture
        s.do(0x78, who)
        s.move(who, STANDS_STILL, speed(4), pose(SHOCKED) if who == LEADER else b'',
               walk(UP, distance), wait=who == LEADER)
    fade_out(s)
    s.do(0x39)
    s.do(0x76, story_choice.FACTORY)
    s.go('back to the choice')


def they_strike(s, original):
    """The soldiers go for Locke. Cid is thrown aside, and Celes jumps out of their way."""
    s.move(LEADER, pose(COMMANDS))
    s.do(SOUND, 0x2B, 0x55, RED)
    s.quarters(6)
    s.move(CID, face(UP), STANDS_STILL, speed(3), JUMP_HIGH, walk(RIGHT, 6), WALKS, wait=False)
    s.move(CELES, pose(COMMANDS), STANDS_STILL, speed(2), JUMP, walk(RIGHT, 1), WALKS, wait=False)
    s.move(WEST, speed(4), walk(UP, 3), wait=False)
    s.move(EAST, speed(4), walk(UP, 2))
    s.do(SOUND, 0x72, 0x55, RED, 0x58, 0xF3)
    s.move(LOCKE, speed(4), STANDS_STILL, pose(ARMS_OUT), walk(UP, 2), pose(LIES), wait=False)
    s.until_done(CELES)
    s.move(CELES, face(UP))
    s.move(WEST, walk(UP, 1))
    s.do(original[0x27DDD:0x27DE7])     # two more blows
    s.until_done(CID)


# ---- who is there, whenever a map is opened ----

def entrances(s, original):
    s.label('office opens')             # two of the original's maps that nobody goes to any more
    s.label('research opens')
    s.back()

    s.label('floor opens')
    for who in (SCOUT, THIEF, GENERAL):
        s.do(0x42, who)
    s.back()

    s.label('shop opens')
    s.back()

    s.label('chamber opens')
    s.do(0x60, 0x08 + CAPTIVE_PALETTE, study.CAPTIVE_COLOURS, 0x43, CAPTIVE, CAPTIVE_PALETTE)
    s.do(0x42, MESSENGER)
    s.back()

    s.label('hall opens')
    s.do(0x60, 0x0E, 0x0C, 0x42, THIRD_MAN, 0x42, FOURTH_MAN, 0x42, SPENT_1, 0x42, SPENT_2)
    for who in range(ESPERS, ESPERS + kefka_crown.ESPERS):
        s.do(0x78, who, 0x42, who + kefka_crown.ESPERS)
    s.when(IN_THE_LAB, 'hall with the heroes')
    s.do(0x42, CELES, 0x42, LOCKE)
    s.when(SWAPPED, 'hall floats')
    for who, look in ((HIS_CAPTIVES_PLACE, IFRITS_LOOK), (OUT_OF_THE_CELLS, SHIVAS_LOOK)):
        s.do(0x37, who, look[0], 0x43, who, look[1])
    s.label('hall floats')
    s.do(original[kefka_crown.ESPERS_MOVE:kefka_crown.ESPERS_MOVE_ENDS])
    s.back()
    s.label('hall with the heroes')
    s.do(0x42, WEST, 0x42, EAST)
    s.go('hall floats')

    s.label('night opens')
    s.do(0x60, 0x0E, 0x0C, 0x60, 0x0F, 0x0A, original[0x2736C:0x273D9])
    s.do(0x42, MISSED, 0x44, ARMOR, EMPTY_ARMOR)
    for flag, gone in ((FIRST_SWITCH, (GOSSIP_1, GOSSIP_2)), (THIRD_SWITCH, (ARMOR,)), (BY_THE_CRANE, (MECHANIC,))):
        still_there = s.own_label()
        s.when(flag, still_there, False)
        for who in gone:
            s.do(0x42, who)
        s.label(still_there)
    s.when(BY_THE_CRANE, 'hook taken down', True)
    s.back()
    s.label('hook taken down')          # the painted one, for the one he works (src/field/kefka_factory.c)
    s.do(0x73, 25, 47, 1, 2, 1, 1, 0x73, 25, 49 | 0x40, 1, 1, 1)
    s.back()
