/* display_orders.c: what the battle's rules hand to its picture: acts, numbers and orders. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

ActRecord act_record;
ActRecord act_records[ACT_RECORDS];
u8 act_record_count;
DisplayOrder display_orders[DISPLAY_ORDERS];
u8 display_order_count;
u16 damage_waiting[BATTLERS];
u16 healing_waiting[BATTLERS];
u16 number_sets[NUMBER_SETS][BATTLERS];
u8 number_set_count;
static OrderPoints points_noted;        /* what the next orders have */

static void note_points_of(u8 battler)
{
    points_noted.known = true;
    points_noted.hp[battler] = fighters[battler].hp;
    if (battler < MEMBERS) {
        points_noted.mp[battler] = fighters[battler].mp;
    }
}

/*
 * WHAT IT DOES: Has the orders from here on show everybody's points as they are now.
 */
void BattlePointsNote(void)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        note_points_of(battler);
    }
}

/*
 * @routine C2:57C2 BattleActRecordFill
 * WHAT IT DOES: Fills in who acts on whom in the record of the act to be shown.
 * HOW: The first record of an act has the battler step forward, the later ones have him stay. An act that goes from one
 * side to the other is marked as such in act_aim_rules, and the further blows of a jump look for targets anew. Who
 * bounces or covers is filled in by others and is left as it is.
 */
void BattleActRecordFill(u8 battler)
{
    act_record.kind = ACT_AT_TARGETS;
    act_record.at.by_monster = battler >= MEMBERS;
    act_record.at.not_at_party = members_of(act_targets) == 0;
    act_record.at.hard_blow = false;
    act_record.at.blows_follow = false;
    act_record.at.special_attack = false;
    act_record.at.actor = battler;
    act_record.at.aimed = act_targets;
    act_record.at.hit = act_targets;
    if (act_record.at.by_monster != act_record.at.not_at_party) {
        act_aim_rules |= AIM_RULE_CROSSES;
    }

    act_record.at.actor_stays = !actor_steps_out;
    actor_steps_out = false;
    if (strikes_left != 0 && jump_goes_on) {
        act_record.at.blows_follow = true;
        act_aim_rules |= AIM_RULE_SPARE | AIM_RULE_AFRESH;
    }
}

/*
 * @routine C2:629E BattleOrderAdd
 * @routine C2:629B BattleOrderAddKind
 * @routine C2:62BF BattleOrderAddWord
 * WHAT IT DOES: Puts an order at the end of what the display is to show, with the points as they were last noted.
 */
void BattleOrderAdd(DisplayOrder order)
{
    order.points = points_noted;
    display_orders[display_order_count] = order;
    display_order_count = (u8)((display_order_count + 1) % DISPLAY_ORDERS);
}

/*
 * WHAT IT DOES: Has the display show one order at once. It goes over the first of those that wait. It leaves the points
 * in the windows as they are.
 */
Flow BattleShowOneOrder(DisplayOrder order)
{
    enum { START, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        display_orders[0] = order;
        display_orders[1] = (DisplayOrder){ .kind = SHOW_END };
        step->at = SHOWING;
        /* fall through */
    case SHOWING:
        if (BattleGfxRunDisplayScript() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:6398 BattleOrderFewNumbers
 * @routine C2:63B4 BattleOrderManyNumbers
 * WHAT IT DOES: Orders the numbers in damage_waiting to be shown: up to four one after the other, five and more all at
 * once.
 */
static void order_numbers(void)
{
    enum { MOST_ONE_BY_ONE = 4 };
    int count = 0;

    for (int battler = 0; battler < BATTLERS; battler++) {
        count += damage_waiting[battler] != NO_NUMBER;
    }
    if (count > MOST_ONE_BY_ONE) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_ALL_NUMBERS });
        for (int battler = 0; battler < BATTLERS; battler++) {
            number_sets[number_set_count % NUMBER_SETS][battler] = damage_waiting[battler];
        }
        number_set_count++;
        return;
    }
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        if (damage_waiting[battler] != NO_NUMBER) {
            BattleOrderAdd((DisplayOrder){ .kind = SHOW_NUMBER, .what = (u8)battler,
                                           .amount = damage_waiting[battler] });
        }
    }
}

/* The damage and healing that wait for one battler. True when both are to be shown, the healing after the damage. */
static bool take_points(u8 attacker, u8 battler)
{
    if (damage_waiting[battler] == NO_NUMBER && healing_waiting[battler] == NO_NUMBER) {
        return false;
    }
    targets_missed &= (BattlerSet)~battler_bit(battler);
    BattleApplyDamage(attacker, battler);
    if (battler == golem_shields && damage_waiting[battler] != NO_NUMBER) {
        u16 damage = damage_waiting[battler];

        golem_hit_points = golem_hit_points > damage ? (u16)(golem_hit_points - damage) : 0;
    }
    if (healing_waiting[battler] == NO_NUMBER) {
        return false;
    }
    healing_waiting[battler] |= NUMBER_HEALS;
    if (damage_waiting[battler] != NO_NUMBER) {
        return true;
    }
    damage_waiting[battler] = healing_waiting[battler];
    healing_waiting[battler] = NO_NUMBER;
    return false;
}

/*
 * @routine C2:62EF BattleDamageTakeAndShow
 * WHAT IT DOES: Lets every battler take the damage or healing that waits for him, and orders the numbers to be shown.
 * HOW: The damage that the golem takes for somebody comes off the golem's points too. Healing takes the place of damage
 * that is not there; who has both shows the healing in a second set of numbers, and his points change with that one.
 * Who was missed shows a miss.
 */
void BattleDamageTakeAndShow(u8 attacker)
{
    bool second_set = false;

    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        second_set |= take_points(attacker, (u8)battler);
        if (targets_missed & battler_bit((u8)battler)) {
            damage_waiting[battler] = NUMBER_MISS;
        }
    }
    for (int battler = 0; battler < BATTLERS; battler++) {
        if (healing_waiting[battler] == NO_NUMBER) {
            note_points_of((u8)battler);
        }
    }
    order_numbers();
    BattlePointsNote();

    if (second_set) {
        for (int battler = 0; battler < BATTLERS; battler++) {
            damage_waiting[battler] = healing_waiting[battler];
        }
        order_numbers();
    }
    for (int battler = 0; battler < BATTLERS; battler++) {
        damage_waiting[battler] = NO_NUMBER;
        healing_waiting[battler] = NO_NUMBER;
    }
}

/*
 * @routine C2:63DB BattleActRecordAdd
 * WHAT IT DOES: Puts the act record at the end of those to be shown.
 */
void BattleActRecordAdd(void)
{
    act_records[act_record_count] = act_record;
    act_record_count = (u8)((act_record_count + 1) % ACT_RECORDS);
}

/*
 * @routine C2:6400 BattleActRecordClear
 * WHAT IT DOES: Empties the act record.
 */
void BattleActRecordClear(void)
{
    act_record = (ActRecord){ .kind = ACT_AT_TARGETS };
}

/*
 * @routine C2:642D BattleActOrderShow
 * WHAT IT DOES: The command that has the display play one of the monsters' effects, with the two numbers that go with
 * it.
 */
void BattleActOrderShow(u8 battler)
{
    (void)battler;
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_MONSTER_EFFECT, .what = act_shown_number, .number = act_operands[0],
                                   .detail = act_operands[1] });
}
