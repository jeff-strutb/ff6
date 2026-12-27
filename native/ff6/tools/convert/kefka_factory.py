"""The Magitek Factory, from the other end of the extraction tubes."""
import struct

from . import kefka_crown, kefka_gate, kefka_infusion as rig, kefka_room, kefka_trials as trials, story_choice
from .event_writer import CAMERA, DOWN, HIDE, JUMP, LEADER, LEFT, RIGHT, SHOW, UP, face, pose, put, rest, speed, walk
from .kefka_common import (AFTER_A_BATTLE, BOWS, FAMOUS_LAUGH, FLOOR, IS_CID, IS_KEFKA, IS_SOLDIER, KEFKA,
                           KNEELS, LAUGHS, NO_DASH, OFFICE, NOTHING, RESEARCH, SHOCKED, SONG_HELD, SOUND,
                           arrive, fade_in, fade_out, play_on)

# WEST_DONE, EAST_DONE: that end of the line has slowed down. TROUBLE: the Armor has started up again with it; BELT_ON:
# and the belt. LOADED: the Espers have gone ahead to the chute. HEARD: the gossip about Narshe; BOOTS: what it cost.
(EXTRACTING, KEY, ESCORT, ALARM, READ, LOADED, WEST_DONE, EAST_DONE, HEARD, BOOTS, RODE, TROUBLE, BELT_ON, WRECK_SEEN
 ) = FLAGS = range(0x52, 0x60)
BELT_RIDE_BARRED = 0x22F                # the original's own: its belt carries nobody while this is set
MAN, IFRIT, SHIVA = range(0x10, 0x13)
CID, CELES, LOCKE, WEST, EAST = range(0x1C, 0x21)
(ENGINEER, FOREMAN, SCOUT, THIEF, GENERAL, GOSSIP_1, GOSSIP_2, OPERATOR, WEST_ARMOR, EAST_ARMOR, WRECK, CLEANER, LIFT
 ) = range(0x13, 0x20)
IN_ARMOR, EMPTY_ARMOR = 0xC0, 0x40
LIES = 0x28
# The two belt Espers are inserted immediately after MAN by the map converter, and the lift is added at the end.
FLOOR_PEOPLE = ((11, 9, IS_SOLDIER, UP, 'floor directions'),
                (7, 30, IS_SOLDIER, RIGHT, 'west station'), (44, 13, IS_SOLDIER, LEFT, 'east station'),
                (46, 37, IS_SOLDIER, LEFT, 'scout'), (36, 33, (1, 1), RIGHT, NOTHING),
                (37, 33, (6, 0), RIGHT, NOTHING), (22, 20, IS_SOLDIER, DOWN, NOTHING),
                (22, 21, IS_SOLDIER, UP, NOTHING), (42, 36, IS_SOLDIER, LEFT, 'operator'),
                (10, 30, IS_SOLDIER, LEFT, NOTHING), (44, 15, IS_SOLDIER, LEFT, NOTHING),
                (13, 27, IS_SOLDIER, DOWN, NOTHING), (28, 52, IS_SOLDIER, UP, 'cleaner'))
OFFICE_PEOPLE = (115, 15, IS_SOLDIER, RIGHT, 'clerk'),
OFFICE_SQUARES = ((120, 13, 'cabinet'), (115, 13, 'files'), (115, 22, 'office exit'),
                  (120, 22, 'office exit'))
LAB_SQUARES = (*((x, 18, 'take lift') for x in range(9, 12)), (7, 12, 'old seat'))
# Each row of squares goes right across the only way through: past the gossips, by the wreck, and to the power room.
FLOOR_SQUARES = (
    *((x, 38, 'platform') for x in range(39, 42)), *((x, 35, 'junction') for x in range(36, 44)),
    *((20, y, 'talk of narshe') for y in (20, 21, 22)), *((14, y, 'wreck') for y in (22, *range(24, 32))),
    *((x, 35, 'scrap room') for x in (15, 19)), (24, 17, 'belt 17'), (24, 18, 'belt 18'), (42, 41, 'lift'),
    (11, 7, 'way out'), (12, 7, 'way out'))
RESEARCH_PEOPLE = ((12, 13, IS_CID, LEFT, NOTHING), (10, 14, (6, 0), DOWN, NOTHING),
                   (9, 13, (1, 1), RIGHT, NOTHING), (9, 22, IS_SOLDIER, UP, 'attendant'),
                   (11, 22, IS_SOLDIER, UP, NOTHING))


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
        trials.put_battle(pack, 645 + n, (monster,), (0, 1, 0, 0x40, 0x30), 1)
        index = pack.shape('monster_scripts')[1]
        pack.add('monster_scripts', bytes(4))
        asked, noted = trials.once(0)
        speech = (asked, noted, (0xF3, 180 + n, 0), trials.PART_END)
        trials.put_script(pack, index, (((n,), trials.PAUSE, *speech, (trials.BATTLE,), trials.END), (trials.END,)))
    # Two patrols, using the machines' own scripts and graphics.
    trials.put_battle(pack, 647, (66, 66), (0, 3, 0, 0x40, 0x30, 0x18, 0x50), 0)
    trials.put_battle(pack, 648, (159,), (0, 1, 0, 0x40, 0x30), 0)
    texts = pack.blocks_of('enemy_texts')
    texts[180:182] = [trials.said(lines) for lines in (
        ("IFRIT: Enough, human!", "I'll burn you to ashes!"),
        ("SHIVA: That fire…", "That's IFRIT'S fire!"))]
    pack.change_blocks('enemy_texts', texts)


