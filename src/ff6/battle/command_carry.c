/* Carrying a chosen command out, and what is put right around it. */
#include "ff6.h"

enum {
    LAST_SLOT = 0x12,           /* ten battlers, two bytes apart: characters 0 to 6, monsters 8 to 18 */
    LAST_CHARACTER = 6,
    LAST_MONSTER = 0x0A,
    FIRST_MONSTER = 8,
    NONE = 0xFF,
    HIDDEN = 0x20               /* in (fighter_states_2 + 1): not on the field */
};

/*
 * @routine C2:13D3 BattleCarryOutCommand
 * WHAT IT DOES: Carries out one battler's command from beginning to end.
 * HOW: Clears what the last act left behind, sets every special case at 3410 to 341F to
 * none, and calls the start routine that belongs to the command in B5 (table at C2:19C7).
 * Then the list of display requests is closed with $FF and shown (request 4), and after it
 * comes everything that follows from the act: wounds, flags, characters gone or come back,
 * the lines of those who act, and the equipment changed.
 * WAITS: as the display request does.
 * Entry: a, its high byte goes on to the act; actor, the battler's slot. Exit: a and y as the last
 * calls leave them.
 */
struct r_a16_y8 BattleCarryOutCommand(u16 a, u8 actor)
{
    struct r_a16_y8 r;
    u8 command;
    u8 index;
    u8 y;
    int i;

    BattleClearAction();
    set8(battle_start_marks, 0x10);
    wr8(act_shown_order, 6);
    wr8(strength_steps + 1, 0);
    wr8(blow_spell, 0);
    wr8(target_count, 0);
    wr8(jump_goes_on, 0);
    wr8(act_switches, 0xFF);
    wr8(act_switches_2, 0xFF);
    for (i = 0x0F; i >= 0; i--) {
        wr8(attack_used + i, NONE);
    }

    command = rd8(act_shown_kind);
    index = (u8)(command << 1);
    (void)BattleCommandTable(index, W(HI(a), index), index, actor, (command & 0x80) != 0);

    wr8(attack_lender, NONE);
    (void)BattleOrderAddKind(0xFF);
    y = BattleAnswersAsk(BattleAfflictionsSettle());
    BattleDropGoneMonsters();
    (void)BattleDisplayCall(4);
    BattleCountStanding();
    BattleBringInBattlers();
    r = BattleTakeAwayBattlers(BattleSettleAll(y));
    r.a = BattleItemsHandBack(r.a, false).a;      /* the carry it is given only comes back out */
    return r;
}

/*
 * @routine C2:1429 BattleDropGoneMonsters
 * WHAT IT DOES: Takes monsters that are out of the battle off the list of those present.
 * HOW: Of the monsters marked in 3A3A, one leaves 2F2F if it is hidden (bit 5 of 3F01),
 * if bit 7 of 3E54 is set, or if nobody is noted for it at 32D5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDropGoneMonsters(void)
{
    int monster;

    for (monster = LAST_MONSTER; monster >= 0; monster -= 2) {
        u8 mark = rd8(battler_bit + 9 + monster);

        if (!(mark & rd8(monsters_fallen))) {
            continue;
        }
        if ((rd8(fighter_states_2 + 9 + monster) & HIDDEN) || (rd8(battler_act_marks + 8 + monster) & 0x80)
            || rd8(counter_queue + 8 + monster) == NONE) {
            clear8(enemies_left, mark);
        }
    }
}

/*
 * @routine C2:144F BattleTakeAwayBattlers
 * WHAT IT DOES: Takes off the field the battlers that this act made leave (marked in 2F4C).
 * HOW: Each one's bit is taken out of the marks; a monster also leaves the list of those
 * present. It loses flag $01 of 3AA0, becomes hidden, and lets go of whomever it held.
 * WAITS: no.
 * Entry: y, handed on. Exit: a as the last battler looked at left it, y.
 */
struct r_a16_y8 BattleTakeAwayBattlers(u8 y)
{
    u16 a = 0;
    int slot;

    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        u16 mark = rd16(battler_bit + slot);
        u16 leaving = rd16(battlers_going);

        a = mark;
        wr16(battlers_going, leaving & (u16)~mark);
        if (leaving & mark) {
            struct r_a16_y8 r;
            u8 state;

            clear8(enemies_left, HI(mark));
            BattleFlagsKeep(0xFE, (u8)slot);
            state = rd8(fighter_states_2 + 1 + slot) | HIDDEN;
            wr8(fighter_states_2 + 1 + slot, state);
            r = BattleTiesEnd(W(LO(mark), state), (u8)slot, y);
            a = r.a;
            y = r.y;
        }
    }
    return (struct r_a16_y8){ a, y };
}

