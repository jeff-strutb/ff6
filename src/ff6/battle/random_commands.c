/* Commands and attacks taken at random for a battler who does not obey: Rage, Dance, confusion, the arena. */
#include "ff6.h"

enum {
    NOTHING = 0xFF,         /* no command, no list entry */
    COMMAND_ROWS = 10,      /* bytes of $F6 to $FF: four commands and Fight, each with an attack */
    ATTACK_SPECIAL = 0xEE   /* what a berserk monster does */
};

/* Whether a command's bit is set in one of the 32-bit sets at C2:04D0 and C2:04D4. */
static bool command_in_set(u8 command, u32 set)
{
    struct r_a8_x8 r = BattleBitInTable(command, false);
    return (r.a & rd8(set + r.x)) != 0;
}

/*
 * @routine C2:0420 BattleCommandAtRandom
 * WHAT IT DOES: Draws a command for a member who acts by himself, from his own four and Fight, with
 * an attack to go with it.
 * HOW: The commands come from his menu at $202E and go with their attacks to $F6. A command stays
 * if it is in the set at C2:04D0 and, unless he is confused, charmed or in the arena (bit 7 of
 * $F4, which being berserk clears), also in the set at C2:04D4. The pairs at C2:04D8 say which
 * commands need an attack drawn, and the two jump tables draw it. The command lies on the stack
 * meanwhile, where a drawing routine that finds nothing to draw strikes it out with $FF; it also
 * counts $F5 down then. $F5 is how many are left, and one of them is drawn.
 * WAITS: no.
 * Entry: X the battler. Exit: A the command, and over it the attack; Y what is left of the count.
 */
struct r_a16_y8 BattleCommandAtRandom(u8 x)
{
    u8 value, menu, left;
    u8 who = x;

    menu = LO(BattleMultiplyBytes(W(x, 6)));
    wr8(states_to_set_2, 0);
    wr8(states_to_set_2 + 1, 0);
    wr8(states_to_clear_2, rd8(member_commands + menu));
    wr8(states_held_1, rd8(member_commands + 3 + menu));
    wr8(states_held_2, rd8(member_commands + 6 + menu));
    wr8(states_to_set_1, rd8(member_commands + 9 + menu));
    wr8(states_to_clear_1 + 1, 5);

    value = rd8(fighter_states_1 + 1 + x);
    wr8(states_to_clear_1, (u8)(value << 2));
    if (value & 0x10) {
        wr8(states_to_clear_1, 0);
    } else {
        value = rd8(charmed_by + x) ^ 0x80;
        set8(states_to_clear_1, value);
        value = rd8(colosseum_match);
        set8(states_to_clear_1, value);
    }

    for (int row = 6; row >= 0; row -= 2) {
        u8 command = rd8(DP(states_to_clear_2, row));
        u8 attack = 0;
        bool usable = false;

        if (!(command & 0x80) && command_in_set(command, commands_at_random)) {
            usable = (rd8(states_to_clear_1) & 0x80) || command_in_set(command, commands_when_berserk);
        }
        if (!usable) {
            command = NOTHING;
            dec8(states_to_clear_1 + 1);
        }
        for (int kind = 8; kind >= 0; kind -= 2) {
            bool first = command == rd8(commands_with_attacks + (u32)kind);
            if (first || command == rd8(commands_with_attacks + 1 + (u32)kind)) {
                struct r_a8_y8_stack3 r = first ? BattleRandomAttackFirstTable((u16)kind, who, true, command)
                                                 : BattleRandomAttackSecondTable((u16)kind, who, true, command);
                attack = r.a;
                who = r.y;
                command = r.stack3;
                break;
            }
        }
        wr8(DP(states_to_clear_2, row), command);
        wr8(DP(states_to_clear_2 + 1, row), attack);
    }

    left = LO(BattleRandomBelow(rd8(states_to_clear_1 + 1)));
    for (int row = COMMAND_ROWS - 2; row >= 0; row -= 2) {
        u8 command = rd8(DP(states_to_clear_2, row));
        if (command & 0x80) {
            continue;
        }
        left--;
        if (left & 0x80) {
            u8 attack = rd8(DP(states_to_clear_2 + 1, row));
            return (struct r_a16_y8){ W(attack, command), left };
        }
    }
    return (struct r_a16_y8){ 0, left };
}