def fight(s, formation):
    s.do(0x69, 0, 27 if formation < 647 else 29, struct.pack('<H', formation))
    s.call(AFTER_A_BATTLE)
    s.do(0x8B, LEADER, 0x7F, 0x8C, LEADER, 0x7F, 0x88, LEADER, 0, 0)
    fade_in(s)


def beginning(s, original):
    s.label('factory chapter')
    story_choice.introduce(s, "The frozen Esper is still in Narshe.\nEmpty-handed, Kefka returns to the Magitek Factory…")
    story_choice.nobody(s)
    story_choice.leads(s, KEFKA, 0x29, trials.KEFKA_FIGURES, IS_KEFKA)
    s.do(0xA4, KEFKA, 18, 0x7F, 1, 1, 0x7F, 6, 6)
    for spell in rig.NARSHE:
        kefka_room.teach(s, spell)
    for flag in (SONG_HELD, NO_DASH, BELT_RIDE_BARRED, *FLAGS, *rig.FLAGS):
        s.flag(flag, False)
    s.do(0xA5)
    s.to('back to the choice')
    s.flag(EXTRACTING)
    arrive(s, RESEARCH, 10, 15, LEFT)
    fade_in(s)
    orders(s)
    office(s)
    machinery(s)
    infusions(s)
    escort(s)
    disposal(s, original)
    pursuit(s)
    laboratory(s, original)
    entrances(s, original)


def disposal(s, original):
    fade_out(s)
    arrive(s, FLOOR, 38, 40, LEFT)
    s.do(0x42, OPERATOR, 0x41, IFRIT, 0x41, SHIVA, 0x78, LEADER)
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
    s.move(LEADER, LAUGHS * 5, face(UP))
    s.do(0x55, 0x80)
    s.quarters(2)
    s.say("KEFKA: Who turned out the lights!?")


def laboratory(s, original):
    fade_out(s)
    arrive(s, RESEARCH, 10, 21, UP)
    fade_in(s)
    s.move(LEADER, speed(2), walk(UP, 3))
    s.quarters(2)
    s.do(0x55, 0x80, SOUND, 0x50)
    for who in range(0x10, 0x16):
        s.do(0x42, who, 0x41, who + 6)
    s.quarters(5)
    s.move(CID, face(DOWN), pose(SHOCKED), rest(5), face(LEFT))
    s.below = True
    s.say(1384)
    s.say(1385)
    # Break the glass and carry the six stones to the party. Leave out Cid's
    # two walks (he is already beside Celes) and the party's inventory changes.
    s.do(0x38)
    s.move(CAMERA, speed(2), walk(UP, 4))
    s.do(original[0x27B36:0x27BDC], original[0x27BE3:0x27C45], original[0x27C4B:0x27C6A])
    s.move(CAMERA, speed(2), walk(DOWN, 4))
    s.do(0x39)
    s.move(CELES, face(RIGHT))
    s.say(1387)
    s.say(1388)
    s.move(LOCKE, pose(SHOCKED), rest(6), face(RIGHT))
    s.say(1390)
    s.move(CELES, face(DOWN))
    s.move(LEADER, face(LEFT), rest(7), face(RIGHT), rest(7), face(UP))
    s.say(1391)
    s.move(LEADER, walk(UP, 1))
    s.say(1392)
    s.move(CELES, face(LEFT))
    s.say(1393)
    s.do(SOUND, FAMOUS_LAUGH)
    s.move(LEADER, LAUGHS * 5, face(UP))
    s.say(1395)
    s.move(LOCKE, face(LEFT))
    s.say(1396)
    s.say(1397)
    s.do(0x41, WEST, 0x41, EAST)
    for who in (WEST, EAST):
        s.move(who, speed(3), walk(UP, 6), wait=who == EAST)
    s.say(1398)
    s.move(CELES, face(UP), rest(12), face(DOWN), rest(6), pose(0x16))
    # Celes's private words stay with Locke. Same two palette sweeps as her spell.
    s.do(original[0x27E14:0x27E25])
    s.say(1389)
    s.below = False
    s.do(0x55, 0x80, SOUND, 0x51, 0x62, 1)
    s.quarters(3)
    for who, distance in ((CELES, 6), (WEST, 5), (EAST, 5), (LEADER, 11)):
        s.do(0x78, who)
        s.move(who, b'\xc7', speed(4), pose(SHOCKED) if who == LEADER else b'',
               walk(UP, distance), wait=who == LEADER)
    fade_out(s)
    s.do(0x76, 2)
    s.go('back to the choice')


