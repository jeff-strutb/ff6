/* Bringing the monsters of a formation into the battle's tables. */
#include "ff6.h"

enum { FIRST_MONSTER = 8, LAST_FIGHTER = 0x12, MONSTER_RECORD = 32 };

/* The name every monster in the battle shares with its like: the slot of the last one so called. */
static void share_name(u16 monster, u16 slot)
{
    enum { NAME = 8, NAMES_IN_ROM = monster_names };
    u16 name = (u16)(monster * NAME);

    wr16(shared_name_monster + slot, rd16(monster_number_by_slot + slot));
    for (int i = 0; i < NAME; i += 2) {
        wr16(states_held_1 + i, rd16(NAMES_IN_ROM + (u16)(name + i)));
    }
    for (int other = LAST_FIGHTER; other >= FIRST_MONSTER; other -= 2) {
        u16 number = rd16(monster_number_by_slot + other);
        u16 its_name = (u16)(number * NAME);
        int same = 0;

        if (number & 0x8000) {
            continue;
        }
        while (same < NAME) {
            u16 letters = rd16(states_held_1 + same);

            if (letters != rd16(NAMES_IN_ROM + (u16)(its_name + same))) {
                break;
            }
            same += 2;
        }
        if (same == NAME) {
            wr16(shared_name_monster + slot, rd16(monster_number_by_slot + other));
            return;
        }
    }
}

/*
 * @routine C2:2C30 BattleLoadMonster
 * WHAT IT DOES: Sets up one monster: its script, name, points, figures, guards and states.
 * HOW: Most comes from the 32 byte record at CF:0000. Monsters with the same eight letter name are listed
 * under one number, that of the last of them. Points are left alone when $3A46 has its top bit; in battle
 * $1CF the hit points kept in $3EBE, if any, are the monster's. Its stamina is 16 and half the high byte
 * of its hit points, 40 at most. The figure its blows grow with is 56 to 63 at random. If it is one
 * that strikes first, bit 7 of $B1 is set.
 * WAITS: no.
 * Entry: the monster's number, its slot, 8 to $12. Exit: the slot.
 */
u16 BattleLoadMonster(u16 monster, u16 slot)
{
    enum { KEEPS_POINTS = 0x01CF };
    u16 record, stamina;

    wr16(monster_number_by_slot + slot, monster);
    wr16(rage_monster + slot, monster);
    BattleFindMonsterScripts_a16(monster, slot);
    wr16(rare_loot + slot, rd16(monster_loot + (u16)(monster * 4)));
    share_name(monster, slot);

    record = (u16)(monster * MONSTER_RECORD);
    wr16(fighter_defences + slot, rd16(monster_records + 5 + record));
    wr16(battler_experience + slot, rd16(monster_records + 12 + record));
    wr16(battler_money + slot, rd16(monster_records + 14 + record));
    if (!(rd16(aim_exceptions) & 0x8000)) {
        u16 points = rd16(monster_records + 10 + record);

        wr16(fighter_mp + slot, points);
        wr16(fighter_mp_most + slot, points);
        points = rd16(monster_records + 8 + record);
        wr16(fighter_hp + slot, points);
        wr16(fighter_hp_most + slot, points);
        if (rd16(first_battle) == KEEPS_POINTS) {
            wr16(hp_kept_monster, slot);
            points = rd16(script_variables + 14);
            if (points != 0) {
                wr16(fighter_hp + slot, points);
            }
        }
    }
    stamina = rd8(fighter_hp_most + 1 + slot) >> 1;
    wr8(fighter_stamina + slot, (u8)((stamina < 0x19 ? stamina : 0x18) + 0x10));
    wr8(weapon_power + slot, rd8(monster_records + 1 + record));
    wr8(weapon_held + slot, rd8(monster_records + 26 + record));
    wr8(evasion_let_through + slot, BattleTurnGuardOver(rd8(monster_records + 3 + record)));
    wr8(magic_let_through + slot, BattleTurnGuardOver(rd8(monster_records + 4 + record)));
    wr8(weapon_hit_rate + slot, rd8(monster_records + 2 + record));
    wr8(fighter_level + slot, rd8(monster_records + 16 + record));
    wr8(fighter_speed + slot, rd8(monster_records + record));
    /* Magic power half as much again, 255 at most. */
    wr8(fighter_magic + slot, BattleHalfAsMuchAgain(rd8(monster_records + 7 + record)));
    set8(battler_act_marks + slot, rd8(monster_records + 30 + record) & 0x82);
    wr8(monster_traits + slot, rd8(monster_records + 19 + record));
    BattleLoadMonsterNature(record, slot);
    wr8(special_attack_picture + slot, rd8(monster_attack_looks + rd16(rage_monster + slot)));

    slot = LO(slot);
    set8(battle_marks, BattleHoldMonsterBack((u8)slot) ? 0x80 : 0);
    wr8(fighter_strength + slot, (u8)((BattleRandomByte() & 7) + 0x38));
    BattleSetDeathAndPoisonGuards((u8)slot);
    return slot;
}

/* Notes where a monster's two scripts start. */
static void find_scripts(u16 monster, u16 slot)
{
    enum { SCRIPT_END = 0xFF };
    u16 at = rd16(monster_script_offsets + (u16)(monster * 2));
    struct r_a16_x16 step;

    wr16(script_start + slot, at);
    do {
        step = BattleScriptSkipPart(at);
        at = step.x;
    } while (LO(step.a) != SCRIPT_END);
    if (rd8(monster_scripts + at) != SCRIPT_END) {
        wr16(answer_script_start + slot, at);
    }
}

