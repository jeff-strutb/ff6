/* monster_setup.c: the monsters of a formation set up for the battle. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"

/* In the tubes, before the party meets the two together in the refuse pit. */
static bool in_tube(u16 monster)
{
    return (battle_request.formation == 645 && monster == 265)
        || (battle_request.formation == 646 && monster == 264);
}

u8 formation_monsters;
bool colosseum_match;
u8 hp_kept_monster;
ScriptPlace turn_script[BATTLERS];
ScriptPlace answer_script[BATTLERS];

/* Notes the kind under whose name a monster is listed: that of the last one there with the same name. */
static void share_name(u8 battler)
{
    u16 name = monster_name_kinds[battlers[battler].monster_number];

    for (int other = BATTLERS - 1; other >= MEMBERS; other--) {
        u16 monster = battlers[other].monster_number;

        if (monster != NO_MONSTER && monster_name_kinds[monster] == name) {
            battlers[battler].name_monster = monster;
            return;
        }
    }
}

/*
 * A monster's points. One battle has a monster that comes back with the hit points it was left with, if any were kept;
 * the scripts' variables hold them.
 */
static void set_points(const MonsterRecord *record, u8 battler)
{
    enum { BATTLE_KEEPS_POINTS = 0x1CF };
    Fighter *fighter = &fighters[battler];

    fighter->mp = record->mp;
    battlers[battler].mp_most = record->mp;
    fighter->hp = BattleJudgmentPoints(record->hp);
    fighter->hp_most = fighter->hp;
    if (first_battle == BATTLE_KEEPS_POINTS) {
        u16 kept = (u16)(script_variables[VARIABLE_KEPT_HP] | script_variables[VARIABLE_KEPT_HP + 1] << 8);

        hp_kept_monster = battler;
        if (kept != 0) {
            fighter->hp = kept;
        }
    }
}

/* What the kind before it in this place was by nature is no part of a new monster. Its states end as well, unless the
   new one goes on with its points. */
static void forget_monster_before(u8 battler)
{
    Fighter *fighter = &fighters[battler];

    fighter->weak = 0;
    fighter->absorbs = 0;
    fighter->immune = 0;
    fighter->halves = 0;
    fighter->fight_relics = 0;
    fighter->open_states = ~(States)0;
    battlers[battler].lasting_states = 0;
    if (!monsters_keep_points) {
        fighter->states = 0;
        fighter->states_to_clear = 0;
        fighter->timers = (FighterTimers){ 0 };
    }
}

/*
 * @routine C2:2C30 BattleLoadMonster
 * @routine C2:2D99 BattleHoldMonsterBack
 * WHAT IT DOES: Sets up one monster: its scripts, name, points, figures, guards and states.
 * HOW: Its stamina is 16 and one more for every 512 hit points, 40 at most. The strength behind its blows is 56 to 63
 * by chance. Its points are left alone when the monsters go on with those of the ones before them.
 */
void BattleLoadMonster(u16 monster, u8 battler)
{
    enum { STAMINA_LEAST = 16, STAMINA_MOST = 40, HP_FOR_STAMINA = 512, STRENGTH_LEAST = 56, STRENGTHS = 8 };
    const MonsterRecord *record = &monster_records[monster];
    Fighter *fighter = &fighters[battler];
    int stamina;

    forget_monster_before(battler);
    battlers[battler].monster_number = monster;
    rage_monster[battler] = monster;
    BattleFindMonsterScripts(monster, battler);
    battler_loot[battler] = (Loot){ .rare = monster_loot[monster].rare_steal,
                                    .common = monster_loot[monster].common_steal };
    share_name(battler);

    fighter->defence = record->defence;
    fighter->magic_defence = record->magic_defence;
    battlers[battler].monster_experience = record->experience;
    battler_money[battler] = record->money;
    if (!monsters_keep_points) {
        set_points(record, battler);
    }
    stamina = STAMINA_LEAST + fighter->hp_most / HP_FOR_STAMINA;
    fighter->stamina = stamina > STAMINA_MOST ? STAMINA_MOST : (u8)stamina;
    weapon_power[battler][0] = record->attack;
    weapon_held[battler][0] = record->weapon;
    fighter->blows_let_through = BattleTurnGuardOver(record->evasion);
    fighter->magic_let_through = BattleTurnGuardOver(record->magic_evasion);
    fighter->hands[0].hit_rate = record->hit_rate;
    fighter->level = record->level;
    battlers[battler].speed = record->speed;
    fighter->magic = BattleHalfAsMuchAgain(record->magic_power);
    battler_act_marks[battler] |= record->act_marks;
    fighter->traits = record->traits;
    BattleLoadMonsterNature(monster, battler);
    if (in_tube(monster)) {
        fighter->hp = fighter->hp_most = 1500;
        if (monster == 265) {
            fighter->immune &= (u8)~0x04;   /* Bolt reaches Ifrit before Kefka knows Ice. */
            fighter->weak |= 0x04;
        }
        weapon_power[battler][0] = 12;
        fighter->level = 10;
        fighter->magic = 8;
        battlers[battler].speed = 26;
    }
    special_attack_picture[battler] = monster_attack_looks[monster];

    if (BattleQueueFirstStrike(battler)) {
        battle_marks.monster_strikes_first = true;
    }
    fighter->strength = (u8)(STRENGTH_LEAST + BattleRandomByte() % STRENGTHS);
    BattleSetDeathAndPoisonGuards(battler);
}