/*
 * @routine C2:04F6 BattleLoreAtRandom
 * WHAT IT DOES: Draws one of the lores a member knows.
 * HOW: The lores follow the spells in his spell list, $D8 bytes on. A mute member (flag 8 of
 * $3EE5) or one who knows none has the command struck out. Lore numbers begin at $8B.
 * WAITS: no.
 * Entry: Y the battler; stack3 the command being looked at. Exit: A the attack; the command, or $FF
 * when it is struck out.
 */
struct r_a8_stack3 BattleLoreAtRandom(u8 y, u8 stack3)
{
    u8 known;
    u8 lore;

    if (rd8(fighter_states_1 + 1 + y) & 0x08) {
        return BattleCommandStrikeOut();
    }
    known = rd8(lores_known_count);
    if (known == 0) {
        return BattleCommandStrikeOut();
    }
    wr16(battle_scratch_1, (u16)(rd16(member_spell_list + y) + 0x00D8));
    lore = BattleSpellListPick(W(known, 0x60)).a;
    return (struct r_a8_stack3){ (u8)(lore + 0x8B), stack3 };
}

/*
 * @routine C2:051A BattleSpellAtRandom
 * WHAT IT DOES: Draws one of the spells a member knows.
 * HOW: Looks through his spell list of $D8 bytes. A mute member or one who knows none has the command
 * struck out.
 * WAITS: no.
 * Entry: Y the battler; stack3 the command being looked at; the carry only carried through. Exit: A
 * the spell; the carry as the search leaves it, or the caller's; the command, or $FF when it is
 * struck out.
 */
struct r_a8_c_stack3 BattleSpellAtRandom(u8 y, bool c, u8 stack3)
{
    u8 known = 0;
    struct r_a8_c spell;

    if (!(rd8(fighter_states_1 + 1 + y) & 0x08)) {
        known = rd8(member_spells_known + y);
    }
    if (known == 0) {
        struct r_a8_stack3 none = BattleCommandStrikeOut();
        return (struct r_a8_c_stack3){ none.a, c, none.stack3 };
    }
    wr16(battle_scratch_1, rd16(member_spell_list + y));
    spell = BattleSpellListPick(W(known, 0xD8));
    return (struct r_a8_c_stack3){ spell.a, spell.c, stack3 };
}

/*
 * @routine C2:0534 BattleSpellListPick
 * WHAT IT DOES: Finds the entry of a spell list that a drawn number stands for.
 * HOW: Goes from the list's end towards its start, four bytes an entry, and counts only entries that
 * are not $FF. The entry at offset 0 (the esper, before the spells) is not looked at.
 * WAITS: no.
 * Entry: A's high byte how many entries are filled, its low byte the list's length; $EE where the
 * list lies in bank $7E. Exit: A the number found, or 0 when the list held fewer; the carry set
 * when the last entry looked at was $FF.
 */
struct r_a8_c BattleSpellListPick(u16 a)
{
    u8 offset = LO(a);
    u8 count = LO(BattleRandomBelow(HI(a)));
    u8 number;

    do {
        number = rd8(AT(0x7E, rd16(battle_scratch_1)) + offset);
        if (number != NOTHING) {
            count--;
            if (count & 0x80) {
                return (struct r_a8_c){ number, false };
            }
        }
        offset -= 4;
    } while (offset != 0);
    return (struct r_a8_c){ 0, number == NOTHING };
}

/*
 * @routine C2:054F BattleCommandStrikeOut
 * WHAT IT DOES: Takes the command being looked at out of the drawing.
 * HOW: Counts $F5 down and writes $FF over the command, which lies on the stack of the routine that
 * draws the commands.
 * WAITS: no.
 * Entry: nothing. Exit: A 0, and $FF for the command on the stack.
 */
struct r_a8_stack3 BattleCommandStrikeOut(void)
{
    dec8(states_to_clear_1 + 1);
    return (struct r_a8_stack3){ 0, NOTHING };
}

/*
 * @routine C2:0557 BattleMorphAtRandom
 * WHAT IT DOES: Lets Morph be drawn only with more than 15 of its supply left.
 * HOW: One compare with $1CF6.
 * WAITS: no.
 * Entry: stack3 the command being looked at. Exit: A 0; the command, or $FF when it is struck out.
 */
