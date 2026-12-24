/* victory_rewards.c: after a won battle: experience, magic points, spoils and money, and the lines about them. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

u8 items_to_hand_back;
Winnings winnings;

/* What the lines name: places in message_values. */
enum { VALUE_WHAT = 0, VALUE_COUNT = 1, VALUE_MEMBER = 1, VALUE_MONEY = 1, VALUE_MONEY_WON = 3 };

static bool monster_is_down(int monster)
{
    return battlers[MEMBERS + monster].monster_number != NO_MONSTER
        && (fighters[MEMBERS + monster].states & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)) != 0;
}

/*
 * @routine C2:5FD4 BattleSayLine
 * WHAT IT DOES: Shows one line of the battle's text, until it has been read.
 */
Flow BattleSayLine(u8 line)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        if (line == NO_LINE) {
            return flow_done();
        }
        step->at = SAYING;
    }
    if (BattleShowOneOrder((DisplayOrder){ .kind = SHOW_MESSAGE, .what = line }) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C2:5FCA BattleEndSay
 * WHAT IT DOES: Ends a lost battle: the display comes to rest and a line is said.
 */
Flow BattleEndSay(u8 line)
{
    enum { START, SETTLING, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        script_variables[VARIABLE_EVENTS] |= EVENT_LOST;
        step->at = SETTLING;
        /* fall through */
    case SETTLING:
        if (BattleEndSettle(true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SAYING;
        /* fall through */
    case SAYING:
        if (BattleSayLine(line) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:6279 BattleItemTake
 * WHAT IT DOES: Puts so many of an item in the bag, and names it for the line that tells of it.
 */
static void take_item(u16 item, u8 count)
{
    message_values[VALUE_WHAT] = item;
    BattleItemDescribe(item);
    item_described.count = count;
    BattleGfxRequestQueueItem(&item_described);
    BattleGfxTakeItemChanges();
}

/*
 * @routine C2:62C7 BattleItemsHandBack
 * WHAT IT DOES: Puts back in the bag what members had taken out and not used.
 */
void BattleItemsHandBack(void)
{
    for (int member = MEMBERS - 1; member >= 0; member--) {
        if (!(items_to_hand_back >> member & 1)) {
            continue;
        }
        items_to_hand_back &= (u8)~(1u << member);
        if (battler_item_held[member] != NOTHING) {
            BattleItemDescribe(battler_item_held[member]);
            item_described.count = 1;
            BattleGfxRequestQueueItem(&item_described);
            battler_item_held[member] = NOTHING;
        }
    }
}

/*
 * @routine C2:6235 BattleExperienceGive
 * WHAT IT DOES: Adds the experience won to a member's.
 */
static void give_experience(u8 member, u32 experience)
{
    enum { MOST_EXPERIENCE = 15000000 };
    Character *character = member_character(member);

    character->experience += experience;
    if (character->experience > MOST_EXPERIENCE) {
        character->experience = MOST_EXPERIENCE;
    }
}

/* Terra's time in her other form grows by twice the magic points. */
static void feed_morph_time(void)
{
    int time = game.morph_time + winnings.magic_points * 2;

    winnings.points_count = true;
    game.morph_time = time > 255 ? 255 : (u8)time;
}

/* What one member who still stands gets: what his relics add, the experience, and lessons from gear and esper. */
static void reward_member(u8 member, u32 experience)
{
    if ((battlers[member].near_death_relics & RELIC_MONEY_TWICE) && !winnings.money_doubled) {
        winnings.money_doubled = true;
        message_values[VALUE_MONEY_WON] *= 2;
    }
    if (battlers[member].character == CHARACTER_TERRA && winnings.party_learns) {
        feed_morph_time();
    }
    give_experience(member, experience);
    if (battlers[member].near_death_relics & RELIC_EXPERIENCE_TWICE) {
        give_experience(member, experience);
    }
    if (battlers[member].character < MAGIC_USERS) {
        BattleLearnFromGear(member);
        BattleLearnFromEsper(member);
    }
}

/* Adds up what the fallen monsters are worth; on the Veldt that is no experience. */
static void add_up_monsters(void)
{
    u32 experience = 0;

    for (int monster = 0; monster < MONSTERS; monster++) {
        if (!monster_is_down(monster)) {
            continue;
        }
        if (!(battle_request.flags & BATTLE_ON_VELDT)) {
            experience += battlers[MEMBERS + monster].monster_experience;
        }
        message_values[VALUE_MONEY_WON] += battler_money[MEMBERS + monster];
    }
    message_values[VALUE_WHAT] = experience / members_able_count;
}

/* The experience is shared by those standing and told of; then each of them has his. */
static Flow share_experience(void)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        add_up_monsters();
        step->at = SAYING;
    }
    if (BattleSayLine(message_values[VALUE_WHAT] != 0 ? LINE_EXPERIENCE : NO_LINE) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    for (int member = MEMBERS - 1; member >= 0; member--) {
        if (battlers_able & battler_bit((u8)member)) {
            reward_member((u8)member, message_values[VALUE_WHAT]);
        }
    }
    return flow_done();
}

static Flow tell_magic_points(void)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        if (!winnings.points_count || winnings.magic_points == 0) {
            return flow_done();
        }
        message_values[VALUE_WHAT] = winnings.magic_points;
        step->at = SAYING;
    }
    if (BattleSayLine(LINE_MAGIC_POINTS) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* The levels gained and the spells learnt, member by member from the last to the first. */
static Flow tell_members(void)
{
    enum { NEXT, LEVELS, LEARNT };
    struct { u8 seen; u8 member; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case NEXT:
            if (k->seen == MEMBERS) {
                return flow_done();
            }
            k->seen++;
            k->member = (u8)(MEMBERS - k->seen);
            if (battlers_able & battler_bit(k->member)) {
                message_values[VALUE_MEMBER] = k->member;
                step->at = LEVELS;
            }
            break;
        case LEVELS:
            if (BattleLevelsGain(k->member) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = battlers[k->member].character < MAGIC_USERS ? LEARNT : NEXT;
            break;
        case LEARNT:
            if (BattleLearnedSpellsTell(battlers[k->member].character) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = NEXT;
            break;
        }
    }
}

/* The lores seen in this battle become known, from the last to the first. */
static Flow learn_lores(void)
{
    enum { NEXT, SAYING };
    enum { FIRST_LORE = 0x8B };         /* its attack's number */
    struct { u8 seen; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        if (step->at == NEXT) {
            unsigned lore;

            if (k->seen == LORES) {
                return flow_done();
            }
            k->seen++;
            lore = (unsigned)LORES - k->seen;
            if (!bit_get(lores_seen, lore)) {
                continue;
            }
            bit_put(game.lores, lore, true);
            message_values[VALUE_WHAT] = FIRST_LORE + lore;
            step->at = SAYING;
        }
        if (BattleSayLine(LINE_LORE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = NEXT;
    }
}

/* With Mog in the party the ground fought on may teach a dance. True when it is a new one. */
static bool learn_dance(void)
{
    u8 dance;

    if (member_of_character[CHARACTER_MOG] == NOBODY) {
        return false;
    }
    dance = ground_dance[battle_request.background];
    if (dance >= COUNT(dance_list) || (game.dances >> dance & 1)) {
        return false;
    }
    game.dances |= (u8)(1u << dance);
    return true;
}

static Flow tell_dance(void)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        if (!learn_dance()) {
            return flow_done();
        }
        step->at = SAYING;
    }
    if (BattleSayLine(LINE_DANCE) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

static Flow tell_curse(void)
{
    return BattleSayLine(winnings.curse_broken ? LINE_CURSE_BROKEN : NO_LINE);
}

typedef struct Spoil { u16 item; u8 count; } Spoil;
enum { SPOILS = MONSTERS + 1 };         /* what each monster leaves, and what a dragon guarded */

/* The eleven battles with the dragons of the Dragon's Den, each of whom has guarded a new thing. */
static const struct { u16 battle, item; } guarded_things[] = {
    { 0x271, ITEM_OBOROZUKI }, { 0x272, ITEM_ANGEL_BRUSH }, { 0x273, ITEM_GUNGNIR }, { 0x275, ITEM_APOCALYPSE },
    { 0x276, ITEM_SAVE_THE_QUEEN }, { 0x277, ITEM_ZWILL_CROSSBLADE }, { 0x278, ITEM_SCORPION_TAIL },
    { 0x279, ITEM_LONGINUS }, { 0x27A, ITEM_GODHAND }, { 0x27B, ITEM_ZANMATO }, { 0x27C, ITEM_FINAL_TRUMP }
};

/* Draws what each fallen monster leaves, one time in eight the rare thing, and counts the same things together. */
static void draw_spoils(Spoil spoils[SPOILS])
{
    enum { RARE = 0x20 };               /* of 256 */

    for (int n = 0; n < SPOILS; n++) {
        spoils[n] = (Spoil){ NOTHING, 0 };
    }
    for (int monster = MONSTERS - 1; monster >= 0; monster--) {
        const MonsterLoot *loot;
        u8 item;

        if (!monster_is_down(monster)) {
            continue;
        }
        loot = &monster_loot[battlers[MEMBERS + monster].monster_number];
        item = BattleRandomByte() < RARE ? loot->rare_spoil : loot->common_spoil;
        if (item == NOTHING) {
            continue;
        }
        for (int n = 0; n < MONSTERS; n++) {
            if (spoils[n].item == item || spoils[n].item == NOTHING) {
                spoils[n].item = item;
                spoils[n].count++;
                break;
            }
        }
    }
    for (unsigned n = 0; n < COUNT(guarded_things); n++) {
        if (guarded_things[n].battle == first_battle) {
            int free = 0;

            while (spoils[free].item != NOTHING) {
                free++;
            }
            spoils[free] = (Spoil){ guarded_things[n].item, 1 };
        }
    }
}

/* Hands the spoils over with a line for each kind. */
static Flow give_spoils(void)
{
    enum { DRAWING, NEXT, SAYING };
    struct { Spoil spoils[SPOILS]; u8 next; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case DRAWING:
            draw_spoils(k->spoils);
            step->at = NEXT;
            break;
        case NEXT:
            if (k->next == SPOILS || k->spoils[k->next].item == NOTHING) {
                return flow_done();
            }
            message_values[VALUE_COUNT] = k->spoils[k->next].count;
            take_item(k->spoils[k->next].item, k->spoils[k->next].count);
            step->at = SAYING;
            break;
        case SAYING:
            if (BattleSayLine(k->spoils[k->next].count == 1 ? LINE_ITEM_FOUND : LINE_ITEMS_FOUND) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->next++;
            step->at = NEXT;
            break;
        }
    }
}

static Flow give_money(void)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        if (message_values[VALUE_MONEY_WON] == 0) {
            return flow_done();
        }
        message_values[VALUE_MONEY] = message_values[VALUE_MONEY_WON];
        step->at = SAYING;
    }
    if (BattleSayLine(LINE_MONEY) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    game.money += message_values[VALUE_MONEY_WON];
    if (game.money > MOST_MONEY) {
        game.money = MOST_MONEY;
    }
    return flow_done();
}

/* In the colosseum there is the prize and nothing else. */
static Flow give_prize(void)
{
    enum { START, SAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        take_item(colosseum.prize, 1);
        step->at = SAYING;
    }
    if (BattleSayLine(LINE_ITEM_FOUND) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* Ten Cactrots felled bring the big one, who comes only once; a flag tells it to the scripts. */
static void count_cactuses(void)
{
    enum { MONSTER_CACTROT = 0x4C, MONSTER_GIGANTUAR = 417, BONUS_FLAG_TEN_FELLED = 0x62 };

    for (int monster = 0; monster < MONSTERS; monster++) {
        if (!monster_is_down(monster)) {
            continue;
        }
        if (battlers[MEMBERS + monster].monster_number == MONSTER_GIGANTUAR) {
            game.cactuses = CACTUS_FELLED;
        } else if (battlers[MEMBERS + monster].monster_number == MONSTER_CACTROT && game.cactuses < CACTUSES_WANTED) {
            game.cactuses++;
            bonus_flag_set(BONUS_FLAG_TEN_FELLED, game.cactuses == CACTUSES_WANTED);
        }
    }
}

/* The magic points of the battle. The bonus content's tables have none for its battles. They give 10, as the original's
   hardest do, and 5 where only monsters of the original's were met. */
static u8 magic_points_won(void)
{
    enum { WITH_NEW_MONSTERS = 10, WITH_OLD_MONSTERS = 5 };

    if (first_battle < BATTLES_WITH_POINTS) {
        return battle_magic_points[first_battle];
    }
    if (first_battle < FIRST_NEW_BATTLE) {
        return 0;
    }
    for (int monster = 0; monster < MONSTERS; monster++) {
        if (monster_is_down(monster) && battlers[MEMBERS + monster].monster_number >= FIRST_NEW_MONSTER) {
            return WITH_NEW_MONSTERS;
        }
    }
    return WITH_OLD_MONSTERS;
}

/* The panels lose the second byte of the states, and nothing is won yet. */
static void begin_rewards(void)
{
    enum { SECOND_BYTE = 0xFF00 };

    for (int member = 0; member < MEMBERS; member++) {
        member_panels[member].states &= ~(States)SECOND_BYTE;
    }
    for (int value = 0; value < MESSAGE_VALUES; value++) {
        message_values[value] = 0;
    }
    winnings = (Winnings){
        .magic_points = magic_points_won(),
        .party_learns = (script_variables[VARIABLE_EVENTS] & EVENT_PARTY_LEARNS_MAGIC) != 0
    };
}

/*
 * @routine C2:5D57 BattleWon
 * WHAT IT DOES: Gives the party what it has won and says so, line by line.
 * HOW: In this order: experience, magic points, levels and spells of each member, lores, a dance, the shield whose
 * curse broke, the spoils and the money.
 */
Flow BattleWon(void)
{
    static Flow (*const rewards[])(void) = {
        share_experience, tell_magic_points, tell_members, learn_lores, tell_dance, tell_curse, give_spoils, give_money
    };
    enum { SHOWING_END, CHEERING, SETTLING, PRIZE, REWARDS };
    struct { u8 next; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case SHOWING_END:
        if (BattleTurnShowEnd() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        begin_rewards();
        count_cactuses();
        step->at = CHEERING;
        /* fall through */
    case CHEERING:
        if (BattleGfxRequestAfterWin() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SETTLING;
        /* fall through */
    case SETTLING:
        if (BattleEndSettle(true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = colosseum_match ? PRIZE : REWARDS;
        break;
    }
    if (step->at == PRIZE) {
        if (give_prize() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        return flow_done();
    }
    for (; k->next < COUNT(rewards); k->next++) {
        if (rewards[k->next]() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
