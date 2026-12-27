/* party_panel.c: what the windows at the foot of the screen show: gauges, points, states and the monsters' names. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_side.h"

u8 run_distance;
u8 enemy_name_count;

/*
 * @routine C2:5C54 BattlePanelGauges
 * WHAT IT DOES: Puts the party's gauges where the display reads them.
 * HOW: The time gauge is shown one point less than it has; one that rests is shown full.
 */
void BattlePanelGauges(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        MemberPanel *panel = &member_panels[member];

        panel->wait_gauge = (u8)(battlers[member].gauge / 256 - 1);
        panel->morph_gauge = battlers[member].morph_left;
        panel->countdown = fighters[member].timers.doom;
    }
}

/* Puts one more monster on the list, under the name it goes by. */
static void list_monster(u16 name)
{
    for (int line = 0; line < ENEMY_LINES; line++) {
        if (enemy_lines[line].monster == NO_MONSTER) {
            enemy_lines[line].monster = name;
            enemy_name_count++;
        }
        if (enemy_lines[line].monster == name) {
            enemy_lines[line].count++;
            return;
        }
    }
}

/*
 * @routine C2:5C73 BattleMonsterListMake
 * WHAT IT DOES: Lists the monsters' names with how many there are of each, and works out how hard it is to run from
 * them.
 * HOW: Counted are the monsters who are there and not down. Each makes the way longer, some three times as much. Nobody
 * can run with monsters on both sides, from some monsters, and while a member fights on their side, but for Sabin at
 * the camp, from whom it takes no time. With the monsters in the middle, or after a first blow, running takes no time.
 */
void BattleMonsterListMake(void)
{
    enum { DISTANCE = 2, DISTANCE_HARD = 6 };

    for (int line = 0; line < ENEMY_LINES; line++) {
        enemy_lines[line] = (EnemyLine){ NO_MONSTER, 0 };
    }
    battle_marks.no_running = sides_stand == STAND_PARTY_BETWEEN && (enemies_on_left & monsters_left)
        && (enemies_on_right & monsters_left);
    battle_marks.no_escape = false;

    run_distance = 0;
    enemy_name_count = 0;
    for (int monster = 0; monster < MONSTERS; monster++) {
        u8 battler = (u8)(MEMBERS + monster);
        const Fighter *fighter = &fighters[battler];

        if (!(fighter_marks[battler] & MARK_HERE) || (monsters_fallen >> monster & 1)
            || !(battlers_in_play & battler_bit(battler))
            || (fighter->states & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE))) {
            continue;
        }
        if (fighter->traits & TRAIT_NO_RUNNING) {
            battle_marks.no_running = true;
            battle_marks.no_escape = true;
        }
        run_distance += fighter->traits & TRAIT_HARDER_TO_RUN_FROM ? DISTANCE_HARD : DISTANCE;
        if (!(fighter->nature & NATURE_NAME_HIDDEN)) {
            list_monster(battlers[battler].name_monster);
        }
    }

    (void)BattleListKefkasFoes(list_monster);
    if (sides_stand == STAND_MONSTERS_BETWEEN || party_has_first_blow) {
        run_distance = 0;
    }
    if (party_enemies_standing != 0 && !BattleRunsFromSabin()) {
        battle_marks.no_running = true;
    }
}

/*
 * WHAT IT DOES: Puts the party's states, and the most points each can have, where the display reads them.
 */
void BattlePanelStates(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        MemberPanel *panel = &member_panels[member];

        panel->hp_most = fighters[member].hp_most;
        panel->mp_most = battlers[member].mp_most;
        panel->states = fighters[member].states;
    }
}

/*
 * @routine C2:5D26 BattlePanelVitals
 * WHAT IT DOES: Puts the party's points and states where the display reads them.
 */
void BattlePanelVitals(void)
{
    BattlePanelStates();
    for (int member = 0; member < MEMBERS; member++) {
        member_panels[member].hp = fighters[member].hp;
        member_panels[member].mp = fighters[member].mp;
    }
    for (int monster = 0; monster < MONSTERS; monster++) {
        monster_hp_shown[monster] = fighters[MEMBERS + monster].hp;
    }
}

/*
 * WHAT IT DOES: Puts one battler's points, as an order has them, where the display reads them.
 */
void BattlePanelPointsOf(const OrderPoints *points, u8 battler)
{
    if (!points->known) {
        return;
    }
    if (battler < MEMBERS) {
        member_panels[battler].hp = points->hp[battler];
        member_panels[battler].mp = points->mp[battler];
    } else {
        monster_hp_shown[battler - MEMBERS] = points->hp[battler];
    }
}

/*
 * WHAT IT DOES: The same for everybody.
 */
void BattlePanelPoints(const OrderPoints *points)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        BattlePanelPointsOf(points, battler);
    }
}
