/* The four commands of a character's menu: which they are, and which cannot be chosen now. */
#include "ff6.h"

enum {
    FIGHT = 0x00,
    ITEM = 0x01,
    MAGIC = 0x02,
    RAGE = 0x10,
    MIMIC = 0x12,
    MAGITEK = 0x1D,
    NONE = 0xFF,
    GAU = 0x0B
};

/* Whether an imp may not use a command: commands from $80 up are empty places. */
static bool imp_cannot(u8 command)
{
    enum { IMP = 0x20, IMP_CAN = 0x04 };

    if (!(rd8(battle_scratch_1 + 1) & IMP)) {
        return false;
    }
    return !(rd8(command_data + command * 2) & IMP_CAN);
}

/*
 * @routine C2:527D BattleMenuCommandsJudge
 * WHAT IT DOES: Marks which of a character's four commands cannot be chosen at this moment.
 * HOW: The menu entries of three bytes lie where the table at C2:544A says; the flag is the top
 * bit of the second byte, moved in from above. (battle_scratch_1 + 1) collects what the tests ask: $20 the
 * character is an imp, $80 and $02 neither hand holds a weapon for Runic or SwdTech. Empty places
 * and, for an imp, most commands are barred outright; the eight commands at C2:52E9 have a test
 * each (table at C2:52F1). The character's bit at menus_to_refresh asks for the menu to be drawn again.
 * WAITS: no.
 * Entry: the character's slot. Exit: the slot, in Y.
 */
u8 BattleMenuCommandsJudge(u8 slot)
{
    u16 menu_entry;             /* the one being looked at: command, flag, targeting */
    u8 v, who;

    menu_entry = rd16(member_menu_places + slot);
    who = rd8(battler_bit + slot);
    set8(menus_to_refresh, who);
    v = rd8(fighter_states_1 + slot) & 0x20;
    wr8(battle_scratch_1 + 1, v);
    v = rd8(weapon_abilities + slot);
    v |= rd8(weapon_abilities + 1 + slot);
    set8(battle_scratch_1 + 1, (u8)~v & 0x82);
    wr8(battle_scratch_1, 4);
    do {
        u8 command = rd8(battle_work_ram + menu_entry), flag;
        bool barred;

        if (command & 0x80) {
            barred = true;
        } else if (imp_cannot(command)) {
            barred = true;
        } else {
            int test = 7;

            while (test >= 0 && command != rd8(menu_test_commands + test)) {
                test--;
            }
            barred = false;
            if (test >= 0) {
                barred = BattleMenuTestTable((u16)(test * 2), slot, false, menu_entry);
            }
        }
        flag = rd8(battle_work_ram + 1 + menu_entry);
        wr8(battle_work_ram + 1 + menu_entry, flag >> 1 | (barred ? 0x80 : 0));
        menu_entry = (u16)(menu_entry + 3);
    } while (dec8(battle_scratch_1) != 0);
    return slot;
}

/*
 * @routine C2:5301 BattleMenuTestFight
 * WHAT IT DOES: Fight and Capture can always be chosen; with the relic for four attacks they are
 * aimed another way.
 * HOW: Bit 0 of fight_relics stands for the relic. The third byte of the menu entry, whose
 * address the caller has on the stack, becomes $4E: a side at random, no choice.
 * WAITS: no.
 * Entry: the character's slot; the menu entry, on the caller's stack. Exit: always false, not
 * barred.
 */
bool BattleMenuTestFight(u16 slot, u16 menu_entry)
{
    enum { FOUR_ATTACKS = 0x01, ANYBODY = 0x4E };

    if (rd8(fight_relics + slot) & FOUR_ATTACKS) {
        wr8(battle_work_ram + 2 + menu_entry, ANYBODY);
    }
    return false;
}

/*
 * @routine C2:5314 BattleMenuTestVoice
 * WHAT IT DOES: Magic, X-Magic and Lore are barred to somebody mute.
 * HOW: Bit $08 of the second byte of statuses.
 * WAITS: no.
 * Entry: the character's slot; the answer when he is not mute. Exit: whether it is barred.
 */
bool BattleMenuTestVoice(u16 slot, bool barred)
{
    if (rd8(fighter_states_1 + 1 + slot) & 0x08) {
        return true;
    }
    return barred;
}

/*
 * @routine C2:531D BattleMenuTestSwdTech
 * WHAT IT DOES: SwdTech is barred without a weapon for it.
 * HOW: Bit 1 of (battle_scratch_1 + 1).
 * WAITS: no.
 * Entry: nothing. Exit: whether it is barred.
 */
