/* The start of a battle: work RAM, the people in it, their gauges and the first message. */
#include "ff6.h"

/* The ten fighters stand two bytes apart in every table: 0 to 6 the party, 8 to $12 the monsters. */
enum { LAST_MEMBER = 6, FIRST_MONSTER = 8, LAST_FIGHTER = 0x12 };

/* The message a battle opens with, by how the two sides stand; 0 for none. */
static u8 opening_message(void)
{
    enum { FIRST_BLOW = 0x22, FROM_BEHIND = 0x23, FROM_THE_SIDES = 0x24, FROM_BOTH_ENDS = 0x25 };
    u8 formation;

    if (rd8(battle_song_options) & 0x04) {
        return 0;
    }
    formation = rd8(sides_stand);
    if (formation == 1) {
        return FROM_BEHIND;
    }
    if (formation == 2) {
        return FROM_BOTH_ENDS;
    }
    if (rd8(battle_start_marks) & 0x40) {
        return FIRST_BLOW;
    }
    return formation == 3 ? FROM_THE_SIDES : 0;
}

/*
 * @routine C2:23ED BattleOpen
 * WHAT IT DOES: Sets everything up for a battle: clears the battle's work RAM, picks the formation, brings
 * in the party and the monsters, fills the first gauges and queues the opening message.
 * HOW: $3A20 to $3ED3 become 0, $2000 to $341F become $FF. The table of one bit per fighter and the four
 * pointers to the members' menu data are copied from ROM to $3018. The random counter $BE starts at four
 * times the play clock's frame count. The battle speed option n gives $3A90 = 255 - 24 * n. The last
 * battle, $1D7, clears $3EE0, so that its later tiers know the line up order. A member whose bit is in
 * $3F2C starts with an empty gauge and command $16 queued. When $3EE1 is not $FF it goes to the display
 * program as message $12, and that program is asked for service 4 instead of 0.
 * WAITS: no; the display program it calls may.
 * Entry: the battle's number in $11E0. Exit: what filling the display's gauges left in Y.
 */
u8 BattleOpen(void)
{
    enum { LAST_BATTLE = 0x01D7, MASKS_AND_POINTERS = 28 };
    u8 checked, options, message, left, script, service = 0;

    for (int i = 0x258; i >= 0; i -= 2) {
        wr16(member_character_bit + i, 0);
        wr16(lasting_states + 14 + i, 0);
    }
    for (int i = 0xA0E; i >= 0; i -= 2) {
        wr16(formation_layout + i, 0xFFFF);
        wr16(battle_items + 906 + i, 0xFFFF);
    }
    wr16(monsters_not_drawn, 0);
    wr16(battlers_going, 0);
    wr16(battlers_coming, 0);
    wr16(battlers_turned_round, 0);
    wr16(battle_start_marks, 0);
    wr16(act_switches, 0);
    move_up(battler_bit, VER(0xC22602u, 0xC225FDu), MASKS_AND_POINTERS);
    if (rd16(battle_number) == LAST_BATTLE) {
        wr8(not_last_battle, 0);
    }
    for (int i = 0x13; i >= 0; i--) {
        wr8(script_variables + 4 + i, rd8(battle_flags + i));
    }
    wr8(battle_random_place, (u8)(rd8(play_time_frames) << 2));
    BattleLoadFormation();
    BattleLineUpParty();
    clear8(script_variables + 11, 0x80);
    clear8(script_variables + 12, 0x91);
    for (int fighter = LAST_FIGHTER; fighter >= 0; fighter -= 2) {
        wr8(battler_clock_step + fighter, BattleRandomByte());
        wr8(battler_requests + fighter, fighter == rd8(morphed_battler) ? 0xBE : 0xBC);
    }
    BattleLoadParty();

    options = rd8(config_battle);
    if (!(options & 0x80)) {
        wr8(command_menu_short, 0);
    }
    if (options & 0x08) {
        inc8(clock_stops_for_menu);
    }
    options = (u8)((options & 7) << 3);
    wr8(battle_scratch_1, options);
    wr8(monster_gauge_speed, (u8)(0xFF - options * 3));
    if (rd8(config_display) & 0x80) {
        wr8(gauges_on, 0);
    }
    wr8(battle_menu_open, 0);

    BattleItemListBuild();
    BattleLearnedListsSetup();
    BattleLoadFormationMonsters();
    BattleSettleStates();
    checked = BattleAfflictionsSettle();
    wr8(attack_level, 0x14);
    (void)BattleSettleAll(checked);
    BattleCountStanding();
    (void)BattleChooseFormation();
    BattleSetAllPairedGuards();
    BattleApplyFormation();
    BattleStartGauges();

    message = opening_message();
    if (message != 0) {
        BattleActNow(0x25, message);
    }
    BattleMonsterListMake();
    left = BattlePanelGauges();
    wr8(act_targets, 0);
    wr8(act_targets + 1, 0);
    for (int member = LAST_MEMBER; member >= 0; member -= 2) {
        u8 bit = rd8(battler_bit + member);

        if (bit & rd8(battlers_off_ground)) {
            set8(fighter_marks + member, 0x28);
            wr8(fighter_gauge + member, 0);
            BattleQueueTurn((u8)member);
            wr8(action_to_queue, 0x16);
            BattleActTurn((u8)member);
        }
    }
    script = rd8(stage_change_way);
    if (script != 0xFF) {
        wr8(display_script + 1, script);
        wr8(display_script, 0x12);
        wr8(display_script + 3, rd8(monsters_able));
        wr8(display_script + 2, 0xFF);
        wr8(display_script + 4, 0xFF);
        service = 4;
    }
    BattleDisplayCall(service);
    return left;
}