struct r_a8_stack3 BattleMorphAtRandom(u8 stack3)
{
    if (rd8(morph_time) <= 0x0F) {
        return BattleCommandStrikeOut();
    }
    return (struct r_a8_stack3){ 0, stack3 };
}

/*
 * @routine C2:0560 BattleSwordTechAtRandom
 * WHAT IT DOES: Draws one of the sword techniques a member knows.
 * HOW: One of his hands must hold a weapon with flag 2 at $3BA4; without one the command is struck
 * out. $2020 is the number of the last one known, and their attacks begin at $55.
 * WAITS: no.
 * Entry: Y the battler; stack3 the command being looked at. Exit: A the attack; the command, or $FF
 * when it is struck out.
 */
struct r_a8_stack3 BattleSwordTechAtRandom(u8 y, u8 stack3)
{
    u8 hands = rd8(weapon_abilities + y);
    u8 known;

    hands |= rd8(weapon_abilities + 1 + y);
    if (!(hands & 0x02)) {
        return BattleCommandStrikeOut();
    }
    known = (u8)(rd8(swordtechs_beyond_first) + 1);
    return (struct r_a8_stack3){ (u8)(LO(BattleRandomBelow(known)) + 0x55), stack3 };
}

/*
 * @routine C2:0575 BattleBlitzAtRandom
 * WHAT IT DOES: Draws one of the blitzes that are known.
 * HOW: One bit at random of the set at $1D28; its number plus $5D is the attack.
 * WAITS: no.
 * Entry: nothing. Exit: A the attack.
 */
u8 BattleBlitzAtRandom(void)
{
    u16 bit = BattlePickOneBit(rd8(blitzes_known));
    u8 number = BattleHighestBit(LO(bit));
    return (u8)(number + 0x5D);
}

/*
 * @routine C2:0584 BattleBeamAtRandom
 * WHAT IT DOES: Draws one of the first three beams of Magitek armour.
 * HOW: A number from 0 to 2 plus $83.
 * WAITS: no.
 * Entry: nothing. Exit: A the attack; the carry of the sum, clear.
 */
struct r_a8_c BattleBeamAtRandom(void)
{
    u8 drawn = LO(BattleRandomBelow(3));
    bool carry = false;
    u8 beam = add8(drawn, 0x83, &carry);

    return (struct r_a8_c){ beam, carry };
}

/*
 * @routine C2:058D BattleToolAtRandom
 * WHAT IT DOES: Draws one of the tools the party has.
 * HOW: One bit at random of the set at $3A9B; its number plus $A3 is the tool's item number.
 * WAITS: no.
 * Entry: nothing. Exit: A the tool.
 */
u8 BattleToolAtRandom(void)
{
    u16 bit = BattlePickOneBit(rd8(tools_owned));
    u8 number = BattleHighestBit(LO(bit));
    return (u8)(number + 0xA3);
}

/*
 * @routine C2:059C BattleDanceStepAtRandom
 * WHAT IT DOES: Draws the next step of a member's dance, and first the dance if none is chosen.
 * HOW: The dance is one bit at random of the set at $1D4C and is kept at $32E1. Each dance has four
 * steps at CF:FE80. The random number is held against the three limits at C2:05CE, 16, 48 and 144,
 * so the steps come up 7, 6, 2 and 1 times in 16.
 * WAITS: no.
 * Entry: Y the battler. Exit: A the step's attack; the carry of the last compare, set when the
 * random number reached the first limit.
 */
struct r_a8_c BattleDanceStepAtRandom(u8 y)
{
    u8 dance = rd8(dance_chosen + y);
    u8 roll;
    bool above = false;

    if (dance == NOTHING) {
        u16 bit = BattlePickOneBit(rd8(dances_known));
        dance = BattleHighestBit(LO(bit));
        wr8(dance_chosen + y, dance);
    }
    wr8(battle_scratch_1, (u8)(dance << 2));
    roll = BattleRandomByte();
    for (int limit = 2; limit >= 0; limit--) {
        above = roll >= rd8(dance_step_limits + (u32)limit);
        if (!above) {
            inc8(battle_scratch_1);
        }
    }
    return (struct r_a8_c){ rd8(dance_steps + rd8(battle_scratch_1)), above };
}

