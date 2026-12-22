/* The battle clock: how long everyone still waits, the gauges, and Terra's time in her other form. */
#include "ff6.h"

enum {
    BATTLERS = 10,              /* four characters, then six monsters; two bytes apart in every table */
    LAST_SLOT = (BATTLERS - 1) * 2,
    FIRST_MONSTER = 8,
    NOBODY = 0xFF,
    /* fighter_marks, how each battler stands with the clock */
    IN_BATTLE = 0x01, HAS_CHOSEN = 0x02, WAITS_TO_ACT = 0x08
};

/* A battler whose clock counts only at certain times: does it count now? */
static bool may_count(u8 slot)
{
    enum { ZOMBIE = 0x02 };
    u8 mark;

    if (rd8(party_running) == 0) {
        return true;
    }
    if (rd8(fighter_states_1 + slot) & ZOMBIE) {
        return true;
    }
    mark = rd8(battler_bit + slot);
    if (mark == 0) {
        return true;
    }
    if (mark & rd8(battlers_off_ground)) {
        return true;
    }
    return (mark & rd8(party_as_enemies)) != 0;
}

/*
 * @routine C2:111B BattleClockTick
 * WHAT IT DOES: Moves the battle's time on by one step: everyone's waits and gauges.
 * HOW: The chosen commands are looked at first. Time stands still while a character
 * whose menu is open stops it (2F41 with 3A8F). It also runs only when the frame counter
 * is neither the one of the last step nor the next one, so a step takes two frames at
 * least. The 16-bit count of steps goes up, then every battler in play is gone through
 * from the last to the first: the wait before a chosen act, and the gauge if it has not
 * run full.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleClockTick(void)
{
    u8 menu_is_open;

    BattleCommandsFromMenus();
    menu_is_open = rd8(battle_menu_open);

    if ((menu_is_open & rd8(clock_stops_for_menu)) == 0) {
        u8 frame = rd8(clock_frame);
        u8 slot;
        int tries;

        for (tries = 0; tries < 2; tries++) {
            if (frame == rd8(battle_clock)) {
                return 0;
            }
            frame++;
        }
        if (inc8(clock_steps) == 0) {
            inc8(clock_steps + 1);
        }
        BattleClockServeOne();

        for (slot = LAST_SLOT; !(slot & 0x80); slot = (u8)(slot - 2)) {
            u8 state;

            if (slot == rd8(morphed_battler)) {
                BattleMorphRunDown(slot);
            }
            state = rd8(fighter_marks + slot);
            if (!(state & IN_BATTLE)) {
                continue;
            }
            if (slot == rd8(monster_gone_inside)) {
                continue;
            }
            state >>= 1;
            if (state & 0x3A) {
                continue;
            }
            if ((state & (WAITS_TO_ACT >> 1)) && may_count(slot)) {
                BattleClockCountWait(slot);
            }
            if (rd8(fighter_gauge + slot) != 0) {
                BattleClockFillGauge(slot);
            }
        }
        (void)BattlePanelGauges();
    }
    wr8(clock_frame, rd8(battle_clock));
    return 0;
}

/*
 * @routine C2:1193 BattleClockCountWait
 * WHAT IT DOES: Counts the wait between choosing a command and carrying it out.
 * HOW: Half the battler's speed is added to its 16-bit count at 3AB4. When the count
 * overflows, or its high byte reaches the wait set at 322C, the wait is over: 322C is
 * emptied, the battler goes into the line of those to act, and its flag $20 is set.
 * WAITS: no.
 * Entry: slot, the battler. Exit: nothing.
 */
void BattleClockCountWait(u8 slot)
{
    bool over = false;
    u16 step = (u16)(rd16(gauge_step + slot) >> 1);
    u16 count = add16(step, rd16(act_wait_count + slot), &over);

    wr16(act_wait_count + slot, count);
    if (!over && HI(count) < rd8(act_wait + slot)) {
        BattleClockNothing();
        return;
    }
    wr8(act_wait + slot, NOBODY);
    BattleQueueTurn(slot);
    (void)BattleClockSetFlags(0x20, slot);
}

/*
 * @routine C2:11B4 BattleClockSetFlags
 * WHAT IT DOES: Sets flags in how a battler stands with the clock.
 * HOW: Or into 3AA0.
 * WAITS: no.
 * Entry: flags to set; slot, the battler. Exit: all its flags as they are now.
 */
u8 BattleClockSetFlags(u8 flags, u8 slot)
{
    u8 now = flags | rd8(fighter_marks + slot);

    wr8(fighter_marks + slot, now);
    BattleClockNothing();
    return now;
}

