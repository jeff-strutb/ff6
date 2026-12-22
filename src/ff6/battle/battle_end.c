/* How a battle ends: who has won, what is kept of it, and the last battle's next stage. */
#include "ff6.h"

enum {
    LAST_SLOT = 0x12,           /* ten battlers, two bytes apart: characters 0 to 6, monsters 8 to 18 */
    LAST_CHARACTER = 6,
    LAST_MONSTER = 0x0A,        /* counted from the first monster */
    FIRST_MONSTER = 8,
    NOBODY = 0x80,              /* a slot with this bit is nobody's */
    FALLEN = 0xC2,              /* wound, petrify, zombie */
    NONE = 0xFF
};

/* The battle is over: the caller, the battle's loop, returns at once too. */
static struct r_a16_y8_drop over(struct r_a16_y8 end)
{
    return (struct r_a16_y8_drop){end.a, end.y, true};
}

/* Nothing is decided yet. */
static struct r_a16_y8_drop goes_on(u16 a, u8 y)
{
    BattleEndNothing();
    return (struct r_a16_y8_drop){a, y, false};
}

/*
 * @routine C2:47E3 BattleLeaveParty
 * WHAT IT DOES: Takes a character out of the party for good.
 * HOW: Clears the character's flags in the saved game, found by its number at place_record.
 * WAITS: no.
 * Entry: the character's slot. Exit: nothing.
 */
void BattleLeaveParty(u8 slot)
{
    u8 who = rd8(place_record + slot);

    wr8(character_flags + who, 0);
    BattleEndNothing();
}

/*
 * @routine C2:47EC BattleEndNothing
 * WHAT IT DOES: Nothing; the return that the check for the end leaves by.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleEndNothing(void)
{
}

/* Shadow, alive after a won battle with somebody else still standing, may walk away: 1 in 16. */
static bool shadow_leaves(u8 shadow)
{
    enum { MAY_NOT_LEAVE = 0x08, IN_PARTY = 0x08 };

    if (shadow & NOBODY) {
        return false;
    }
    if (BattleRandomByte() >= 0x10) {
        return false;
    }
    if (rd8(sides_stand) != 0) {
        return false;
    }
    if (rd8(members_able_count) < 2) {
        return false;
    }
    if (rd8(fighter_states_1 + shadow) & FALLEN) {
        return false;
    }
    if (rd8(script_variables + 13) & MAY_NOT_LEAVE) {
        return false;
    }
    return (rd8(event_roster_second) & IN_PARTY) != 0;
}

/* Gaining Gau: asked once for a battle that is marked for it, and then 5 times in 8. */
static bool gau_comes_back(u8 gau)
{
    u8 asked;

    if (gau & NOBODY) {
        return false;
    }
    asked = rd8(battle_request_flags);
    wr8(battle_request_flags, asked & 0xFE);
    if (!(asked & 0x01)) {
        return false;
    }
    if (BattleRandomByte() >= 0xA0) {
        return false;
    }
    if (rd8(script_variables + 13) & 0x02) {
        return true;
    }
    return rd8(members_able_count) >= 2;
}

/*
 * @routine C2:47ED BattleCheckEnd
 * WHAT IT DOES: Decides whether the battle is over, and how: called off by a command, fled,
 * lost, swallowed whole, or won. After a win Gau may come back and Shadow may leave.
 * HOW: An end that something asked for at battle_end_way goes by the table at C2:48F5, unless
 * not_last_battle says that this is the last battle's row of stages. Then, in this order: the flag
 * that the battle is to end without more ado; the battle that must not end now (end_held_off);
 * nobody of the party standing, which is a loss, or an escape when somebody got away; no
 * monster standing, which is the next stage of the last battle or a win.
 * WAITS: as the last messages do.
 * Entry: a and y as they are, for they are handed back. Exit: drop when the battle ended or
 * began anew, so that the loop which called returns as well; only the high byte of A counts.
 */
struct r_a16_y8_drop BattleCheckEnd(u16 a, u8 y)
{
    enum { ALL_SWALLOWED = 0x80, ENDED_QUIETLY = 0x20, LOST = 0x29 };
    struct r_y8_drop stage;
    u8 v, who;

