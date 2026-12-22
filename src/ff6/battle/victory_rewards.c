/* After a won battle: experience, magic points for learning, spoils and money, and the lines about them. */
#include "ff6.h"

/* The lines shown one after the other when the battle is won. */
enum {
    LINE_ITEM_ONE = 0x20, LINE_ITEM_MANY = 0x21, LINE_MONEY = 0x26, LINE_EXPERIENCE = 0x27,
    LINE_CURSE_BROKEN = 0x2A, LINE_LORE = 0x2D, LINE_LEVEL = 0x2E, LINE_MAGIC_POINTS = 0x35, LINE_DANCE = 0x40
};
/* $F0 notes what has happened or been said; $F1 is LEARNS_MAGIC or 0. */
enum { CURSE_BROKEN = 0x01, LEARNS_MAGIC = 0x08, MONEY_DOUBLED = 0x10 };
enum { LAST_MEMBER = 6, LAST_MONSTER = 10, ACTORS_WITH_MAGIC = 12, SPOIL_SLOTS = 6, NOTHING = 0xFF };

/* Holds a 3-byte number down to a limit, from the top byte on. */
static void hold_down(u32 number, u32 limit)
{
    int i;

    for (i = 2; i >= 0; i--) {
        u8 most = rd8(limit + i);
        u8 digits = rd8(number + i);
        if (most > digits) {
            break;
        }
        if (most < digits) {
            for (i = 2; i >= 0; i--) {
                wr8(number + i, rd8(limit + i));
            }
            break;
        }
    }
}

/* Adds up the experience at $2F35 and the money at $2F3E of the monsters who are down. */
static void add_up_monsters(void)
{
    enum { DOWN = 0x00C2, NO_EXPERIENCE = 0x0002 };
    int monster;

    for (monster = LAST_MONSTER; monster >= 0; monster -= 2) {
        bool over;
        u16 worth;

        if (!(rd16(fighter_states_1 + 8 + monster) & DOWN)) {
            continue;
        }
        if (!(rd16(battle_request_flags) & NO_EXPERIENCE)) {
            over = false;
            worth = rd16(monster_experience + monster);
            wr16(message_values, add16(worth, rd16(message_values), &over));
            if (over) {
                inc16(message_values + 2);
            }
        }
        over = false;
        worth = rd16(monster_money + monster);
        wr16(message_values + 9, add16(worth, rd16(message_values + 9), &over));
        if (over) {
            inc16(message_values + 11);
        }
    }
}

/* Divides the 3-byte experience by the number who share it, in two steps, and says what each gets. */
static void share_experience(void)
{
    struct r_a16_x16 part;
    u8 sharers;
    u16 high;

    wr16(scaled_product, rd16(message_values));
    high = rd16(message_values + 1);
    sharers = LO(rd16(members_able_count));
    part = BattleDivide_a16x16(high, sharers);
    wr16(scaled_product_part, part.a);
    wr16(scaled_product + 1, part.x);
    part = BattleDivide_a16x16(rd16(scaled_product), sharers);
    wr16(message_values, part.a);
    high = rd16(scaled_product_part);
    wr16(message_values + 1, high);
    if (high | rd16(message_values)) {
        BattleSayLine_a16x16(LINE_EXPERIENCE);
    }
}

static void double_money(void)
{
    u8 low = rd8(message_values + 9), middle, high;

    wr8(message_values + 9, (u8)(low << 1));
    middle = rd8(message_values + 10);
    wr8(message_values + 10, (u8)(middle << 1 | low >> 7));
    high = rd8(message_values + 11);
    wr8(message_values + 11, (u8)(high << 1 | middle >> 7));
}

/* The morph gauge takes twice the magic points, and stops at 255. */
static void feed_morph_gauge(void)
{
    u8 points = rd8(states_held_2 + 1), gauge;
    bool carry = (points & 0x80) != 0;

    gauge = add8((u8)(points << 1), rd8(morph_time), &carry);
    wr8(morph_time, carry ? 0xFF : gauge);
}

