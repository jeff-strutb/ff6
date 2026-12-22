/* A party member's battle figures, worked out from his record and his gear. */
#include "ff6.h"

/* A value held to a highest one. */
static u16 at_most(u16 value, u16 most)
{
    return value > most ? most : value;
}

/*
 * @routine C2:27A8 BattleLoadMemberRecord
 * WHAT IT DOES: Brings a member's points, states and level from his saved record into the battle.
 * HOW: Points now as they are; the most he can have with his gear's bonus, up to 9999 and 999. Someone in
 * $B8, a fighter set by the battle and not by the player, starts with full points and has wounds,
 * stone, clear and zombie ($D2) taken off his record. The states his gear gives and the saved
 * ones go to $3DD4 and $3DE8 as states still to be laid on; bit 0 of $3C6D stands for one kept in bit 7 of
 * the fourth state byte. A member saved in magitek armour also gets $1D and $83 written at $3F20.
 * WAITS: no.
 * Entry: the member. Exit: nothing.
 */
void BattleLoadMemberRecord(u8 member)
{
    enum { MOST_HP = 9999, MOST_MP = 999, MAGITEK = 0x08 };
    u16 record = rd16(member_record + member);
    u16 worn;
    u8 states;

    wr16(fighter_hp + member, rd16(character_hp + record));
    wr16(fighter_mp + member, rd16(character_mp + record));
    wr16(fighter_hp_most + member, at_most(BattleAddGearBonus(rd16(character_hp_most + record)), MOST_HP));
    wr16(fighter_mp_most + member, at_most(BattleAddGearBonus(rd16(character_mp_most + record)), MOST_MP));
    if (rd16(battler_bit + member) & rd16(act_targets)) {
        wr16(fighter_hp + member, rd16(fighter_hp_most + member));
        wr16(fighter_mp + member, rd16(fighter_mp_most + member));
        clear16(character_status + record, 0x00D2);
    }

    worn = rd16(lasting_states + member);
    wr8(states_set_marked_1 + 1 + member, LO(worn));
    if (worn & 0x01) {
        clear8(battler_requests + member, 0x10);
    }
    states = rd8(character_status + record);
    wr8(states_set_marked_1 + member, states);
    if (states & MAGITEK) {
        wr8(mimic_action, 0x1D);
        wr8(mimic_action + 1, 0x83);
    }
    states = rd8(character_status + 1 + record) & 0xC0;
    if (HI(worn) & 0x01) {
        states |= 0x80;
    }
    wr8(states_set_marked_2 + member, HI(worn) & 0xFE);
    wr8(states_set_marked_2 + 1 + member, states);
    wr8(fighter_level + member, rd8(character_level + record));
}

/*
 * @routine C2:283C BattleAddGearBonus
 * WHAT IT DOES: Raises the most hit or magic points by what the gear gives.
 * HOW: The low 14 bits are the points. The top two choose one of four bits of code: nothing, a quarter,
 * a half or an eighth more. $EE holds the points in the meantime.
 * WAITS: no.
 * Entry: the saved word. Exit: the points with the bonus.
 */
u16 BattleAddGearBonus(u16 saved)
{
    u16 points = saved & 0x3FFF;

    wr16(battle_scratch_1, (u16)(saved << 2 | saved >> 15));
    wr16(battle_scratch_1, points);
    /* The last one is the X put by, which the routines only take back: nothing hangs on it. */
    return BattleGearBonusTable((u16)(saved >> 14 << 1), points, 0);
}

/*
 * @routine C2:2850 BattleGearBonusNone
 * WHAT IT DOES: The points as they are.
 * HOW: A bonus of 0 goes down the same three halvings as the others.
 * WAITS: no.
 * Entry: the X that BattleAddGearBonus had put by; the points in $EE. Exit: the points.
 */
u16 BattleGearBonusNone(u16 kept_x)
{
    return BattleGearBonusEighth(0, kept_x);
}

/*
 * @routine C2:2851 BattleGearBonusEighth
 * WHAT IT DOES: The points and an eighth.
 * HOW: Halves the bonus once and goes on to the quarter.
 * WAITS: no.
 * Entry: the points, also in $EE, and the X put by. Exit: the sum.
 */
u16 BattleGearBonusEighth(u16 bonus, u16 kept_x)
{
    return BattleGearBonusQuarter(bonus >> 1, kept_x);
}

/*
 * @routine C2:2852 BattleGearBonusQuarter
 * WHAT IT DOES: The points and a quarter.
 * HOW: Halves the bonus once and goes on to the half.
 * WAITS: no.
 * Entry: the points, also in $EE, and the X put by. Exit: the sum.
 */
u16 BattleGearBonusQuarter(u16 bonus, u16 kept_x)
{
    return BattleGearBonusHalf(bonus >> 1, kept_x);
}