def entrances(s, original):
    s.label('office opens')
    s.back()
    # Also after each battle: what has gone by then stays away.
    s.label('floor opens')
    for who in (IFRIT, SHIVA, SCOUT, THIEF, GENERAL, WRECK):
        s.do(0x42, who)
    s.do(0x44, WEST_ARMOR, IN_ARMOR, 0x44, EAST_ARMOR, IN_ARMOR, 0x44, WRECK, EMPTY_ARMOR)
    for flag, gone in ((HEARD, (GOSSIP_1, GOSSIP_2)), (WEST_DONE, (WEST_ARMOR,)), (EAST_DONE, (EAST_ARMOR,))):
        still_there = s.own_label()
        s.when(flag, still_there, False)
        for who in gone:
            s.do(0x42, who)
        s.label(still_there)
    s.when(ALARM, 'fallen')
    s.when(ESCORT, 'loaded belt')
    s.back()
    s.label('fallen')
    s.do(0x42, OPERATOR, 0x41, SCOUT, 0x41, WRECK)
    for who in (MAN, ENGINEER, FOREMAN):
        s.move(who, pose(LIES))
    s.back()
    s.label('loaded belt')
    s.move(MAN, put(22, 20), face(RIGHT))
    for who, x in ((SHIVA, 25), (IFRIT, 26)):
        s.do(0x78, who)
        s.move(who, put(x, 18), face(DOWN))
        s.do(0x41, who)
    s.when(TROUBLE, NOTHING)
    s.do(0x41, WEST_ARMOR)
    s.back()

    s.label('research opens')
    s.do(0x60, 0x0E, 0x0C, 0x42, WEST, 0x42, EAST)
    for who in range(0x10, 0x16):
        s.do(0x78, who, 0x42, who + 6)
    s.when(EXTRACTING, 'two tubes', True)
    s.when(kefka_gate.EMPTY_TUBES, 'empty tubes')
    s.do(original[kefka_crown.ESPERS_MOVE:kefka_crown.ESPERS_MOVE_ENDS])
    s.back()

    s.label('two tubes')
    s.do(0x60, 0x0E, 6)                 # the light of the sparks
    s.when(rig.MEMORY, 'subject one')
    for who in (CID, CELES, LOCKE, 0x10, 0x12, 0x13, 0x15):
        s.do(0x42, who)
    for who, sprite, palette in ((0x11, 0x48, 3), (0x14, 0x4A, 0)):
        s.do(0x37, who, sprite, 0x43, who, palette)
    s.move(WEST, put(9, 13), face(DOWN))
    s.do(0x41, WEST)
    s.do(original[kefka_crown.ESPERS_MOVE:kefka_crown.ESPERS_MOVE_ENDS])
    s.back()

    s.label('empty tubes')
    s.do(0x60, 0x0E, 6)
    for who in (CID, CELES, LOCKE, *range(0x10, 0x16)):
        s.do(0x42, who)
    s.move(WEST, put(9, 13), face(DOWN))
    s.do(0x41, WEST)
    s.back()

    s.label('subject one')
    s.do(0x41, CID)
    for who in (CELES, LOCKE, 0x10, 0x12, 0x13, 0x15):
        s.do(0x42, who)
    s.move(WEST, put(9, 13), face(DOWN))
    s.do(0x41, WEST)
    s.back()


def orders(s):
    s.below = True
    s.do(0x41, CID)
    s.move(CID, face(LEFT))
    s.say("CID: Shut it off! Both of them!\fAnother pull on that switch and you'll kill them!")
    s.move(LEADER, face(UP), rest(6))
    s.say("KEFKA: Having trouble, Professor?")
    s.move(CID, face(DOWN), pose(SHOCKED), rest(5), face(LEFT))
    s.say("CID: Back already? What happened in Narshe?")
    s.say("KEFKA: Don't ask! I nearly froze to death!")
    s.quarters(2)
    s.say("CID: You had four more infusions before you left! Who authorized them!?")
    s.move(LEADER, face(UP), rest(5))
    s.say("KEFKA: Why, YOU did, Professor!")
    s.move(CID, face(DOWN), rest(8))
    s.say("KEFKA: Don't you know your own handwriting?")
    s.say("CID: I never…! …And where's the Esper?")
    s.move(LEADER, face(DOWN), rest(9))
    s.say("KEFKA: Those Returners got in my way! They'll pay for this…")
    s.move(LEADER, face(LEFT), rest(7), face(RIGHT), rest(7), face(UP))
    s.say("KEFKA: Ifrit AND Shiva! And there's plenty of magic left in them!")
    s.say("CID: They've had enough!")
    s.say("KEFKA: Well, I haven't!")
    s.move(CID, face(DOWN))
    s.say("CID: That power is for the Magitek Armor! Don't even THINK about getting back into that chair!")
    s.say("KEFKA: Why, Professor! What a suspicious mind you have!")
    s.say("CID: It won't do you any good! I've had the current cut off!")
    s.do(0x41, EAST, 0x78, EAST)
    s.move(EAST, speed(3), walk(UP, 6), pose(0x20), rest(3), face(UP))
    s.say("SOLDIER: Professor Cid! You're wanted at the palace!")
    s.move(CID, face(LEFT))
    s.say("CID: Keep him away from the controls. The key's locked in my desk.")
    s.move(LEADER, face(RIGHT), rest(6))
    s.move(EAST, walk(DOWN, 6), HIDE, wait=False)
    s.do(0x78, CID)
    s.move(CID, speed(2), walk(LEFT, 1), walk(DOWN, 9), HIDE)
    s.move(LEADER, face(UP))
    s.say("KEFKA: Well? You heard the Professor!")
    s.say("SOLDIER: Yes, Sir. I'm to keep you away from the controls.")
    s.say("KEFKA: Not THAT, you oaf! Which way is his DESK!?")
    s.move(WEST, pose(SHOCKED), rest(5), face(DOWN))
    s.say("SOLDIER: Take the lift south of here. His office is one floor down.")
    s.below = False
    play_on(s)

    s.label('old seat')
    s.when(EXTRACTING, 'teeth marks')
    s.back()
    s.label('teeth marks')
    s.say("The old chair… Its straps are scorched black.")
    s.say("KEFKA: Ah, this takes me back!")
    s.back()
    s.label('attendant')
    s.say("SOLDIER: The lift's just south of the tubes. Please don't tell him I told you!")
    s.back()
    s.label('take lift')
    s.when(EXTRACTING, 'office trip')
    s.back()
    s.label('office trip')
    s.say("One floor down…")
    fade_out(s)
    arrive(s, OFFICE, 120, 18, UP)
    fade_in(s)
    s.say("CLERK: Professor Cid's out. If you have a message, leave it on his desk.")
    play_on(s)