/* What one member who takes part gets: money and experience relics, the gauge, spells from gear and esper. */
static void reward_member(u8 member)
{
    enum { RELIC_MONEY = 0x10, RELIC_EXPERIENCE = 0x08, WITH_MORPH = 0 };
    u16 character;
    u8 actor, esper;

    if (rd8(near_death_relics + member) & RELIC_MONEY) {
        u8 done = rd8(battle_scratch_2);
        wr8(battle_scratch_2, done | MONEY_DOUBLED);
        if (!(done & MONEY_DOUBLED)) {
            double_money();
        }
    }
    if (rd8(battler_character + member) == WITH_MORPH) {
        u8 learns = rd8(battle_scratch_2 + 1);
        if (learns != 0) {
            set8(battle_scratch_2, learns);
            feed_morph_gauge();
        }
    }
    character = rd16(member_record + member);
    BattleExperienceGive(character);
    if (rd8(near_death_relics + member) & RELIC_EXPERIENCE) {
        BattleExperienceGive(character);
    }
    actor = rd8(battler_character + member);
    if (actor < ACTORS_WITH_MAGIC) {
        BattleLearnedSpellsOf(actor);
        character = rd16(member_record + member);
        BattleLearnFromGear(character);
        esper = rd8(character_esper + character);
        if (!(esper & 0x80)) {
            BattleLearnFromEsper(esper);
        }
    }
}

/* The 24 lores: those seen in this battle become known. */
static void learn_lores(void)
{
    enum { LORES = 24, FIRST_LORE = 0x8B };
    int lore;

    for (lore = LORES - 1; lore >= 0; lore--) {
        u8 bit = (u8)(1 << (lore & 7));
        if (rd8(lores_seen + (lore >> 3)) & bit) {
            wr8(lores_known + (lore >> 3), bit | rd8(lores_known + (lore >> 3)));
            wr8(message_values, (u8)(lore + FIRST_LORE));
            (void)BattleSayLine(LINE_LORE);
        }
    }
}

/* If the dancer is in the party, the ground fought on may teach a dance. */
static void learn_dance(void)
{
    u8 dance, bit, known;

    if (rd8(dancer_slot) & 0x80) {
        return;
    }
    dance = rd8(ground_dance + rd8(battle_ground));
    if (dance & 0x80) {
        return;
    }
    bit = BattleBitInTable(dance, false).a;
    known = rd8(dances_known);
    wr8(dances_known, known | bit);
    if (!(known & bit)) {
        (void)BattleSayLine(LINE_DANCE);
    }
}

/*
 * Draws what each fallen monster leaves, one time in eight the rare thing, and counts
 * the same things together: the items at $F0, how many at $F6.
 */
static void draw_spoils(void)
{
    int slot, monster;

    for (slot = SPOIL_SLOTS - 1; slot >= 0; slot--) {
        wr8(DP(battle_scratch_2, slot), NOTHING);
        wr8(DP(states_to_clear_2, slot), 0);
    }
    for (monster = LAST_MONSTER; monster >= 0; monster -= 2) {
        bool common;
        u16 row;
        u8 item;

        if (!(rd8(fighter_states_1 + 8 + monster) & 0xC2)) {
            continue;
        }
        common = BattleRandomByte() >= 0x20;
        row = (u16)(rd16(monster_number + monster) + (common ? 0x8000 : 0));
        row = (u16)(row << 2 | row >> 15);
        item = LO(rd16(monster_spoils + row));
        if (item == NOTHING) {
            continue;
        }
        for (slot = SPOIL_SLOTS - 1; slot >= 0; slot--) {
            u8 have = rd8(DP(battle_scratch_2, slot));
            if (have == item) {
                break;
            }
            if (have == NOTHING) {
                wr8(DP(battle_scratch_2, slot), item);
                break;
            }
        }
        inc8(DP(states_to_clear_2, (u8)slot));
    }
}

/* Hands the spoils over with a line for each. */
static void give_spoils(void)
{
    int slot;

    for (slot = SPOIL_SLOTS - 1; slot >= 0; slot--) {
        u8 item = rd8(DP(battle_scratch_2, slot)), count;

        if (item == NOTHING) {
            continue;
        }
        wr8(message_values, item);
        BattleItemDescribe(item);
        count = rd8(DP(states_to_clear_2, slot));
        wr8(message_values + 3, count);
        wr8(item_described + 3, count);
        BattleItemTake();
        (void)BattleSayLine(dec8(DP(states_to_clear_2, slot)) == 0 ? LINE_ITEM_ONE : LINE_ITEM_MANY);
    }
}