    if (rd8(not_last_battle) != 0) {
        v = rd8(battle_end_way);
        if (v != 0) {
            return over(BattleEndTable(v));
        }
    }

    if (rd8(battle_flags + 8) & ENDED_QUIETLY) {
        set8(script_variables + 12, ENDED_QUIETLY);
        return over(BattleEndPlain());
    }
    if (rd8(end_held_off) != 0) {
        return goes_on(a, y);
    }

    if (rd8(members_able) == 0) {
        v = rd8(members_swallowed);
        if (v != 0 && v == rd8(members_all)) {
            set8(script_variables + 12, ALL_SWALLOWED);
            return over(BattleEndPlain());
        }
        if (rd8(members_gone) != 0) {
            return over(BattleEndFled());
        }
        v = rd8(colosseum_match);
        if (v == 0) {
            v = LOST;
        }
        BattleEndSay(v);
        return over(BattleEndClose());
    }

    if (rd8(foes_able_count) != 0) {
        return goes_on(a, y);
    }
    if (rd8(not_last_battle) == 0) {
        stage = BattleLastBattleStage(y);
        if (stage.drop) {
            return (struct r_a16_y8_drop){a, stage.y, true};
        }
        y = stage.y;
    }

    who = rd8(slot_of_character + 11);
    if (gau_comes_back(who)) {
        return over(BattleEndGauReturns(who, y));
    }
    who = rd8(slot_of_character + 3);
    if (shadow_leaves(who)) {
        return over(BattleEndShadowLeaves(0x08, who));
    }
    BattleWon();
    return over(BattleEndClose());
}

/*
 * @routine C2:488F BattleEndClose
 * WHAT IT DOES: Writes the party back into the saved game and closes the battle down.
 * HOW: The battle's loop, which called the check for the end, is left as well.
 * WAITS: as the display's closing does.
 * Entry: nothing. Exit: a as the closing leaves it; y as the writing back does.
 */
struct r_a16_y8 BattleEndClose(void)
{
    u8 y = BattleWriteBack();
    u16 a = BattleCloseDisplay();

    return (struct r_a16_y8){a, y};
}

/*
 * @routine C2:4897 BattleEndFled
 * WHAT IT DOES: Ends a battle the party ran away from.
 * HOW: No item for the winner of a colosseum match ($FF at menu_answer), and bit $10 of (script_variables + 12)
 * tells the field that the party fled.
 * WAITS: as the display's closing does.
 * Entry: nothing. Exit: a and y as the closing leaves them.
 */
struct r_a16_y8 BattleEndFled(void)
{
    wr8(menu_answer, NONE);
    set8(script_variables + 12, 0x10);
    return BattleEndPlain();
}

/*
 * @routine C2:48A1 BattleEndPlain
 * WHAT IT DOES: Ends a battle with neither prize nor message.
 * HOW: Settles the display, writes back and closes.
 * WAITS: as the display does.
 * Entry: nothing. Exit: a and y as the closing leaves them.
 */
struct r_a16_y8 BattleEndPlain(void)
{
    (void)BattleEndSettle();
    return BattleEndClose();
}

/*
 * @routine C2:48A6 BattleEndShadowLeaves
 * WHAT IT DOES: Shadow leaves the party after the battle, for good.
 * HOW: Clears the event flag of his being there and his place in the party, takes his esper
 * away with $FF, marks him as no longer present, and queues the scene of his going.
 * WAITS: as the battle does, whose loop goes on until the scene is over.
 * Entry: the event flag's bit; his slot. Exit: a and y as the battle's loop leaves them.
 */
struct r_a16_y8 BattleEndShadowLeaves(u8 flag, u8 slot)
{
    enum { NOT_PRESENT = 0xFE, SCENE_LEAVES = 0x0B };
    u16 record;

    clear8(event_roster_second, flag);
    BattleLeaveParty(slot);
    record = rd16(member_record + slot);
    wr8(character_esper + record, NONE);
    BattleFlagsKeep(NOT_PRESENT, slot);
    set8(battle_options, 0x02);
    return BattleEndScene(SCENE_LEAVES, LO(record));
}