def office(s):
    s.label('clerk')
    s.when(KEY, 'shift change')
    s.say("CLERK: His desk? Straight up from the door. Old reports are over here, behind me.")
    s.back()
    s.label('shift change')
    s.say("CLERK: Take the south door to the assembly line. Watch your step!")
    s.back()
    s.label('files')
    s.say("War of the Magi… The Statues…\fA whole shelf of books. One little slip of paper marks the same page in each.")
    s.say("…and the three turned themselves to stone…")
    s.move(LEADER, face(DOWN), rest(8))
    s.say("KEFKA: Now, what would it take to wake THEM up?")
    s.back()

    s.label('cabinet')
    s.when(KEY, 'desk drawer')
    s.say("The top drawer's locked.")
    s.ask(None, ("Use Fire", 'burn'), ("Look underneath", 'under'))
    s.label('burn')
    s.do(0x55, 0x20, SOUND, 0x51)
    s.quarters(2)
    s.say("CLERK: FIRE!!\fKEFKA: Well, don't just stand there! Go get some water!")
    s.move(0x10, speed(3), walk(DOWN, 7), HIDE)
    s.say("The drawer falls open.")
    s.go('found key')
    s.label('under')
    s.say("The bottom of the drawer is loose.")
    s.move(LEADER, pose(KNEELS), rest(7), face(UP))
    s.say("KEFKA: What a piece of junk!")
    s.label('found key')
    s.flag(KEY)
    s.say("Found the master key!\fA faded tag reads…\nHUMAN INFUSION UNIT\nPower room below assembly line.")
    s.label('desk drawer')
    s.ask("On the desk…", ("Infusion orders", 'orders on desk'), ("Adult subject No. 1", 'report'),
          ("Leave", 'out of office'))
    s.label('orders on desk')
    s.say("NARSHE EXPEDITION\nIce, Ice 2, Drain, Muddle\nApproved by Cid")
    s.say("Cid's signature covers the back of the page. Somebody's been practicing…")
    s.go('desk drawer')
    s.label('report')
    s.say("Adult subject No. 1\nMagical capacity greatly exceeds our expectations.\f"
          "However, a marked change in the subject's disposition…\f"
          "There will be no other subjects.")
    s.when(READ, 'old joke')
    s.flag(READ)
    s.quarters(4)
    fade_out(s)
    s.flag(rig.MEMORY)
    kefka_crown.sits_there(s)
    kefka_crown.rooms.throws(s, True)
    s.move(kefka_crown.CID_THERE, face(LEFT), rest(1))
    s.below = True
    # He was asleep, Cid thought.
    s.move(LEADER, pose(0x20), rest(1))
    fade_in(s)
    s.say("CID: He's asleep. He won't feel a thing.")
    s.flag(rig.FROM_LEFT)
    s.quarters(7)
    s.flag(rig.OVERLOAD)
    s.do(0x58, 0xF3, SOUND, 0x50)
    s.move(LEADER, pose(SHOCKED), rest(10))
    s.say("CID: It's going in too fast! It's too much for him!\fShut it off! SHUT IT OFF!!")
    s.flag(rig.OVERLOAD, False)
    s.flag(rig.FROM_LEFT, False)
    s.do(0x55, 0xE0, 0x58, 0)
    s.move(LEADER, pose(0x20), rest(1))
    s.quarters(6)
    s.say("CID: ……Kefka?")
    s.below = False
    fade_out(s)
    s.flag(rig.MEMORY, False)
    s.do(0x39)
    arrive(s, OFFICE, 120, 14, UP)
    fade_in(s)
    s.quarters(4)
    s.label('old joke')
    s.say("KEFKA: “Disposition”!? What's wrong with my DISPOSITION!?")
    s.label('out of office')
    s.say("KEFKA: Now, down to the assembly line!")
    play_on(s)
    s.label('office exit')
    s.when(KEY, 'at assembly')
    s.say("KEFKA: Not without that key! He said it was in his desk!")
    s.move(LEADER, speed(2), walk(UP, 1))
    s.back()


def goes_back(s, way):
    s.move(LEADER, speed(2), walk(way, 1))
    s.back()