/*
 * Pays the money out, up to 9999999. The purse at $1860 and the money at $2F3E are reached
 * from $FD below them on, so that the count ends when it wraps.
 */
static void give_money(void)
{
    u8 any = rd8(message_values + 9);
    bool carry = false;
    int i;

    any |= rd8(message_values + 10);
    any |= rd8(message_values + 11);
    if (any == 0) {
        return;
    }
    wr8(message_values + 3, rd8(message_values + 9));
    wr8(message_values + 4, rd8(message_values + 10));
    wr8(message_values + 5, rd8(message_values + 11));
    (void)BattleSayLine(LINE_MONEY);
    for (i = 0xFD; i < 0x100; i++) {
        u8 purse = rd8(party_money_base + i);
        wr8(party_money_base + i, add8(purse, rd8(money_won_base + i), &carry));
    }
    hold_down(party_money, money_limit);
}

/*
 * @routine C2:5D57 BattleWon
 * WHAT IT DOES: Gives the party what it has won and says so, line by line.
 * HOW: In the arena ($3A97) that is only the prize at $0207. Else the experience of the
 * fallen monsters is shared by those standing and the money added up; the magic points
 * come from a table by battle, for battles below 512, and count only once the party
 * learns magic (bit 3 of $3EBC). Each member who takes part ($3A74) is seen to, twice
 * for experience with the relic for it; money is doubled once however many wear its
 * relic. Then the levels gained, lores, a dance, the shield whose curse broke, the
 * spoils and the money. With magic points of 128 and more the morph gauge gets one too
 * many, since a shift's carry is added in.
 * WAITS: as the lines do.
 * Entry: nothing. Exit: nothing.
 */
void BattleWon(void)
{
    int i, member;
    u16 battle;
    u8 points, happened;

    (void)BattleTurnShowEnd();
    for (i = 6; i >= 0; i -= 2) {
        wr8(panel_ailments + 1 + i, 0);
    }
    for (i = 11; i >= 0; i--) {
        wr8(message_values + i, 0);
    }
    (void)BattleDisplayCall(8);
    (void)BattleEndSettle();

    if (rd8(colosseum_match) != 0) {
        u8 prize;
        wr8(item_described + 3, 1);
        prize = rd8(arena_prize);
        wr8(message_values, prize);
        BattleItemDescribe(prize);
        BattleItemTake();
        (void)BattleSayLine(LINE_ITEM_ONE);
        return;
    }

    battle = rd16(first_battle);
    points = battle < 0x0200 ? rd8(battle_magic_points + battle) : 0;
    wr8(states_held_2 + 1, points);
    wr8(battle_scratch_2, 0);
    wr8(battle_scratch_2 + 1, rd8(script_variables + 12) & LEARNS_MAGIC);
    add_up_monsters();
    share_experience();

    for (member = LAST_MEMBER; member >= 0; member -= 2) {
        if (rd8(battler_bit + member) & rd8(members_able)) {
            reward_member((u8)member);
        }
    }
    happened = rd8(battle_scratch_2 + 1);
    if (happened & rd8(battle_scratch_2)) {
        points = rd8(states_held_2 + 1);
        if (points != 0) {
            wr8(message_values, points);
            wr8(message_values + 1, 0);
            wr8(message_values + 2, 0);
            BattleSayLine_x16(LINE_MAGIC_POINTS);
        }
    }

    for (member = LAST_MEMBER; member >= 0; member -= 2) {
        u16 character;

        if (!(rd8(battler_bit + member) & rd8(members_able))) {
            continue;
        }
        BattleLearnedSpellsOf(rd8(battler_character + member));
        character = rd16(member_record + member);
        wr8(message_values + 3, (u8)(member >> 1));
        wr8(battle_scratch_3, LINE_LEVEL);
        (void)BattleLevelsGain(character, (u16)member);
        if (rd8(battler_character + member) < ACTORS_WITH_MAGIC) {
            BattleLearnedSpellsTell();
        }
    }

    learn_lores();
    learn_dance();
    if (rd8(battle_scratch_2) & CURSE_BROKEN) {
        (void)BattleSayLine(LINE_CURSE_BROKEN);
    }
    draw_spoils();
    give_spoils();
    give_money();
}

