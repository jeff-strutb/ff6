/* battle_formation.c: which battle it is, and how the two sides stand to each other. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

BattleRecord battle_record;
FormationMonsters formation_record;
bool party_has_first_blow;
bool party_first_blow_likelier;
bool party_not_surprised;

/* One way for the sides to stand, as BattleRecord has it. */
static u8 way_bit(SidesStand stand)
{
    return (u8)(1u << stand);
}

/* Takes a way out of those allowed, if another is left. */
static u8 without_way(u8 ways, SidesStand stand)
{
    u8 others = ways & (u8)~way_bit(stand);

    return others != 0 ? others : ways;
}

/*
 * @routine C2:2E3A BattleChooseFormation
 * WHAT IT DOES: Draws how the two sides stand, among the ways the battle allows.
 * HOW: A relic keeps the party from being surrounded or taken from behind, and fewer than three members do not stand on
 * both sides of their enemies, each only if there is another way.
 */
void BattleChooseFormation(void)
{
    enum { MEMBERS_FOR_TWO_GROUPS = 3 };
    u8 ways = battle_record.ways;

    if (party_not_surprised) {
        ways = without_way(ways, STAND_PARTY_BETWEEN);
        ways = without_way(ways, STAND_FROM_BEHIND);
    }
    if (members_able_count < MEMBERS_FOR_TWO_GROUPS) {
        ways = without_way(ways, STAND_MONSTERS_BETWEEN);
    }
    sides_stand = (SidesStand)BattlePickByWeights(ways, PICK_SIDES);
}

/*
 * @routine C2:2E9B BattleRollFirstBlow
 * WHAT IT DOES: Draws whether the party gets the first blow. Not when a monster strikes first, nor when the battle
 * forbids it.
 */
static void roll_first_blow(void)
{
    enum { CHANCE_FACING = 32, CHANCE_FROM_THE_SIDES = 56 };        /* of 256 */
    int chance = sides_stand == STAND_FACING ? CHANCE_FACING : CHANCE_FROM_THE_SIDES;

    if (battle_marks.monster_strikes_first || battle_record.plain_start) {
        return;
    }
    if (party_first_blow_likelier) {
        chance *= 2;
    }
    if (BattleRandomByte() < chance) {
        party_has_first_blow = true;
    }
}

/*
 * @routine C2:2E68 BattleApplyFormation
 * @routine C2:2EC1 BattleStandBetweenEnemies
 * @routine C2:2ECE BattleStandTakenFromBehind
 * @routine C2:2EDC BattleMarkBadStart
 * WHAT IT DOES: Carries out what the way the sides stand brings with it, and tells the display each member's row.
 * HOW: Gau comes from the veldt only when the sides stand face to face. A party between its enemies has everybody in
 * the front row; one taken from behind has its rows turned over.
 */
void BattleApplyFormation(void)
{
    if (sides_stand != STAND_FACING) {
        battle_request.flags &= (u8)~BATTLE_GAU_MAY_COME;
    }
    switch (sides_stand) {
    case STAND_FACING:
    case STAND_MONSTERS_BETWEEN:
        roll_first_blow();
        break;
    case STAND_FROM_BEHIND:
        for (int member = 0; member < MEMBERS; member++) {
            fighter_marks[member] ^= MARK_BACK_ROW;
        }
        battle_marks.party_began_badly = true;
        break;
    case STAND_PARTY_BETWEEN:
        for (int member = 0; member < MEMBERS; member++) {
            fighter_marks[member] &= (u16)~MARK_BACK_ROW;
        }
        battle_marks.party_began_badly = true;
        break;
    }
    for (int member = 0; member < MEMBERS; member++) {
        member_looks[member].back_row = (fighter_marks[member] & MARK_BACK_ROW) != 0;
    }
}