def machinery(s):
    s.label('at assembly')
    fade_out(s)
    arrive(s, FLOOR, 12, 8, DOWN, name=True)
    fade_in(s)
    s.quarters(9)                       # the place's name has the window for as long
    s.move(MAN, face(RIGHT), rest(2))
    s.say("SOLDIER: This floor's closed, Sir! The Armor's running wild!")
    s.move(LEADER, face(LEFT), rest(3))
    s.say("KEFKA: Then catch it! I have business in the power room.")
    s.say("SOLDIER: That's down the parts belt, Sir. And it's going so fast it'd take your legs off!")
    s.say("SOLDIER: Both crews have to slow the line. The west crew's by the machines at the foot of the stairs.")
    s.say("SOLDIER: The east crew's up in the storeroom, clear across the floor.")
    s.say("KEFKA: Do I have to do EVERYTHING myself!?")
    play_on(s)

    s.label('floor directions')
    s.when(ALARM, 'fallen guard')
    s.when(ESCORT, 'delivery')
    s.say("SOLDIER: West crew's at the foot of these stairs, east crew's in the storeroom. "
          "The parts belt is between them.")
    s.back()

    gossips(s)
    stations(s)
    parts_belt(s)

    s.label('scrap room')
    s.when(ALARM, NOTHING)
    s.say("KEFKA: Phew! What a stench!")
    goes_back(s, UP)
    s.label('lift')
    s.when(ALARM, 'going up')
    s.say("The lift won't budge while the belts are running.")
    s.back()
    s.label('operator')
    s.when(ESCORT, 'chute ready')
    s.say("SOLDIER: The power room? Go around that big machine, Sir. And mind the chute!")
    s.back()
    s.label('chute ready')
    s.say("SOLDIER: The chute's ready, Sir. It's at the bottom of the room.")
    s.back()

    s.label('junction')
    s.when(ALARM, NOTHING)
    s.when(ESCORT, 'next load')
    s.back()
    s.label('platform')
    s.when(ALARM, NOTHING)
    s.when(ESCORT, 'at chute')
    s.label('generator')
    s.say("The master key fits!\fTwo brass plates read…\nTO ARMOR       TO CHAIR")
    s.label('feed')
    s.ask("Divert the current…", ("To the chair", 'chair'), ("To the Armor", 'armor test'))
    s.label('armor test')
    s.do(SOUND, 0xBB, 0x58, 0xF2)
    s.quarters(2)
    s.do(0x58, 0)
    s.say("VOICE: HEY!!\fKEFKA: Ha, ha! It works!")
    s.go('feed')
    s.label('chair')
    s.do(SOUND, 0x50, 0x55, 0x80)
    s.quarters(3)
    s.say("Somewhere overhead a motor starts to turn…")
    s.say("KEFKA: Now THAT'S more like it!")
    fade_out(s)
    s.flag(rig.CHAIR_OUT)
    arrive(s, RESEARCH, 10, 15, LEFT)
    fade_in(s)


def gossips(s):
    """Two soldiers by the belt talk about Narshe. Whatever he does to them, nobody guards it from then on."""
    s.label('talk of narshe')
    s.when(HEARD, NOTHING)
    s.flag(HEARD)
    s.move(LEADER, face(RIGHT), rest(4))
    s.say("SOLDIER: Fifty men he took to Narshe! And you know what he came back with?")
    s.say("SOLDIER: The Esper?")
    s.say("SOLDIER: A head cold!")
    s.quarters(2)
    s.say("SOLDIER: I heard he ran the whole way down the mountain!")
    s.move(LEADER, pose(SHOCKED), rest(5), face(RIGHT))
    s.say("KEFKA: I did NOT run!\nI was in a hurry!")
    s.move(GOSSIP_1, pose(SHOCKED), rest(6), face(LEFT), wait=False)
    s.move(GOSSIP_2, pose(SHOCKED), rest(6), face(LEFT))
    s.say("SOLDIER: S…Sir Kefka! We were just guarding the belt!")
    s.ask(None, ("Go and guard Narshe!", 'to narshe on foot'), ("Give me your boots!", 'boots'))
    s.label('to narshe on foot')
    s.say("SOLDIER: Narshe? But, Sir, the transport doesn't leave until…")
    s.say("KEFKA: Who said anything about a transport? You like running so much!")
    s.go('gossips leave')
    s.label('boots')
    s.flag(BOOTS)
    s.say("SOLDIER: Our boots, Sir? But the floor's all grating…")
    s.say("KEFKA: Then you'd better not run!")
    s.move(LEADER, face(DOWN), rest(5))
    s.do(SOUND, 0xBA)
    s.quarters(2)
    s.say("Kefka drops two pairs of boots into the machinery.")
    s.move(LEADER, face(RIGHT))
    s.label('gossips leave')
    s.move(GOSSIP_1, pose(BOWS), rest(6), wait=False)
    s.move(GOSSIP_2, pose(BOWS), rest(6))
    s.say("SOLDIER: ……Yes, Sir.")
    s.do(0x78, GOSSIP_1, 0x78, GOSSIP_2, 0x78, LEADER)
    s.move(GOSSIP_1, speed(2), walk(DOWN, 2), walk(LEFT, 11), HIDE, wait=False)
    s.move(GOSSIP_2, rest(4), speed(2), walk(DOWN, 1), walk(LEFT, 11), HIDE, wait=False)
    s.quarters(5)
    s.move(LEADER, face(LEFT), rest(8), LAUGHS * 3, face(RIGHT))
    s.until_done(GOSSIP_2)
    play_on(s)