/*
 * @routine C2:5FCA BattleEndSay
 * WHAT IT DOES: Ends the battle and says a line, as when the party is beaten.
 * HOW: Sets bit 0 of $3EBC and lets the last acts be shown first.
 * WAITS: as the line does.
 * Entry: a the line. Exit: nothing.
 */
void BattleEndSay(u8 a)
{
    set8(script_variables + 12, 0x01);
    (void)BattleEndSettle();
    (void)BattleSayLine(a);
}

/* Makes the display script that says a line, all but the call: opening 2, the line, and the end. */
static void prepare_line(u8 line)
{
    wr8(display_script + 1, line);
    wr8(display_script, 0x02);
    wr8(display_script + 4, 0xFF);
}

enum { NO_LINE = 0xFF, SERVICE_ORDERS = 4 };

/*
 * @routine C2:5FD4 BattleSayLine
 * WHAT IT DOES: Shows one line of battle text.
 * HOW: A single order for the display, run by its service 4. Line $FF is no line.
 * WAITS: as the display does.
 * Entry: a the line. Exit: the high byte of y, which is 0 with 8-bit index registers.
 */
u16 BattleSayLine(u8 a)
{
    if (a != NO_LINE) {
        prepare_line(a);
        (void)BattleDisplayCall(SERVICE_ORDERS);
    }
    return 0;
}

/* The same for a caller with 16-bit index registers. */
void BattleSayLine_x16(u8 a)
{
    if (a != NO_LINE) {
        prepare_line(a);
        BattleDisplayCall_x16(SERVICE_ORDERS);
    }
}

/* The same for a caller with all registers 16 bits wide. */
void BattleSayLine_a16x16(u8 a)
{
    if (a != NO_LINE) {
        prepare_line(a);
        BattleDisplayCall_x16(SERVICE_ORDERS);
    }
}

/*
 * @routine C2:6235 BattleExperienceGive
 * WHAT IT DOES: Adds the experience won to a character's.
 * HOW: The sum is made at $F6, held down to 15000000 and put back.
 * WAITS: no.
 * Entry: x the character's offset. Exit: nothing.
 */
void BattleExperienceGive(u16 x)
{
    bool carry = false;
    u16 won = rd16(message_values);
    u8 high;

    wr16(states_to_clear_2, add16(won, rd16(character_experience + x), &carry));
    high = rd8(message_values + 2);
    wr8(states_held_1, add8(high, rd8(character_experience + 2 + x), &carry));
    hold_down(states_to_clear_2, experience_limit);
    wr8(character_experience + 2 + x, rd8(states_held_1));
    wr16(character_experience + x, rd16(states_to_clear_2));
}

/*
 * @routine C2:6279 BattleItemTake
 * WHAT IT DOES: Puts the item made ready at $2E72 in the bag.
 * HOW: The display code's service 5, which fits it in the item list, and service 10.
 * WAITS: as the services do.
 * Entry: nothing. Exit: nothing.
 */
void BattleItemTake(void)
{
    (void)BattleDisplayCall(5);
    (void)BattleDisplayCall(10);
}

/*
 * @routine C2:62C7 BattleItemsHandBack
 * WHAT IT DOES: Puts back in the bag what party members had taken out and not used.
 * HOW: $3A8C says for whom, a bit each, and is cleared; the item is at $32F4, $FF for
 * none.
 * WAITS: as the display does.
 * Entry: a its high byte is only passed on, c. Exit: a what was read last; c as it came if
 * nobody had anything out, else set if the last of them had no item.
 */
struct r_a16_c BattleItemsHandBack(u16 a, bool c)
{
    int member;

    for (member = LAST_MEMBER; member >= 0; member -= 2) {
        u8 bit = rd8(battler_bit + member);
        u8 waiting = rd8(items_to_hand_back), item;

        wr8(items_to_hand_back, (u8)(waiting & ~bit));
        a = W(HI(a), bit);
        if (!(waiting & bit)) {
            continue;
        }
        item = rd8(battler_item_held + member);
        a = W(HI(a), item);
        c = item == NOTHING;
        if (c) {
            continue;
        }
        BattleItemDescribe(item);
        wr8(item_described + 3, 1);
        a = W(HI(BattleDisplayCall(5)), 0xFF);
        wr8(battler_item_held + member, NOTHING);
    }
    return (struct r_a16_c){ a, c };
}