/*
 * @routine C2:2D71 BattleFindMonsterScripts
 * WHAT IT DOES: Finds the scripts that a monster, or a guest who fights by one, goes by. Both are read from their
 * beginning, whoever was in its place before; without a script for being attacked it has none.
 */
void BattleFindMonsterScripts(u16 monster, u8 battler)
{
    const MonsterScript *scripts = &monster_scripts[monster];

    if (in_tube(monster)) {
        scripts = &monster_scripts[MONSTER_KINDS + battle_request.formation - 645];
    }
    turn_script[battler] = (ScriptPlace){ .start = scripts->turn, .resume_part = NO_SCRIPT_PART };
    answer_script[battler] = (ScriptPlace){ .start = scripts->answer, .resume_part = NO_SCRIPT_PART };
}

/*
 * @routine C2:2DA0 BattleQueueFirstStrike
 * WHAT IT DOES: Lets a monster that always strikes first, and is there, act before anyone else.
 */
bool BattleQueueFirstStrike(u8 battler)
{
    if (!(fighters[battler].traits & TRAIT_STRIKES_FIRST) || !(fighter_marks[battler] & MARK_HERE)) {
        return false;
    }
    fighter_marks[battler] |= MARK_WAITS_TO_ACT;
    battlers[battler].gauge %= 0x100;           /* at rest; and the wait before the act as good as over */
    battlers[battler].act_wait_count |= 0xFF00;
    BattleQueueGetReady(battler);
    return true;
}

/*
 * @routine C2:2DC1 BattleLoadMonsterNature
 * WHAT IT DOES: Gives a battler a monster's nature: special attack, guards, elements and states.
 * HOW: The elements, the states that never wear off and the guards are added to what he has. A member who takes on a
 * monster's rage comes through here as well.
 */
void BattleLoadMonsterNature(u16 monster, u8 battler)
{
    const MonsterRecord *record = &monster_records[monster];
    Fighter *fighter = &fighters[battler];

    special_attack[battler] = record->special_attack;
    fighter->weak |= record->weak;
    fighter->absorbs |= record->absorbs;
    fighter->immune |= record->immune;
    fighter->open_states &= ~record->guards;
    fighter->states_to_set = record->states;
    battlers[battler].lasting_states |= record->lasting_states;
    if (record->covers) {
        fighter->fight_relics |= RELIC_COVERS;
    }
    fighter->change_group = record->change_group;
    fighter->change_chance = record->change_chance;
    fighter->nature = record->nature;
}

/*
 * @routine C2:2EE1 BattleLoadFormationMonsters
 * WHAT IT DOES: Sets up the up to six monsters of the formation. In the arena every place that would have a common
 * monster has the rival.
 */
void BattleLoadFormationMonsters(void)
{
    enum { MARKS_OF_CLOCK = 0x00FF, FIRST_GREAT_MONSTER = 0x100 };

    for (int place = 0; place < MONSTERS; place++) {
        u16 *marks = &fighter_marks[MEMBERS + place];

        *marks &= (u16)~MARKS_OF_CLOCK;
        if (formation_record.present >> place & 1) {
            *marks |= MARK_HERE;
        }
    }
    formation_monsters = 0;
    for (int place = MONSTERS - 1; place >= 0; place--) {
        u16 monster = formation_record.monsters[place];

        if (monster == EMPTY_PLACE || (colosseum_match && monster >= FIRST_GREAT_MONSTER)) {
            continue;
        }
        BattleLoadMonster(colosseum_match ? colosseum.rival : monster, (u8)(MEMBERS + place));
        formation_monsters |= (u8)(1u << place);
    }
}