def stations(s):
    """The two crews. Each has a suit of Armor out of hand; the west one has it twice."""
    s.label('west station')
    s.when(ALARM, 'engineer down')
    s.when(ESCORT, 'restart')
    s.when(WEST_DONE, 'line slowed')
    s.say("ENGINEER: The Armor's gone berserk, Sir! It won't shut down!")
    s.say("KEFKA: Then MAKE it shut down!")
    s.say("ENGINEER: Look out, Sir!\nHere it comes!")
    runs_wild(s, WEST_ARMOR, 647)
    s.flag(WEST_DONE)
    s.do(SOUND, 0x15)
    s.say("The west line slows to a crawl.")
    s.when(EAST_DONE, 'both slowed')
    s.say("ENGINEER: The east line's still going full speed! That's the foreman's, up in the storeroom.")
    play_on(s)

    s.label('east station')
    s.when(ALARM, 'foreman down')
    s.when(EAST_DONE, 'line slowed')
    s.say("FOREMAN: Stay back! The Armor's guarding the switch!")
    s.say("KEFKA: Stand aside. I'll give it a little jolt!")
    runs_wild(s, EAST_ARMOR, 648)
    s.flag(EAST_DONE)
    s.do(SOUND, 0x15)
    s.say("The east line slows to a crawl.")
    s.when(WEST_DONE, 'both slowed')
    s.say("FOREMAN: The west line's still going full speed! Try the engineer, down by the machines.")
    play_on(s)

    s.label('both slowed')
    s.say("SOLDIER: That's got it! You can climb onto the parts belt now, Sir!")
    play_on(s)
    s.label('line slowed')
    s.say("SOLDIER: This end's behaving itself now, Sir.")
    s.back()

    # With the Espers on the belt it has to run again, and what it runs with it.
    s.label('restart')
    s.when(BELT_ON, 'belt rolling')
    s.say("KEFKA: Start the belt!")
    s.say("ENGINEER: Again? You just had us slow it down! The Armor's on the same line, Sir!")
    s.say("KEFKA: I don't care! Just START it!")
    s.do(SOUND, 0x15)
    s.flag(TROUBLE)
    runs_wild(s, WEST_ARMOR, 647)
    s.flag(BELT_ON)
    s.do(SOUND, 0x15)
    s.do(0x38)
    s.move(CAMERA, speed(4), walk(UP, 11), walk(RIGHT, 17))
    s.quarters(2)
    s.say("IFRIT: Shiva…\nAre you there…?")
    s.say("SHIVA: I'm here.")
    for who, wait in ((IFRIT, False), (SHIVA, True)):
        s.move(who, b'\xC7', speed(2), walk(RIGHT, 9), HIDE, wait=wait)
    s.quarters(3)
    s.move(CAMERA, speed(4), walk(LEFT, 17), walk(DOWN, 11))
    s.do(0x39)
    s.say("KEFKA: Hey! Nobody leaves without ME!")
    play_on(s)
    s.label('belt rolling')
    s.say("ENGINEER: They're on their way down, Sir. You can catch the belt behind them.")
    s.back()


def runs_wild(s, armor, formation):
    s.do(SOUND, 0xBB, 0x58, 0xF2)
    s.quarters(2)
    s.do(0x58, 0, 0x42, armor)
    fight(s, formation)


def parts_belt(s):
    """The way down, by the original's own ride. It begins on two squares, with a script for each."""
    for y, ride in ((17, 0x275BB), (18, 0x275C9)):
        def here(name):
            return '%s at %d' % (name, y)

        s.label('belt %d' % y)
        s.when(ALARM, 'belt dead')
        s.when(ESCORT, here('espers ahead'))
        s.when(WEST_DONE, here('west slow'))
        s.go('belt too fast')
        s.label(here('west slow'))
        s.when(EAST_DONE, here('ride'))
        s.go('belt too fast')
        s.label(here('ride'))
        s.when(RODE, ride)
        s.flag(RODE)
        s.say("A sign over the belt reads…\nSCRAP METAL ONLY")
        s.say("KEFKA: Do I LOOK like scrap metal!?")
        s.go(ride)
        s.label(here('espers ahead'))
        s.when(BELT_ON, here('after them'))
        s.go('belt stuck')
        s.label(here('after them'))
        for who, x in ((IFRIT, 39), (SHIVA, 41)):
            s.move(who, b'\xC6', put(x, 32), face(DOWN), SHOW)
            s.do(0x41, who)
        s.go(ride)
    s.label('belt too fast')
    s.say("Pieces of Armor go shooting by. It's much too fast to climb on!")
    goes_back(s, LEFT)
    s.label('belt stuck')
    s.say("KEFKA: What do I have to do, PUSH them?")
    s.say("The belt isn't moving. The west crew has the switch.")
    goes_back(s, LEFT)
    s.label('belt dead')
    s.say("The belt's stopped dead.")
    goes_back(s, LEFT)