/*
 * @routine C2:2544 BattleLoadParty
 * WHAT IT DOES: Works out the battle figures of everyone in the party.
 * HOW: The bag's lists first. Then for each member from the last place to the first: where he stands goes
 * into the table by character at $3000 (numbers under $10), his bit into $3A8D, and his gear, stats, hit
 * points, magic list and commands are worked out by the routines that do so. A place whose number has the
 * top bit is empty.
 * WAITS: no.
 * Entry: the line up in $3ED8. Exit: nothing.
 */
void BattleLoadParty(void)
{
    BattleSpellListsSetUp();
    for (int member = LAST_MEMBER; member >= 0; member -= 2) {
        u8 who = rd8(battler_character + member);

        if (who & 0x80) {
            continue;
        }
        if (who < 0x10) {
            wr8(slot_of_character + who, (u8)member);
        }
        set8(members_all, rd8(battler_bit + member));
        BattleEquipmentSum(rd8(place_record + member));
        BattleCopyMemberFigures((u8)member);
        BattleLoadMemberRecord((u8)member);
        BattleSpellListBuild((u8)member);
        BattleMenuCommandsSetUp((u8)member);
    }
}

/* Where a gauge starts, before the last step of one; false when it is to stay full. */
static bool first_gauge(u8 fighter, u8 head_start, u8 *gauge)
{
    u8 formation = rd8(sides_stand);
    u8 bit = rd8(battler_bit + fighter);
    bool member = !(bit & rd8(party_as_enemies)) && fighter < FIRST_MONSTER;
    u8 start = rd8(battle_start_marks);
    u8 speed, sum;
    bool carry;

    if (member) {
        if (start & 0x40) {
            return false;
        }
        if (!((u8)(formation - 1) & 0x80)) {
            *gauge = head_start;
            return formation != 3;
        }
        carry = (start & 0x80) != 0;
    } else {
        if ((start & 0x40) || formation == 3) {
            *gauge = 1;
            return true;
        }
        carry = formation > 3;
    }
    /* The first sum takes a carry left by the tests above: 0 in every formation there is. */
    speed = rd8(fighter_speed + fighter);
    sum = LO(BattleRandomBelow(speed));
    sum = add8(sum, rd8(fighter_speed + fighter), &carry);
    if (!carry) {
        sum = add8(sum, head_start, &carry);
    }
    if (!carry) {
        sum = add8(sum, rd8(battle_scratch_3 + 1), &carry);
    }
    *gauge = carry ? 0xFF : sum;
    return true;
}

/*
 * @routine C2:2575 BattleStartGauges
 * WHAT IT DOES: Gives every fighter the gauge he starts the battle with.
 * HOW: Each draws a number from 0 to 9, never the same twice; eight times that is his head start. As a
 * rule the gauge is speed + a random part of speed + the head start + 16 for every empty place, 255 at
 * most, and one more. The party keeps a full gauge after a first blow ($B0 bit 6) or in formation 3, and
 * has only the head start in formations 1 and 2; its enemies, and members who fight for the other side
 * ($3A40), start at 2 after a first blow or in formation 3. A gauge that is not $FF any more, or a battle
 * with $3EE1 set, is left alone, but the numbers are drawn all the same.
 * WAITS: no.
 * Entry: the gauges at $3219 all $FF. Exit: nothing.
 */
void BattleStartGauges(void)
{
    wr8(battle_scratch_3 + 1, 0);
    for (int fighter = LAST_FIGHTER; fighter >= 0; fighter -= 2) {
        if (!(rd8(fighter_marks + fighter) & 1)) {
            wr8(battle_scratch_3 + 1, (u8)(rd8(battle_scratch_3 + 1) + 0x10));
        }
    }
    wr16(battle_scratch_2, 0x03FF);
    for (int fighter = LAST_FIGHTER; fighter >= 0; fighter -= 2) {
        u16 drawn = BattlePickOneBit(rd16(battle_scratch_2));
        u8 head_start, gauge;

        clear16(battle_scratch_2, drawn);
        head_start = (u8)(BattleHighestBit_a16(drawn) << 3);
        wr8(battle_scratch_3, head_start);
        if (rd8(fighter_gauge + fighter) != 0xFF || rd8(stage_change_way) != 0xFF) {
            continue;
        }
        if (first_gauge((u8)fighter, head_start, &gauge)) {
            wr8(fighter_gauge + fighter, gauge == 0xFF ? 0xFF : (u8)(gauge + 1));
        }
    }
}

/*
 * @routine C2:261E BattleClearLastingState
 * WHAT IT DOES: Clears what lasts through a chain of battles: the fighters' states and the line up.
 * HOW: $3EE4 to $3F43 become 0, $3ED4 to $3EE3 become $FF, and the two commands remembered at $3F24 and
 * $3F28 become $12, which stands for none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearLastingState(void)
{
    for (int i = 0x5F; i >= 0; i--) {
        wr8(fighter_states_1 + i, 0);
    }
    for (int i = 0x0F; i >= 0; i--) {
        wr8(first_battle + i, 0xFF);
    }
    wr8(mimic_jump_command, 0x12);
    wr8(mimic_second_action, 0x12);
}

/*
 * @routine C2:2639 BattleClearAction
 * WHAT IT DOES: Puts the counters of one action back: display messages queued, strikes to come, targets.
 * HOW: Zero into $3A72, $3A70, $3A32, $3A34, $3A30 and $3A4E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClearAction(void)
{
    wr8(display_orders_end, 0);
    wr8(strikes_left, 0);
    wr16(act_records_end, 0);
    wr16(number_set_count, 0);
    wr16(targets_kept, 0);
    wr16(targets_spare, 0);
}