/*
 * @routine C2:2D71 BattleFindMonsterScripts
 * WHAT IT DOES: Finds the scripts a monster, or a guest who fights by one, goes by.
 * HOW: A table of 16-bit offsets at CF:8400 leads to the main script, which goes to $3254. It is stepped
 * through to its end mark $FF; unless the next byte is $FF too, a second script follows, for when the
 * monster is attacked, and goes to $3268.
 * WAITS: no.
 * Entry: the monster's number, the slot. Exit: nothing.
 */
void BattleFindMonsterScripts(u16 monster, u16 slot)
{
    find_scripts(monster, slot);
}

/* The same for a caller with a 16-bit accumulator. */
void BattleFindMonsterScripts_a16(u16 monster, u16 slot)
{
    find_scripts(monster, slot);
}

/*
 * @routine C2:2D99 BattleHoldMonsterBack
 * WHAT IT DOES: The next routine for a caller who has the monster in Y.
 * HOW: Moves it to X and keeps X.
 * WAITS: no.
 * Entry: the fighter. Exit: true when the monster is one that strikes first.
 */
bool BattleHoldMonsterBack(u8 fighter)
{
    return BattleQueueFirstStrike(fighter);
}

/*
 * @routine C2:2DA0 BattleQueueFirstStrike
 * WHAT IT DOES: Lets a monster that always strikes first act before anyone else.
 * HOW: Only for one with bit 1 of $3C80 that is there (bit 0 of $3AA0): its gauge is emptied, its own wait
 * is set to $FF, bit 3 of $3AA0 marks it as waiting for its turn, and it goes into the queue at $3720.
 * WAITS: no.
 * Entry: the fighter. Exit: true when it was queued.
 */
bool BattleQueueFirstStrike(u8 fighter)
{
    u8 marks;

    if (!(rd8(monster_traits + fighter) & 0x02)) {
        return false;
    }
    marks = rd8(fighter_marks + fighter);
    if (!(marks & 0x01)) {
        return false;
    }
    wr8(fighter_marks + fighter, marks | 0x08);
    wr8(fighter_gauge + fighter, 0);
    wr8(turn_wait + fighter, 0xFF);
    BattleQueueGetReady(fighter);
    return true;
}

/*
 * @routine C2:2DC1 BattleLoadMonsterNature
 * WHAT IT DOES: Gives a fighter a monster's nature: special attack, guards, elements and lasting states.
 * HOW: From the monster's record. What it takes in, shrugs off or is weak to is added to what the fighter
 * has, its guarded states are taken out of the open ones, its states go to those still to be laid on.
 * The first bit of the third state byte goes to bit 7 of the fourth, the only one of that byte used
 * besides bit 2. Bit 0 of the record's byte $1E marks two weapons (bit 6 of $3C58). A member who copies a
 * monster's fury comes through here as well.
 * WAITS: no.
 * Entry: the record's offset from CF:0000, the fighter. Exit: nothing.
 */
void BattleLoadMonsterNature(u16 record, u16 fighter)
{
    u16 states;

    wr8(special_attack + fighter, rd8(monster_records + 31 + record));
    set8(elements_doubled + fighter, rd8(monster_records + 25 + record));
    clear8(open_states_2 + fighter, rd8(monster_records + 22 + record));
    /* No monster guards the fourth byte's states: a mask of $FF, read and written back. */
    wr8(open_states_2 + 1 + fighter, rd8(open_states_2 + 1 + fighter));

    wr16(states_set_marked_1 + fighter, rd16(monster_records + 27 + record));
    states = rd16(monster_records + 29 + record);
    wr16(states_set_marked_2 + fighter, (states | (states & 1 ? 0x8000 : 0)) & 0x84FE);
    if (HI(states) & 0x01) {
        set16(fight_relics + fighter, 0x0040);
    }
    set16(lasting_states + fighter, rd16(monster_records + 28 + record));
    clear16(open_states_1 + fighter, rd16(monster_records + 20 + record));
    set16(elements_absorbed + fighter, rd16(monster_records + 23 + record));
    wr16(change_item_kind + fighter, rd16(monster_records + 17 + record));
}

/*
 * @routine C2:2EE1 BattleLoadFormationMonsters
 * WHAT IT DOES: Sets up the up to six monsters of the formation.
 * HOW: The formation record at $3F44 holds one bit each for those there from the start, six low bytes of
 * their numbers, and their ninth bits. $1FF is an empty place. In the arena ($3A97 bit 7) every
 * place whose ninth bit is clear is the rival at $0206. $3A73 gets one bit for each: it is shifted before
 * each place and counted up after each monster.
 * WAITS: no.
 * Entry: the formation's record. Exit: nothing.
 */
void BattleLoadFormationMonsters(void)
{
    u8 present = (u8)(rd8(formation_record + 1) << 2);

    for (int i = 0x0A; i >= 0; i -= 2) {
        wr8(fighter_marks_2 + 7 + i, 0);
        wr8(fighter_marks_2 + 7 + i, present >> 7);
        present = (u8)(present << 1);
    }
    wr8(battle_scratch_1, (u8)(rd8(formation_record + 14) << 2));
    for (int place = 5; place >= 0; place--) {
        u8 ninth_bits, ninth, number;
        bool arena;

        wr8(formation_monsters, (u8)(rd8(formation_monsters) << 1));
        ninth_bits = rd8(battle_scratch_1);
        ninth = ninth_bits >> 7;
        wr8(battle_scratch_1, (u8)(ninth_bits << 1));
        arena = (rd8(colosseum_match) & 0x80) != 0;
        number = rd8(formation_record + 2 + place);
        if (arena) {
            number = rd8(colosseum_rival);
        }
        if ((arena || number == 0xFF) && ninth) {
            continue;
        }
        BattleLoadMonster(W(ninth, number), (u16)(FIRST_MONSTER + place * 2));
        inc8(formation_monsters);
    }
}