/*
 * @routine C2:30E8 BattleLoadFormation
 * WHAT IT DOES: Settles the battle's number and loads its record and its monsters.
 * HOW: Another battle takes the place of some once something has happened in the story. A number may stand for any of
 * the four from there on, by chance.
 */
void BattleLoadFormation(void)
{
    enum { VARIABLE_REPLACEMENTS = 10, ANY_OF_FOUR = 0x8000 };
    u8 happened = script_variables[VARIABLE_REPLACEMENTS];
    u16 battle = battle_request.formation;

    /* One may lead to the next. */
    for (int n = BATTLE_REPLACEMENTS - 1; n >= 0; n--) {
        if ((happened >> n & 1) && battle_replacements[n].battle == battle) {
            battle = battle_replacements[n].instead;
        }
    }
    if (battle & ANY_OF_FOUR) {
        battle = (u16)((battle & ~ANY_OF_FOUR) + BattleRandomByte() % 4);
    }
    battle_request.formation = battle;
    if (first_battle == NO_BATTLE) {
        first_battle = battle;
    }
    battle_record = battle_records[battle];
    formation_record = formation_records[battle];
}

/* Nothing chosen, nobody waiting, nobody hit, for one battler. */
static void clear_battler(u8 battler)
{
    fighter_marks[battler] = 0;
    battler_turn_marks[battler] = (TurnMarks){ .relics_to_answer = true };
    gauge_step[battler] = 0;
    act_wait[battler] = ACT_WAIT_NONE;
    battler_time[battler] = 0;
    last_hit[battler] = (LastHit){ .by = NOBODY };
    attacked_by[battler] = NOBODY;
    suffered_command[battler] = 0;
    marked_target[battler] = NOBODY;
    turn_queue[battler] = NO_ACT;
    counter_queue[battler] = NO_ACT;
    damage_waiting[battler] = NO_NUMBER;
    healing_waiting[battler] = NO_NUMBER;
    turn_script[battler] = (ScriptPlace){ .start = NO_SCRIPT_STEP, .resume_part = NO_SCRIPT_PART };
    answer_script[battler] = turn_script[battler];
}

/*
 * WHAT IT DOES: Puts this part's state as a battle begins with it. What lasts through a chain of battles, Mimic's
 * memory and who is in the air, is cleared only with the first of them.
 */
void BattleScriptClear(bool first_of_chain)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        clear_battler(battler);
    }
    for (int member = 0; member < MEMBERS; member++) {
        run_speed[member] = 0;
    }
    for (int n = 0; n < WAITING_ACTS; n++) {
        waiting_acts[n] = (WaitingAct){ .next = NO_ACT };
    }

    formation_monsters = 0;
    colosseum_match = false;
    hp_kept_monster = NOBODY;
    battle_time = 0;
    party_has_first_blow = false;
    party_first_blow_likelier = false;
    party_not_surprised = false;

    battlers_here = 0;
    battlers_able = 0;
    party_enemies_standing = 0;
    members_able_count = 0;
    foes_able_count = 0;
    battlers_coming = 0;
    party_as_enemies = 0;
    safe_from_damage = 0;
    members_gone = 0;
    members_changed = 0;
    monsters_in_reach = monsters_of(ALL_MONSTERS);

    answer_scripts_left = ALL_BATTLERS;
    fall_answers_given = ALL_BATTLERS;
    fell_just_now = 0;
    party_running = false;
    escape_waits = false;

    turn_battler = NOBODY;
    answer_battler = NOBODY;
    quick_battler = NOBODY;
    turn_goes_on = false;
    enemy_names_stale = false;
    actor_steps_out = false;
    action_to_queue = (CommandChoice){ 0, 0 };
    command_given = (CommandChoice){ 0, 0 };

    act_record_count = 0;
    display_order_count = 0;
    number_set_count = 0;

    if (first_of_chain) {
        battlers_off_ground = 0;
        mimic = (MimicMemory){ .act = { COMMAND_FIGHT, 0 } };
    }
}