/*
 * @routine C2:48C4 BattleEndScene
 * WHAT IT DOES: Has a scene played before the battle can end.
 * HOW: Queues command $23 with the scene's number and starts the battle's loop afresh.
 * WAITS: as the battle does.
 * Entry: the scene; y, which goes on to the battle's loop. Exit: a and y as the battle's loop
 * leaves them.
 */
struct r_a16_y8 BattleEndScene(u8 scene, u8 y)
{
    (void)BattleActNow(0x23, scene);
    return BattleLoop(y);
}

/*
 * @routine C2:48CE BattleEndGauReturns
 * WHAT IT DOES: Gau comes back to the party after a battle on the Veldt.
 * HOW: Lists him among those to come in and those who stand on the monsters' side, has the
 * loop look at the lists (bit $04 of aim_exceptions), and queues the scene of his coming.
 * WAITS: as the battle does.
 * Entry: his slot; y, which goes on to the battle's loop. Exit: a and y as the battle's loop
 * leaves them.
 */
struct r_a16_y8 BattleEndGauReturns(u8 slot, u8 y)
{
    enum { SCENE_RETURNS = 0x1B };
    u8 gau = rd8(battler_bit + slot);

    set8(battlers_coming, gau);
    set8(party_as_enemies, gau);
    set8(aim_exceptions, 0x04);
    return BattleEndScene(SCENE_RETURNS, y);
}

/*
 * @routine C2:48E0 BattleEndGauLeaps
 * WHAT IT DOES: Gau has leapt: he leaves the party, and the battle ends.
 * HOW: Clears his place in the party and the event flag of his being there.
 * WAITS: as the display's closing does.
 * Entry: nothing. Exit: a and y as the closing leaves them.
 */
struct r_a16_y8 BattleEndGauLeaps(void)
{
    u8 gau = rd8(slot_of_character + 11);

    BattleLeaveParty(gau);
    clear8(battler_joined_marks, 0x08);
    return BattleEndRagesLearnt();
}

/*
 * @routine C2:48EB BattleEndRagesLearnt
 * WHAT IT DOES: Ends a battle after which Gau knows the monsters that were in it.
 * HOW: Notes them, writes back and closes.
 * WAITS: as the display's closing does.
 * Entry: nothing. Exit: a and y as the closing leaves them.
 */
struct r_a16_y8 BattleEndRagesLearnt(void)
{
    BattleLearnRages();
    return BattleEndClose();
}

/*
 * @routine C2:48F0 BattleEndLostByMessage
 * WHAT IT DOES: Ends the battle as a loss with a message of its own.
 * HOW: Message $36, then written back and closed as any other.
 * WAITS: as the message does.
 * Entry: nothing. Exit: a and y as the closing leaves them.
 */
struct r_a16_y8 BattleEndLostByMessage(void)
{
    BattleEndSay(0x36);
    return BattleEndClose();
}

/*
 * @routine C2:4903 BattleEndSettle
 * WHAT IT DOES: Brings the display to rest: no gauge, no menu, everything that was still moving
 * played out, equipment changed in battle put on.
 * HOW: Morph time spent is taken off, each character's window is closed (request 3), then 32
 * times the display runs on (request 1) with bit $80 of battle_marks set, and last come the
 * items taken back and request 10.
 * WAITS: as the display requests do.
 * Entry: nothing. Exit: x and the carry as the last routine leaves them.
 */
struct r_x8_c BattleEndSettle(void)
{
    enum { CLOSE_WINDOW = 3, RUN_ON = 1, LAST_REQUEST = 0x0A };
    struct r_a16_c given;
    struct r_a16_x8_c end;
    u16 a = 0;
    int i;

    BattleMorphSupplyPay();
    for (i = LAST_CHARACTER; i >= 0; i -= 2) {
        wr8(member_morph_left + i, 0);
        wr8(display_call_member, (u8)(i / 2));
        (void)BattleDisplayCall(CLOSE_WINDOW);
    }
    set8(battle_marks, 0x80);
    for (i = 0x20; i != 0; i--) {
        a = BattleDisplayCall(RUN_ON);
    }
    set8(items_to_hand_back, 0x0F);
    given = BattleItemsHandBack(W(HI(a), 0x0F), false);
    a = BattleDisplayCall(LAST_REQUEST);
    end = BattleApplyNewEquipment(a, given.c);
    return (struct r_x8_c){end.x, end.c};
}