/*
 * @routine C2:11BA BattleClockNothing
 * WHAT IT DOES: Nothing: the return that the clock's routines share.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClockNothing(void)
{
}

/*
 * @routine C2:11BB BattleClockFillGauge
 * WHAT IT DOES: Fills a battler's time gauge by one step and, when it is full, makes the battler ready.
 * HOW: The speed is added to the 16-bit gauge at 3218. On overflow a character is also
 * looked at for running away. The gauge and the wait are emptied. One whose flag $08 was
 * already set, or who has a choice waiting (flag $02), gets flag $80 and, if a character,
 * its command window; any other goes into the line of those who choose by themselves.
 * WAITS: no.
 * Entry: slot, the battler. Exit: nothing.
 */
void BattleClockFillGauge(u8 slot)
{
    bool full = false;
    u16 gauge = rd16(battler_gauge + slot);

    gauge = add16(gauge, rd16(gauge_step + slot), &full);
    wr16(battler_gauge + slot, gauge);
    if (!full) {
        BattleClockNothing();
        return;
    }
    if (slot < FIRST_MONSTER) {
        (void)BattleRunIfReady(gauge, slot);
    }
    wr8(fighter_gauge + slot, 0);
    wr8(turn_wait + slot, 0);
    wr8(act_wait + slot, NOBODY);
    if (!(rd8(fighter_marks + slot) & WAITS_TO_ACT)) {
        if (!(BattleClockSetFlags(WAITS_TO_ACT, slot) & HAS_CHOSEN)) {
            BattleClockQueueChooser(slot);
            return;
        }
    }
    (void)BattleClockSetFlags(0x80, slot);
    BattleClockOpenWindow(slot);
}

/*
 * @routine C2:11EF BattleClockOpenWindow
 * WHAT IT DOES: Asks the display for the command window of a character whose gauge is full.
 * HOW: A monster goes into the line of those who choose by themselves instead. Nothing
 * happens when bit 7 of 3205 is clear or bit 7 of B1 set. Otherwise flag $04 is set and
 * display request 2 goes out with the character's number at $10, its top bit telling of
 * one more state of the character: bit 0 of 3E4D in the US version, bit 4 of 3EF9 (another
 * battler controlled) in the Japanese one.
 * WAITS: as the display request does.
 * Entry: slot, the battler. Exit: nothing.
 */
void BattleClockOpenWindow(u8 slot)
{
    bool marked;

    if (slot >= FIRST_MONSTER) {
        BattleClockQueueChooser(slot);
        return;
    }
    if (!(rd8(battler_turn_bits + slot) & 0x80) || (rd8(battle_marks) & 0x80)) {
        BattleClockNothing();
        return;
    }
    (void)BattleClockSetFlags(0x04, slot);
#if JP
    marked = (rd8(fighter_states_2 + 1 + slot) & 0x10) != 0;
#else
    marked = (rd8(battler_lasting_marks + slot) & 0x01) != 0;
#endif
    wr8(display_call_member, (u8)((marked ? 0x80 : 0) | slot >> 1));
    (void)BattleDisplayCall(2);
}

/*
 * @routine C2:120E BattleClockQueueChooser
 * WHAT IT DOES: Puts a battler into the line of those whose command the game chooses.
 * HOW: Goes on to the routine that does it.
 * WAITS: no.
 * Entry: slot, the battler. Exit: nothing.
 */
void BattleClockQueueChooser(u8 slot)
{
    BattleQueueGetReady(slot);
}

/*
 * @routine C2:1211 BattleMorphRunDown
 * WHAT IT DOES: Runs down the time Terra can stay in her other form, and changes her back at its end.
 * HOW: The cost per step at 3F32 comes off the 16-bit rest at 3F30. When it runs out the
 * rest is made nothing, the routine at C2:0B36 settles what is left, nobody is morphed any
 * more, and command 4 (Revert) is put in line for her. The high byte is what her gauge shows.
 * WAITS: no.
 * Entry: slot, the one who is morphed. Exit: nothing.
 */
void BattleMorphRunDown(u8 slot)
{
    enum { COMMAND_REVERT = 4 };
    bool enough = true;
    u16 rest = rd16(battle_morph_time);

    rest = sub16(rest, rd16(morph_time_step), &enough);
    wr16(battle_morph_time, rest);
    if (!enough) {
        wr8(battle_morph_time + 1, 0);
        BattleMorphSupplyPay();
        wr8(morphed_battler, NOBODY);
        wr8(action_to_queue, COMMAND_REVERT);
        (void)BattleActAnswer(slot);
    }
    wr8(member_morph_left + slot, rd8(battle_morph_time + 1));
}