/*
 * @routine C2:147A BattleBringInBattlers
 * WHAT IT DOES: Puts on the field the battlers that this act made appear (marked in 2F4E).
 * HOW: Each one's bit is taken out of the marks; a monster also joins the list of those
 * present. It gets flag $01 of 3AA0, keeps only a few lasting states ($1D of 3EE4), is no
 * longer hidden, and is made ready to act at once if it is of the kind that does.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleBringInBattlers(void)
{
    int slot;

    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        u16 mark = rd16(battler_bit + slot);
        u16 coming = rd16(battlers_coming);

        wr16(battlers_coming, coming & (u16)~mark);
        if (coming & mark) {
            u8 state;

            set8(enemies_left, HI(mark));
            (void)BattleClockSetFlags(0x01, (u8)slot);
            wr8(fighter_states_1 + slot, rd8(fighter_states_1 + slot) & 0x1D);
            state = rd8(fighter_states_2 + 1 + slot) & (u8)~HIDDEN;
            wr8(fighter_states_2 + 1 + slot, state);
            (void)BattleQueueFirstStrike((u8)slot);
        }
    }
}

/*
 * @routine C2:2095 BattleApplyNewEquipment
 * WHAT IT DOES: Takes over the hands' equipment that the battle menu changed for a character.
 * HOW: For each character with a mark at 2F30, the items of the two hands are read from
 * his item records (five bytes to a character, at 2B86 and 2B9A) into his own record
 * (3010 tells where), along with his state. His figures are worked out again and copied
 * into the battle's tables, and what he may do is settled anew.
 * WAITS: no.
 * Entry: a and carry, handed back when nobody changed. Exit: a and carry as the last one left them,
 * x $FF.
 */
struct r_a16_x8_c BattleApplyNewEquipment(u16 a, bool carry)
{
    int member;

    for (member = 3; member >= 0; member--) {
        struct r_a16_c r;
        u8 slot;
        u8 record;
        u8 right_hand;
        u8 left_hand;
        u16 stats;

        if (rd8(hands_changed + member) == 0) {
            continue;
        }
        wr8(hands_changed + member, 0);
        wr8(battle_scratch_1, (u8)member);
        wr8(battle_scratch_1 + 1, (u8)(member * 2));
        record = (u8)(member * 4 + rd8(battle_scratch_1));
        right_hand = rd8(right_hand_items + record);
        left_hand = rd8(left_hand_items + record);
        slot = rd8(battle_scratch_1 + 1);
        stats = rd16(member_record + slot);
        wr8(character_gear + 1 + stats, left_hand);
        wr8(character_gear + stats, right_hand);
        wr8(character_status + stats, rd8(fighter_states_1 + slot));
        BattleEquipmentSum(rd8(place_record + slot));
        BattleCopyMemberFigures(slot);
        (void)BattleMenuCommandsJudge(slot);
        r = BattleSetPairedGuards(slot);
        a = r.a;
        carry = r.c;
    }
    return (struct r_a16_x8_c){ a, 0xFF, carry };
}

/*
 * @routine C2:20DE BattleRunAway
 * WHAT IT DOES: Lets the characters who have run for long enough leave the battle.
 * HOW: Only while the party runs (2F45). With bit 1 of B1 set the message that running is
 * impossible is asked for ($0902). Otherwise the characters marked in 3A38 are gone
 * through; one who is acting, wounded or hidden stays. The others are marked as gone, let
 * go of whom they held, and the display is asked to show them leave ($2206). The one gone
 * through last becomes the actor of the picture.
 * WAITS: no.
 * Entry: x and y, kept where nobody leaves. Exit: x and y as the way taken leaves them.
 */
struct r_x8_y8 BattleRunAway(u8 x, u8 y)
{
    enum { CANNOT_RUN = 0x0902, SHOW_LEAVING = 0x2206, ZOMBIE = 0x02 };
    int slot;

    if (rd8(party_running) == 0) {
        return (struct r_x8_y8){ x, y };
    }
    wr16(display_order, CANNOT_RUN);
    if (!(rd8(battle_marks) & 0x02)) {
        u8 ready = rd8(ready_to_run);

        if (ready == 0) {
            return (struct r_x8_y8){ x, y };
        }
        wr8(act_targets, ready);
        wr8(ready_to_run, 0);
        BattleActRecordClear();
        for (slot = LAST_CHARACTER; slot >= 0; slot -= 2) {
            u8 mark = rd8(battler_bit + slot);
            u8 runners = rd8(act_targets);
            u8 state;

            wr8(act_targets, runners & (u8)~mark);
            if (!(runners & mark)) {
                continue;
            }
            if (rd8(fighter_gauge + slot) != 0) {
                continue;
            }
            state = rd8(fighter_marks + slot);
            if ((state & 0x50) || !(state & 0x01)) {
                continue;
            }
            if (rd8(fighter_states_1 + slot) & ZOMBIE) {
                continue;
            }
            if (rd8(fighter_states_2 + 1 + slot) & HIDDEN) {
                continue;
            }
            set8(act_targets, mark);
            set8(members_gone, mark);
            set8(battlers_going, mark);
            wr8(fighter_marks_2 + slot, rd8(fighter_marks_2 + slot) | 0x40);
            wr8(battler_requests + slot, rd8(battler_requests + slot) | 0x40);
            (void)BattleTiesEnd(W(state, 0), (u8)slot, y);
            y = (u8)slot;
        }
        x = (u8)slot;
        if (rd8(act_targets) == 0) {
            return (struct r_x8_y8){ x, y };
        }
        wr8(act_targets + 1, 0);
        x = y;
        BattleActRecordFill(x);
        BattleActRecordAdd();
        wr16(display_order, SHOW_LEAVING);
    }
    (void)BattleOrderAdd();
    return (struct r_x8_y8){ x, y };
}