bool BattleMenuTestSwdTech(void)
{
    return (rd8(battle_scratch_1 + 1) & 0x02) != 0;
}

/*
 * @routine C2:5322 BattleMenuTestRunic
 * WHAT IT DOES: Runic is barred without a weapon for it.
 * HOW: Bit 7 of (battle_scratch_1 + 1).
 * WAITS: no.
 * Entry: nothing. Exit: whether it is barred.
 */
bool BattleMenuTestRunic(void)
{
    return (rd8(battle_scratch_1 + 1) & 0x80) != 0;
}

/*
 * @routine C2:5326 BattleMenuTestMorph
 * WHAT IT DOES: Morph is barred while there is too little of its time saved up.
 * HOW: It takes 16 or more at morph_time.
 * WAITS: no.
 * Entry: nothing. Exit: whether it is barred.
 */
bool BattleMenuTestMorph(void)
{
    return rd8(morph_time) <= 0x0F;
}

/* What becomes of a command in Magitek armor or in the tower where only magic counts. */
static void change_command(int place, u8 who)
{
    u8 command = rd8(DP(states_to_set_1, place));

    if (command == ITEM || command == MIMIC) {
        return;
    }
    if (who == GAU && command == RAGE) {
        command = FIGHT;
    }
    if (command == FIGHT) {
        command = MAGITEK;
    } else if (command != MAGIC) {
        command = NONE;
    }
    wr8(DP(states_to_set_1, place), command);

    if (!(rd8(script_variables + 11) & 0x01)) {
        return;
    }
    command = rd8(DP(states_to_set_1, place));
    if (command == MAGIC) {
        command = NONE;
    } else if (command == MAGITEK) {
        command = MAGIC;
    }
    wr8(DP(states_to_set_1, place), command);
}

/*
 * @routine C2:532C BattleMenuCommandsSetUp
 * WHAT IT DOES: Makes a character's battle menu from the four commands in the saved game.
 * HOW: In Magitek armor Fight (and Gau's Rage) becomes MagiTek, Magic, Item and Mimic stay, the
 * rest goes. Where bit 0 of (script_variables + 11) rules that only magic counts, Fight becomes Magic and Magic
 * goes. Then relics turn five commands into their better forms (C2:5452 into C2:5457, a bit of
 * relic_effects_commands each from $04 for the last). Six commands have a test of their own (C2:5468, table
 * at C2:545C) that may strike them out. Each entry goes out through the work RAM port to the
 * place that the table at C2:544A gives: the command twice and how it is aimed, 0 for an empty
 * place. A character left without Magic and Lore has no magic points.
 * WAITS: no.
 * Entry: the character's slot. Exit: nothing.
 */
void BattleMenuCommandsSetUp(u8 slot)
{
    enum { IN_ARMOR = 0x08, ONLY_MAGIC = 0x01 };
    u16 record, statuses;
    u8 uses_points;
    int i, place;

    record = rd16(member_record + slot);
    wr16(WMADDL, rd16(member_menu_places + slot));
    wr16(states_to_set_1, rd16(character_commands + record));
    wr16(states_to_set_2, rd16(character_commands + 2 + record));
    statuses = rd16(character_status + record);
    if ((statuses & IN_ARMOR) || (rd8(script_variables + 11) & ONLY_MAGIC)) {
        u8 who = rd8(battler_character + slot);

        for (i = 3; i >= 0; i--) {
            change_command(i, who);
        }
    }

    wr8(states_held_1, 0);
    wr8(WMADDH, 0);
    for (place = 0; place < 4; place++) {
        u8 command = rd8(states_to_set_1 + place), aim;

        wr8(battle_scratch_1, 0x04);
        for (i = 4; i >= 0; i--) {
            u8 bit;

            if (rd8(relic_commands + i) == command) {
                u8 relics = rd8(relic_effects_commands);

                if (relics & rd8(battle_scratch_1)) {
                    command = rd8(relic_commands_become + i);
                }
            }
            bit = rd8(battle_scratch_1);
            wr8(battle_scratch_1, (u8)(bit << 1));
        }
        for (i = 5; i >= 0; i--) {
            if (command == rd8(menu_keep_commands + i)) {
                command = BattleMenuKeepTable((u16)(i * 2), command, slot);
                break;
            }
        }
        wr8(WMDATA, command);
        wr8(WMDATA, command);
        aim = 0;
        if (!(command & 0x80)) {
            aim = rd8(command_data + 1 + command * 2);
        }
        wr8(WMDATA, aim);
    }

    uses_points = rd8(states_held_1);
    wr8(states_held_1, uses_points >> 1);
    if (uses_points & 0x01) {
        return;
    }
    wr16(fighter_mp + slot, 0);
    wr16(fighter_mp_most + slot, 0);
}