/*
 * @routine C2:2853 BattleGearBonusHalf
 * WHAT IT DOES: The points and a half.
 * HOW: Halves the bonus and adds the points from $EE.
 * WAITS: no.
 * Entry: the points, also in $EE, and the X put by. Exit: the sum.
 */
u16 BattleGearBonusHalf(u16 bonus, u16 kept_x)
{
    (void)kept_x;
    return (u16)((bonus >> 1) + rd16(battle_scratch_1));
}

/*
 * @routine C2:2861 BattleTurnGuardOver
 * WHAT IT DOES: Turns a guard figure into the share of blows it lets through.
 * HOW: 256 less twice the figure, at least 1 and at most 255. A figure of 128 or more counts as 127.5.
 * WAITS: no.
 * Entry: the guard, 0 to 255. Exit: the share, 255 for no guard at all.
 */
u8 BattleTurnGuardOver(u8 guard)
{
    u8 doubled = guard & 0x80 ? 0xFF : (u8)(guard << 1);

    return doubled == 0 ? 0xFF : (u8)(0x100 - doubled);
}

/*
 * @routine C2:286D BattleCopyMemberFigures
 * WHAT IT DOES: Copies a member's worked out figures from $11A0 on to his places in the battle's tables.
 * HOW: Strength is doubled, up to 255, evasion and magic guard are turned over into shares let through.
 * The gear's special bits are spread over $3C44, $3C58, $3C95 and $3BA4, those that hold for the whole
 * party are gathered in $3A6D, and guarded states are turned over into states that can be taken. Without
 * the bit for it, the weapons lose the mark that lets them be held in both hands. Relic $9F puts picture
 * $0A in the member's figure.
 * WAITS: no.
 * Entry: the member; his figures at $11A0 to $11DC. Exit: nothing.
 */
void BattleCopyMemberFigures(u8 member)
{
    u8 row, strength, twice, high, low;
    u16 bits;
    bool over = false;

    if (rd8(worn_items + 3) == 0x9F) {
        wr8(party_display_records + (u8)(member << 4), 0x0A);
    }
    row = member >> 1;
    wr8(two_weapons_allowed + row, rd8(relic_effects_equipment) & 0x10);
    strength = rd8(attack_power);
    twice = add8(strength, rd8(attack_power), &over);
    wr8(fighter_strength + member, over ? 0xFF : twice);
    low = rd8(attack_flags_3);
    wr8(fighter_strength + 1 + member, low);
    wr8(fighter_speed + member, low);
    wr8(fighter_stamina + member, rd8(attack_flags_1));
    wr8(fighter_magic + member, rd8(attack_aim));
    wr8(evasion_let_through + member, BattleTurnGuardOver(rd8(attack_hit_rate)));
    wr8(magic_let_through + member, BattleTurnGuardOver(rd8(attack_states)));
    clear8(relic_effects_equipment, rd8(hands_hold + 1));
    wr8(lasting_states + member, rd8(worn_states));
    wr8(lasting_states + 1 + member, rd8(worn_states_given));
    wr8(run_speed + member, rd8(worn_run_speed));
    wr8(battler_nature + member, (rd8(relic_effects_near_death) & 0x80) | 0x10);

    low = rd8(relic_effects_figures) & 0x7F;
    high = rd8(relic_effects_commands);
    set8(party_relic_bits, high);
    low |= high & 0x80;
    wr16(damage_relics + member, W(rd8(relic_effects_magic), low));
    wr16(weapon_power + member, rd16(hand_attack));
    wr16(weapon_hit_rate + member, rd16(attack_stat));
    wr16(weapon_spell + member, rd16(hand_weapon_spell));
    wr16(weapon_element + member, rd16(attack_strength));
    if (!(rd16(relic_effects_equipment) & 0x0008)) {
        clear16(worn_weapon_effects, 0x4040);
    }
    wr16(weapon_abilities + member, rd16(worn_weapon_effects));
    wr16(fighter_defences + member, rd16(worn_defence));
    wr16(open_states_1 + member, 0xFFFF);
    wr16(open_states_1 + member, (u16)~rd16(worn_states_barred));
    wr16(elements_absorbed + member, rd16(worn_absorbs));
    wr16(elements_doubled + member, rd16(worn_weak));
    wr16(weapon_effect + member, rd16(worn_block_bytes));
    wr16(weapon_held + member, rd16(worn_items));
    wr16(relics_worn + member, rd16(worn_items + 4));
    wr16(block_kinds + member, rd16(worn_block_kinds));
    bits = rd16(relic_effects_equipment);
    wr16(fight_relics + member, bits);
    /* Bit 5 of the gear's bits becomes the top bit of $3A21. */
    low = rd8(member_character_bit + 1 + member);
    wr8(member_character_bit + 1 + member, (u8)(low << 1));
    wr8(member_character_bit + 1 + member, (low & 0x7F) | (u8)((bits & 0x20) << 2));
    BattleSetDeathAndPoisonGuards(member);
}