/*
 * @routine C2:2163 BattleTakeForcedCommand
 * WHAT IT DOES: Takes the next of the commands that are carried out before anybody's turn.
 * HOW: The command is number `entry` of the common list: its command, spell and targets go
 * to B5 to B8. 3184 links the list; an entry that points to itself is the last. 340A then
 * holds the next one, bit 0 of B1 tells that this is no turn, and the command is carried
 * out. The original puts $0018 on the stack first, so that the return goes to the battle's
 * main loop at C2:0019.
 * WAITS: as the display does.
 * Entry: entry; actor, the battler's slot. Exit: what the main loop hands back.
 */
struct r_a16_y8 BattleTakeForcedCommand(u8 entry, u8 actor)
{
    u16 action = BattleActionLoad(actor, (u8)(entry << 1), false);
    u8 next = rd8(action_next + entry);

    if (next == rd8(forced_action)) {
        next = NONE;
    }
    wr8(forced_action, next);
    wr8(action_next + entry, NONE);
    set8(battle_marks, 0x01);
    return BattleLoop(BattleCarryOutCommand(W(HI(action), 0x01), actor).y);
}

/*
 * @routine C2:2188 BattleStartWait
 * WHAT IT DOES: Takes one battler out of the line of those who have chosen, and starts its act's wait.
 * HOW: Its flags at 3AA1 are set for waiting, C2:031C chooses for it if it has not, and
 * the command is looked up in the common list. Only the first 30 commands are announced: a
 * Jump hides the jumper at once and is noted for Mimic at 3F28 and 3F2A, and for any
 * character the display shows him getting ready (request 4 with $0C). After a jump the
 * original looks the targets up with an index that the routine at C2:5D26 has left at $FE,
 * so they come from beyond the list.
 * WAITS: as the display request does.
 * Entry: slot, the battler; y, handed back on the ways that do not change it. Exit: what the main
 * loop hands back.
 */
struct r_a16_y8 BattleStartWait(u8 slot, u8 y)
{
    enum { COMMAND_JUMP = 0x16, COMMAND_LIMIT = 0x1E, ACTING = 0x50 };
    u8 entry;
    u8 command;

    BattleTurnFlagSet(0x80, slot);
    if (rd8(fighter_marks + slot) & ACTING) {
        return BattleLoop(y);
    }
    wr8(fighter_marks_2 + slot, (rd8(fighter_marks_2 + slot) & 0x7F) | 0x01);
    y = BattleGaugeFullChooseAction(slot, y);
    entry = rd8(turn_queue + slot);
    if (entry & 0x80) {
        return BattleLoop(y);
    }
    y = (u8)(entry << 1);
    command = rd8(action_command + y);
    if (command >= COMMAND_LIMIT) {
        return BattleLoop(y);
    }
    wr8(display_script + 1, command);
    if (command == COMMAND_JUMP) {
        if (!(rd8(battler_turn_bits + slot) & 0x80)) {
            return BattleLoop(y);
        }
        if (slot < FIRST_MONSTER) {
            wr16(mimic_jump_command, COMMAND_JUMP);
            wr16(mimic_jump_targets, rd16(action_targets + y));
        }
        set16(battlers_off_ground, rd16(battler_bit + slot));
        wr8(fighter_states_2 + 1 + slot, rd8(fighter_states_2 + 1 + slot) | HIDDEN);
        y = BattlePanelVitals();
    } else if (slot >= FIRST_MONSTER) {
        return BattleLoop(y);
    }
    BattleClearAction();
    BattleActRecordClear();
    wr16(act_targets, rd16(action_targets + y));
    wr8(display_script, 0x0C);
    wr8(display_script + 4, NONE);
    BattleActRecordFill(slot);
    BattleActRecordAdd();
    (void)BattleDisplayCall(4);
    return BattleLoop(y);
}