/* A character's own part of what is written back: statuses, hit points, magic points. */
static void write_back_character(u8 slot)
{
    enum { GONE_TOO_1 = 0x10, GONE_TOO_2 = 0x11 };
    u8 who = rd8(battler_character + slot), high, low;
    u16 record;
    bool leaves = false;

    if (who & NOBODY) {
        return;
    }
    if (who == GONE_TOO_1 || who == GONE_TOO_2) {
        leaves = (rd8(fighter_states_1 + slot) & FALLEN) != 0;
    }
    if (!leaves) {
        u8 bit = rd8(battler_bit + slot);

        leaves = (bit & rd8(members_lost_for_good)) != 0;
    }
    if (leaves) {
        BattleLeaveParty(slot);
    }

    high = rd8(fighter_states_2 + 1 + slot) & 0xC0;
    low = rd8(fighter_states_1 + slot);
    record = rd16(member_record + slot);
    wr16(character_status + record, W(high, low));
    wr16(character_hp + record, rd16(fighter_hp + slot));
    if (rd16(fighter_mp_most + slot) != 0) {
        wr16(character_mp + record, rd16(fighter_mp + slot));
    }
}

/* The bag, from the battle's list of five bytes an item; an empty place has none of it. */
static void write_back_bag(void)
{
    enum { PLACES = 256, EACH = 5 };
    int place;

    for (place = PLACES - 1; place >= 0; place--) {
        u8 item = rd8(battle_items + place * EACH);
        u8 count = 0;

        wr8(bag_items + place, item);
        if (item != NONE) {
            count = rd8(battle_items + 3 + place * EACH);
        }
        wr8(bag_counts + place, count);
    }
}

/*
 * The item bet at the colosseum goes out of the bag. Once the last of it is gone the search
 * goes on for $FF, the empty places, and leaves them empty.
 */
static void take_the_bet(void)
{
    u8 item, left;
    int place;

    if (rd8(colosseum_match) == 0) {
        return;
    }
    item = rd8(menu_answer);
    if (item == NONE) {
        return;
    }
    for (place = 0xFF; place >= 0; place--) {
        if (item != rd8(bag_items + place)) {
            continue;
        }
        left = dec8(bag_counts + place);
        if (left == 0 || (left & 0x80)) {
            item = NONE;
            wr8(bag_items + place, NONE);
            wr8(bag_counts + place, 0);
        }
    }
}

/* A formation of which nothing is left counts as met, for the Veldt; only the first 512 do. */
static void note_formation(void)
{
    int i;

    if (rd8(battle_song_options) & 0x02) {
        return;
    }
    for (i = LAST_MONSTER; i >= 0; i -= 2) {
        struct r_a8_x8 flag;
        u8 high, met;

        if (rd8(monster_number + 1 + i) != 0) {
            continue;
        }
        high = rd8(first_battle + 1);
        if (high >> 1) {
            return;
        }
        flag = BattleBitInTable(rd8(first_battle), high & 1);
        met = flag.a | rd8(formations_met + flag.x);
        wr8(formations_met + flag.x, met);
        return;
    }
}

/*
 * @routine C2:4936 BattleWriteBack
 * WHAT IT DOES: Writes what the battle has changed into the saved game: hit points, magic
 * points, lasting statuses, the bag, the flags that monster scripts keep, and that this
 * formation has been met.
 * HOW: Magic points are written only for a character that has any. Characters $10 and $11 leave
 * the party when they have fallen, and so do those noted at members_lost_for_good. The bag is copied from
 * the battle's item list, 256 places of five bytes, and gives up the colosseum's bet. The
 * hit points of the monster at hp_kept_monster are kept for the next time it is met. The formation is
 * noted if one of its monsters has a number below 256.
 * WAITS: no.
 * Entry: nothing. Exit: Y, always $FB.
 */
u8 BattleWriteBack(void)
{
    u8 kept;
    int i;

    for (i = LAST_CHARACTER; i >= 0; i -= 2) {
        write_back_character((u8)i);
    }
    write_back_bag();
    take_the_bet();
    kept = rd8(hp_kept_monster);
    if (!(kept & NOBODY)) {
        wr16(script_variables + 14, rd16(fighter_hp + kept));
    }
    for (i = 0x13; i >= 0; i--) {
        wr8(battle_flags + i, rd8(script_variables + 4 + i));
    }
    note_formation();
    return 0xFB;
}