def infusions(s):
    s.below = True
    s.say("SOLDIER: Sir! The old unit's drawing power again!")
    s.say("KEFKA: Be a good boy and fasten these straps. Leave my hands free.")
    s.move(WEST, face(LEFT))
    s.say("SOLDIER: Ifrit's on the left. Shiva's on the right.\fThe last man who pulled that switch is still in "
          "the infirmary…")
    s.say("KEFKA: Then it's a good thing YOU'RE here!")
    s.move(WEST, pose(SHOCKED), rest(6), face(LEFT))
    s.say("IFRIT: You again…")
    s.move(LEADER, face(LEFT))
    s.say("KEFKA: Why, you remember me!")
    s.say("IFRIT: I remember that horrible laugh…")
    s.quarters(4)
    s.say("KEFKA: I'm flattered!")
    s.label('ifrit switch')
    s.ask(None, ("Drain Ifrit's magic!", 'start fire'), ("Examine the gauge", 'gauge'))
    s.label('gauge')
    s.say("A red line is painted across the gauge.\nSTOP HERE")
    s.say("KEFKA: Cid worries too much!")
    s.go('ifrit switch')
    s.label('start fire')
    s.move(WEST, pose(0x10), rest(5), face(LEFT))
    rig.transfer(s, rig.FIRE2)
    s.move(LEADER, face(LEFT), rest(10))
    s.say("KEFKA: MORE!")
    s.say("IFRIT: NO!")
    s.do(0x55, 0x20, SOUND, 0x51)
    s.say("SOLDIER: Sir! He's breaking loose!\fKEFKA: Let him! I'll teach him some manners!")
    fight(s, 645)
    s.move(0x11, put(4, 14), face(DOWN))
    s.quarters(4)
    s.say("SOLDIER: The gauge is at zero… But he's still breathing!")
    s.move(LEADER, face(RIGHT))
    s.say("SHIVA: Let him go!")
    s.say("KEFKA: Don't worry, my dear. I haven't forgotten YOU!")
    s.say("SHIVA: Take my power… Just let him go.")
    s.move(LEADER, face(LEFT), rest(10), face(RIGHT))
    s.say("KEFKA: It's a deal! If only they were ALL so helpful!")
    s.move(WEST, face(RIGHT), pose(0x10), rest(6), face(RIGHT))
    rig.transfer(s, rig.SLOW)
    s.say("SOLDIER: That's the limit, Sir!")
    s.move(LEADER, face(RIGHT), rest(6))
    s.say("SHIVA: You promised…")
    s.say("KEFKA: Did I? How careless of me!")
    s.say("KEFKA: Again! Take it ALL this time!")
    s.move(WEST, face(DOWN), rest(6))
    s.say("SOLDIER: But, Sir! You gave her your word!")
    s.say("KEFKA: Oh, all RIGHT! I'll do it myself!")
    s.move(LEADER, pose(0x10), rest(5))
    rig.transfer(s, rig.RASP)
    s.do(0x58, 0xF3, SOUND, 0xBB, 0x55, 0x80)
    s.quarters(3)
    s.do(0x58, 0)
    s.say("SOLDIER: The glass! It's cracking!")
    s.say("SHIVA: IFRIT!!")
    fight(s, 646)
    s.move(0x14, put(15, 14), face(DOWN))
    s.quarters(5)
    s.say("SOLDIER: I don't believe it… In one sitting you've taken in more magic than…")
    s.move(LEADER, face(UP))
    s.say("KEFKA: Well? Go on! SAY it!")
    s.quarters(3)
    s.say("SOLDIER: …Than General Celes, Sir.")
    s.move(LEADER, face(DOWN), rest(12))
    s.say("KEFKA: Celes!? Hah! She's nothing compared to me!")
    s.say("SOLDIER: Shall I have the men put these two back in their cells?")
    s.say("KEFKA: What for? So we can feed 'em? Send 'em down to the belt!")
    s.say("KEFKA: And put my chair away. Somewhere SAFE!")
    s.below = False
    s.flag(rig.CHAIR_OUT, False)
    s.flag(rig.CHAIR_GONE)
    s.flag(EXTRACTING, False)


def escort(s):
    fade_out(s)
    s.flag(ESCORT)
    arrive(s, FLOOR, 23, 20, UP)
    fade_in(s)
    s.move(MAN, rest(3))
    s.say("SOLDIER: Two for the cells, Sir?")
    s.move(LEADER, face(LEFT), rest(2))
    s.say("KEFKA: No! For the CHUTE! Get this thing moving!")
    s.say("SOLDIER: But, Sir, you had us slow it down! It can't carry THEM at that speed.")
    s.quarters(3)
    s.say("KEFKA: Then speed it UP again, you dolt!")
    s.say("SOLDIER: The engineer has the switch, Sir. Back at the west end, by the machines.")
    play_on(s)

    s.label('delivery')
    s.when(BELT_ON, 'on their way')
    s.say("SOLDIER: The switch is at the west end, Sir, by the machines.")
    s.back()
    s.label('on their way')
    s.say("SOLDIER: They went by just now, Sir. She was holding his hand.")
    s.say("KEFKA: Who cares!?")
    s.back()

    s.label('next load')
    s.when(LOADED, NOTHING)
    s.flag(LOADED)
    s.do(SOUND, 0x15)
    s.move(IFRIT, speed(1), walk(DOWN, 2), wait=False)
    s.move(SHIVA, speed(1), walk(DOWN, 2))
    s.say("SHIVA: Ifrit…")
    s.say("IFRIT: Save your strength.")
    s.say("SHIVA: …Ramuh…")
    s.move(LEADER, face(UP), rest(5))
    s.say("KEFKA: Ramuh!? That old goat ran off and LEFT you here!")
    s.quarters(4)
    s.move(LEADER, face(DOWN))
    s.back()

    s.label('at chute')
    s.move(IFRIT, speed(1), walk(DOWN, 3), wait=False)
    s.move(SHIVA, speed(1), walk(DOWN, 3))
    s.move(LEADER, face(UP))
    s.say("SOLDIER: The left chute goes to the holding cells, Sir. The right one's for scrap.")
    s.move(LEADER, face(LEFT), rest(7), face(RIGHT), rest(7), face(LEFT), rest(4), face(RIGHT), rest(4), face(UP))
    s.say("KEFKA: The scrap heap, of course! Here, let ME do it!")
    s.flag(ESCORT, False)