/*
 * @routine C2:540B BattleMenuKeepMorph
 * WHAT IT DOES: Whether Morph is in the menu: not before it is learnt, and not while the
 * character is to stay morphed.
 * HOW: Bit $04 of (script_variables + 12) says it is learnt. Bit $04 of (script_variables + 11) says that the morph is to last:
 * the character is morphed from the start, his time is filled up, and the command goes.
 * WAITS: no.
 * Entry: the command and the character's slot, both on the caller's stack. Exit: the command,
 * or $FF when it is struck out.
 */
u8 BattleMenuKeepMorph(u8 command, u8 slot)
{
    u8 flags;

    if (!(rd8(script_variables + 12) & 0x04)) {
        return BattleMenuStrike();
    }
    if (!(rd8(script_variables + 11) & 0x04)) {
        BattleMenuKeep();
        return command;
    }
    flags = rd8(states_set_marked_2 + 1 + slot);
    wr8(states_set_marked_2 + 1 + slot, flags | 0x08);
    wr8(morph_time, 0xFF);
    return BattleMenuStrike();
}

/*
 * @routine C2:5429 BattleMenuKeepMagic
 * WHAT IT DOES: Magic and X-Magic are in the menu if the character knows a spell or carries an
 * esper; then he has magic points as well.
 * HOW: states_to_clear_2 is how many spells he knows, (states_to_clear_2 + 1) his esper with $FF for none.
 * WAITS: no.
 * Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out;
 * states_held_1 marked if it stays.
 */
u8 BattleMenuKeepMagic(u8 command)
{
    if (rd8(states_to_clear_2) != 0) {
        BattleMenuUsesPoints();
        return command;
    }
    if (rd8(states_to_clear_2 + 1) != NONE) {
        BattleMenuUsesPoints();
        return command;
    }
    return BattleMenuStrikeIf(true, command);
}

/*
 * @routine C2:5432 BattleMenuStrikeIf
 * WHAT IT DOES: Strikes the command out if there is nothing behind it.
 * HOW: By the zero flag of the test before it.
 * WAITS: no.
 * Entry: whether there is nothing; the command, on the caller's stack. Exit: the command, or
 * $FF when it is struck out.
 */
u8 BattleMenuStrikeIf(bool nothing, u8 command)
{
    if (!nothing) {
        BattleMenuKeep();
        return command;
    }
    return BattleMenuStrike();
}

/*
 * @routine C2:5434 BattleMenuStrike
 * WHAT IT DOES: Strikes the command being judged out of the menu.
 * HOW: Its byte on the caller's stack becomes $FF.
 * WAITS: no.
 * Entry: nothing. Exit: $FF, the command struck out.
 */
u8 BattleMenuStrike(void)
{
    BattleMenuKeep();
    return NONE;
}

/*
 * @routine C2:5438 BattleMenuKeep
 * WHAT IT DOES: Leaves the command as it is.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMenuKeep(void)
{
}

/*
 * @routine C2:5439 BattleMenuKeepDance
 * WHAT IT DOES: Dance is in the menu once a dance is known.
 * HOW: The bits of the known dances at dances_known.
 * WAITS: no.
 * Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out.
 */
u8 BattleMenuKeepDance(u8 command)
{
    return BattleMenuStrikeIf(rd8(dances_known) == 0, command);
}

/*
 * @routine C2:543E BattleMenuKeepLeap
 * WHAT IT DOES: Leap is in the menu only on the Veldt.
 * HOW: Bit $02 of the battle's flags at battle_request_flags.
 * WAITS: no.
 * Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out.
 */
u8 BattleMenuKeepLeap(u8 command)
{
    return BattleMenuStrikeIf((rd8(battle_request_flags) & 0x02) == 0, command);
}

/*
 * @routine C2:5445 BattleMenuUsesPoints
 * WHAT IT DOES: Notes that the character has a command that takes magic points. Lore comes here
 * directly.
 * HOW: Bit 0 of states_held_1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMenuUsesPoints(void)
{
    set8(states_held_1, 0x01);
}