/*
 * @routine C2:4A07 BattleLearnRages
 * WHAT IT DOES: Gau learns the rage of every monster that was in the battle.
 * HOW: Each monster with a number below 256 sets its bit in the table of rages.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleLearnRages(void)
{
    int i;

    for (i = LAST_MONSTER; i >= 0; i -= 2) {
        struct r_a8_x8 flag;
        u8 known;

        if (rd8(monster_number + 1 + i) != 0) {
            continue;
        }
        flag = BattleBitInTable(rd8(monster_number + i), false);
        known = flag.a | rd8(rages_known + flag.x);
        wr8(rages_known + flag.x, known);
    }
}

/* Whether a character goes along to the next stage: there, on its feet and still taking part. */
static bool goes_along(u8 slot)
{
    if (!(rd8(fighter_marks + slot) & 0x01)) {
        return false;
    }
    if (rd8(fighter_states_1 + slot) & FALLEN) {
        return false;
    }
    return (rd8(battler_turn_bits + slot) & 0x04) != 0;
}

/*
 * @routine C2:4A22 BattleNextStage
 * WHAT IT DOES: Goes from one stage of the last battle to the next without leaving it. Who has
 * fallen stays behind and makes room for those waiting.
 * HOW: Closes the display script, settles the display and writes back. Whoever goes along keeps
 * his statuses but for dance, rage and others of $1101; the rest are taken off the list of
 * those here, and their statuses and the monsters' are wiped. Request 12 changes the
 * scene, and the battle is set up again from the start.
 * WAITS: as the display does.
 * Entry: nothing. Exit: a and y as the new battle leaves them.
 */
struct r_a16_y8 BattleNextStage(void)
{
    enum { CHANGE_SCENE = 0x0C };
    int slot;

    (void)BattleTurnShowEnd();
    (void)BattleEndSettle();
    (void)BattleWriteBack();
    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        if (slot < FIRST_MONSTER) {
            u8 who;

            if (goes_along((u8)slot)) {
                clear16(fighter_states_2 + slot, 0x1101);
                continue;
            }
            wr8(battler_character + slot, NONE);
            who = rd8(battler_bit + slot);
            clear8(battlers_off_ground, who);
            clear8(summons_used, who);
            clear8(last_stand_used, who);
        }
        BattleWipeStatuses((u8)slot);
    }
    (void)BattleDisplayCall(CHANGE_SCENE);
    return BattleSetUpAndRun();
}

/*
 * @routine C2:4A76 BattleLastBattleStage
 * WHAT IT DOES: Looks whether the battle just won is a stage of the last battle that another
 * one follows, and if so goes on to that one.
 * HOW: Three pairs of formations at C2:4AAB, this one and the next lying two bytes apart in one
 * row; the way the scene changes is the byte at C2:4AB3.
 * WAITS: as the display does, when it goes on.
 * Entry: y, handed back when there is no next stage. Exit: drop when it went on, with y as the
 * new battle leaves it: the battle's loop is left then.
 */
struct r_y8_drop BattleLastBattleStage(u8 y)
{
    int i;

    for (i = 4; i >= 0; i -= 2) {
        u16 stage = rd16(last_battle_stages + i);

        if (stage == rd16(battle_number)) {
            wr16(battle_number, rd16(last_battle_stages + 2 + i));
            wr8(stage_change_way, rd8(last_battle_changes + i));
            return (struct r_y8_drop){BattleNextStage().y, true};
        }
    }
    return (struct r_y8_drop){y, false};
}

/*
 * @routine C2:4A9E BattleWipeStatuses
 * WHAT IT DOES: Takes every status off a battler.
 * HOW: Clears its four bytes.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleWipeStatuses(u8 slot)
{
    wr8(fighter_states_1 + slot, 0);
    wr8(fighter_states_1 + 1 + slot, 0);
    wr8(fighter_states_2 + slot, 0);
    wr8(fighter_states_2 + 1 + slot, 0);
}