def pursuit(s):
    s.do(SOUND, 0xBB, 0x55, 0x20)
    s.quarters(2)
    s.say("VOICE: Intruders! Seal off the research facility!")
    fade_out(s)
    s.flag(ALARM)
    arrive(s, FLOOR, 40, 37, UP)
    fade_in(s)
    s.move(LEADER, face(LEFT), rest(5), face(RIGHT), rest(5))
    s.say("The belts have stopped. The only way up is the lift.")
    play_on(s)

    on_the_ledge(s)

    # What the Returners left behind them on the assembly line, all the way back to the door.
    s.label('cleaner')
    s.when(ALARM, 'nobody tells him')
    s.back()
    s.label('nobody tells him')
    s.say("SOLDIER: Intruders, Sir? Nobody ever tells us anything down here.")
    s.back()
    s.label('wreck')
    s.when(ALARM, 'broken armor')
    s.back()
    s.label('broken armor')
    s.when(WRECK_SEEN, NOTHING)
    s.flag(WRECK_SEEN)
    s.say("A suit of Magitek Armor, frozen solid.\nThere's frost on the controls.")
    s.quarters(2)
    s.say("KEFKA: That's CELES's work! The traitor!")
    s.back()
    s.label('engineer down')
    s.say("ENGINEER: General Celes… She could have killed me! But she only froze the controls…")
    s.back()
    s.label('foreman down')
    s.say("FOREMAN: …He went through every crate in the place… Said he was a treasure hunter…")
    s.back()
    s.label('fallen guard')
    s.say("SOLDIER: They wanted to know where we keep the Espers.")
    s.say("KEFKA: And you TOLD them!?")
    s.say("SOLDIER: I…I'm sorry, Sir…")
    s.back()

    s.label('way out')
    s.when(ALARM, 'up to the lab')
    s.back()
    s.label('up to the lab')
    s.say("KEFKA: I don't need an army! One little lie will do the trick!")
    s.flag(ALARM, False)


def on_the_ledge(s):
    """The lift is the original's. From the ledge he sees the two come out from where they watched him."""
    s.label('going up')
    s.do(SOUND, 0xDF, 0x78, LEADER)
    s.move(LEADER, b'\xC7', speed(1), walk(UP, 2), wait=False)
    s.move(LIFT, speed(1), walk(UP, 2))
    s.until_done(LEADER)
    s.do(0xF6, 0xF2, 0, 0)
    s.move(LEADER, speed(2), b'\xC6', JUMP, walk(UP, 1), face(RIGHT))
    s.move(SCOUT, speed(3), walk(LEFT, 3), rest(2))
    s.say("SOLDIER: Sir Kefka! Returners! They jumped on the belt right behind you!")
    s.move(LEADER, pose(SHOCKED), rest(6), face(RIGHT))
    s.say("KEFKA: Behind ME!? Who was guarding that belt!?")
    s.quarters(3)
    s.when(BOOTS, 'no boots')
    s.say("SOLDIER: …You sent them to Narshe, Sir.")
    s.go('nobody guarded it')
    s.label('no boots')
    s.say("SOLDIER: …You took their boots, Sir.")
    s.label('nobody guarded it')
    s.move(LEADER, face(DOWN), rest(12))
    s.say("KEFKA: ……")
    s.do(0x78, THIEF, 0x78, GENERAL, 0x41, THIEF, 0x41, GENERAL)
    s.move(SCOUT, face(DOWN), rest(3))
    s.say("SOLDIER: Look, Sir! Down there, behind the crates!")
    s.do(0x38)
    s.move(CAMERA, speed(2), walk(LEFT, 4), walk(UP, 2))
    s.move(GENERAL, face(LEFT), rest(6), face(RIGHT), rest(4))
    s.below = True
    s.say("SOLDIER: General Celes! How did they get past the guards?")
    s.move(LEADER, face(LEFT), rest(6))
    s.say("KEFKA: She knows her way around! She used to be one of US!")
    s.say("SOLDIER: Shall I call for reinforcements?")
    s.say("KEFKA: Shhhh! They're going right where I want them!")
    s.below = False
    s.move(CAMERA, speed(2), walk(DOWN, 4), wait=False)
    s.move(GENERAL, speed(2), walk(DOWN, 3), walk(RIGHT, 2), walk(DOWN, 5), walk(LEFT, 2), walk(DOWN, 1), wait=False)
    s.move(THIEF, rest(6), speed(2), walk(DOWN, 3), walk(RIGHT, 3), walk(DOWN, 4), face(DOWN))
    s.until_done(GENERAL)
    s.move(GENERAL, face(UP), rest(10))
    s.quarters(3)
    s.move(GENERAL, face(DOWN), rest(4), speed(3), JUMP, walk(DOWN, 2), HIDE)
    s.move(THIEF, rest(10), speed(3), walk(DOWN, 1), walk(LEFT, 2), JUMP, walk(DOWN, 3), HIDE)
    s.move(CAMERA, speed(2), walk(UP, 2), walk(RIGHT, 4))
    s.do(0x39)
    s.say("KEFKA: Did you see that? He made her go first…")
    s.quarters(3)
    s.say("KEFKA: Hee, hee, hee!\nHe doesn't trust her!")
    s.move(LEADER, face(RIGHT), rest(3))
    s.say("SOLDIER: That chute comes out under the research facility, Sir. You can still head them off!")
    s.move(SCOUT, speed(2), walk(RIGHT, 3), face(LEFT))       # the ledge has room for one
    s.say("SOLDIER: Take this walkway around to the assembly line, and go up the stairs!")
    play_on(s)
    s.label('scout')
    s.say("SOLDIER: Follow the walkway around, Sir. The research facility's through the door at the top of the "
          "stairs.")
    s.back()