/*
 * @routine C2:05D1 BattleRageAttackAtRandom
 * WHAT IT DOES: Draws one of the two attacks of a member's rage, and first the rage if none is chosen.
 * HOW: The rage is a monster's number at $33A8. With none ($FF) a place in the list at $257E is drawn,
 * out of the $3A9A that are known, and the list is counted through to it; if the list ends too
 * soon the number stays 0, though the attack is then looked up as that of number $FF (or of the
 * last entry looked at). CF:4600 has two attacks for each monster, an even chance each.
 * WAITS: no.
 * Entry: Y the battler. Exit: A the attack.
 */
u8 BattleRageAttackAtRandom(u8 y)
{
    u8 monster;
    u16 index, picked = 0;

    wr8(rage_monster + 1 + y, 0);
    monster = rd8(rage_monster + y);
    if (monster == NOTHING) {
        u8 known, place = 0;
        wr8(rage_monster + y, 0);
        known = rd8(rage_count);
        picked = BattleRandomBelow(known);
        wr8(battle_scratch_1, (u8)(LO(picked) + 1));
        do {
            monster = rd8(rage_list + place);
            if (monster == NOTHING) {
                break;
            }
            if (dec8(battle_scratch_1) == 0) {
                wr8(rage_monster + y, monster);
                break;
            }
            place++;
        } while (place != 0);
    }
    index = (u16)(W(HI(picked), monster) << 1);
    index |= BattleTossCoin();
    return rd8(rage_attacks + index);
}

/*
 * @routine C2:0610 BattleRageTakeMonster
 * WHAT IT DOES: Gives a member in a rage what the monster has: its special attack, its look when it
 * attacks, and its strengths and weaknesses.
 * HOW: The special attack's picture is at CF:37C0, one byte for each of 256 monsters. The monster's
 * record of 32 bytes gives the weapon it strikes with, for both hands; the called routine adds the
 * rest.
 * WAITS: no.
 * Entry: Y the battler. Exit: nothing.
 */
void BattleRageTakeMonster(u8 y)
{
    u8 monster = rd8(rage_monster + y);
    u16 record;
    u8 weapon;

    wr8(special_attack_picture + y, rd8(monster_attack_looks + monster));
    record = BattleMultiplyBytes(W(monster, 0x20));
    weapon = rd8(monster_records + 26 + record);
    wr8(weapon_held + y, weapon);
    wr8(weapon_held + 1 + y, weapon);
    BattleLoadMonsterNature(record, y);
}

/*
 * @routine C2:0634 BattleMonsterActAtRandom
 * WHAT IT DOES: Queues an attack at random for a monster that is confused, berserk or charmed, or that
 * fights in the arena.
 * HOW: Four attacks for each monster are at CF:3D00. One place of the four is drawn; from there down,
 * and then again and again from the last, the first that is not $FF is taken. If all are $FF the
 * original looks 256 times over and then gives $FF. A berserk monster (flag $10 of $3EE5) uses its
 * special attack $EE instead.
 * WAITS: no.
 * Entry: X the battler. Exit: A as the queueing leaves it.
 */
u16 BattleMonsterActAtRandom(u8 x)
{
    u16 record = (u16)(rd16(monster_number_by_slot + x) << 2);
    u8 place, attack;

    wr16(battle_scratch_2, rd16(control_attacks + record));
    wr16(battle_scratch_3, rd16(control_attacks + 2 + record));
    wr8(battle_scratch_1, 0);
    place = BattleRandomByte() & 0x03;
    for (;;) {
        attack = rd8(DP(battle_scratch_2, place));
        if (attack != NOTHING) {
            break;
        }
        if (place != 0) {
            place--;
        } else if (inc8(battle_scratch_1) == 0) {
            break;
        } else {
            place = 3;
        }
    }
    if (rd8(fighter_states_1 + 1 + x) & 0x10) {
        attack = ATTACK_SPECIAL;
    }
    BattleActionWaitAndTargets(BattleCommandOfAttack(attack).a, x);
    return BattleActTurn(x);
}
