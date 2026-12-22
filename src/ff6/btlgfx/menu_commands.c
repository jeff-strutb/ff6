/* The battle's command menu: moving through a member's commands, choosing one, and the two side
   windows with Row and Defend. */
#include "ff6.h"

/*
 * A member's four commands are three bytes each from $202E on, twelve bytes for a member: the
 * command, flags whose bit 7 bars it, and its targeting. The same from $205E on is the list a
 * member has who controls an enemy ($62CC).
 */
enum { COMMAND_BYTES = 3 };

/* Buttons newly pressed: $0004 has A, X, L and R, $0005 has B, Y, Select, Start and the pad. */
enum {
    BUTTON_A = 0x80,
    BUTTON_X = 0x40,
    BUTTON_L = 0x20,
    BUTTON_R = 0x10,
    BUTTON_B = 0x80,
    BUTTON_Y = 0x40,
    PAD_UP = 0x08,
    PAD_DOWN = 0x04,
    PAD_LEFT = 0x02,
    PAD_RIGHT = 0x01
};

enum {
    MENU_ROW_CLOSING = 0x23,
    MENU_DEFEND_CLOSING = 0x26,
    MENU_COMMANDS_CLOSING = 0x0F,
    COMMAND_CONTROL = 0x0E,
    COMMAND_ROW = 0x14,
    COMMAND_DEFEND = 0x15
};

typedef bool command_test(u16 a, u16 member, u8 first, bool c);

/* Tells whether the command the member's cursor is on is barred, in the list at `flags`.
   Brings the cursor back into 0 to 3 first. */
static bool command_barred(u32 flags, u16 a, u16 member, u8 first, bool c)
{
    u8 row = rd8(command_cursor + member) & 3;
    u16 place;

    wr8(command_cursor + member, row);
    wr8(battle_nmi_scratch_1, row);
    wr8(battle_nmi_scratch_2, COMMAND_BYTES);
    (void)BattleGfxMultiplyBytesByShifts(c);
    place = W(HI(a), first + rd8(battle_nmi_scratch_3));
    return (rd8(flags + place) & 0x80) != 0;
}

/*
 * @routine C1:7A4B BattleGfxCommandBarred
 * WHAT IT DOES: Tells whether the command under a member's cursor cannot be chosen.
 * HOW: Bit 7 of the command's flags, at three bytes a command from the member's list on.
 * WAITS: no.
 * Entry: the high byte of A goes into the index; X the member, Y where the member's list
 * begins, the carry goes into the multiplication's scratch. Exit: true when barred.
 */
bool BattleGfxCommandBarred(u16 a, u16 x, u8 y, bool c)
{
    return command_barred(member_commands + 1, a, x, y, c);
}

/*
 * @routine C1:7A6D BattleGfxControlCommandBarred
 * WHAT IT DOES: The same for the commands of an enemy that the member controls.
 * HOW: As C1:7A4B, with the list at $205E.
 * WAITS: no.
 * Entry: as C1:7A4B. Exit: true when barred.
 */
bool BattleGfxControlCommandBarred(u16 a, u16 x, u8 y, bool c)
{
    return command_barred(control_commands + 1, a, x, y, c);
}

/* Up or down through commands that stand below each other, over the barred ones. */
static void step_in_column(command_test *barred, u16 a, u16 member, u8 first, bool c)
{
    int step = 0;

    c = barred(a, member, first, c);
    if (c) {
        step = 1;
    } else if (rd8(battle_pad_repeating + 1) & (PAD_UP | PAD_DOWN)) {
        inc8(sound_hand_moves_asked);
        step = (rd8(battle_pad_repeating + 1) & PAD_UP) ? -1 : 1;
    }
    if (step == 0) {
        return;
    }
    do {
        wr8(command_cursor + member, (u8)(rd8(command_cursor + member) + step));
        c = barred(a, member, first, c);
    } while (c);
}

/* Commands in a cross: puts the cursor on one of them, or back if that one is barred. Hands back
   the carry the original has then. */
static bool try_command(u16 a, u16 member, u8 first, u8 row, bool c)
{
    u8 before = rd8(command_cursor + member);
    u8 now;

    wr8(battle_nmi_scratch_6, before);
    wr8(command_cursor + member, row);
    if (BattleGfxCommandBarred(a, member, first, c)) {
        wr8(command_cursor + member, rd8(battle_nmi_scratch_6));
        return true;
    }
    now = rd8(command_cursor + member);
    before = rd8(battle_nmi_scratch_6);
    if (now != before) {
        inc8(sound_hand_moves_asked);
    }
    return now >= before;
}

/* The hand beside the command, from a table of x and y for each. */
static struct r_a16_c show_hand(u16 a, u32 table_x, u32 table_y)
{
    u8 row = rd8(command_cursor + rd16(menu_member));
    u16 index = W(HI(a), row << 1);

    wr8(menu_hand_x, rd8(table_x + index));
    wr8(menu_hand_y, rd8(table_y + index));
    wr8(hand_cursors, 1);
    return (struct r_a16_c){W(HI(a), 1), row >> 7};
}

/* Opens the window of Row or Defend. The last state its loader brings, and so A, is 0. */
static struct r_a16_c open_side_window(bool (*open)(u16), u16 a)
{
    struct r_a16_y16_c emptied;
    bool c;

    inc8(sound_hand_moves_asked);
    emptied = BattleGfxEmptyCommandRecord(a);
    c = open(emptied.a);
    return (struct r_a16_c){W(HI(emptied.a), 0), c};
}

/*
 * @routine C1:7A8F BattleGfxCommandMenu
 * WHAT IT DOES: One frame of the command menu: moves the hand, chooses a command, opens the
 * Row and Defend windows, or hands the turn to another member.
 * HOW: X and Y close the menu with $7BCC at 1 or 2, which says how the next member is picked.
 * There are three layouts: the enemy under control ($62CC), the window ($2F2E is 0) where up
 * and down step over barred commands and left and right open Row and Defend, and the cross
 * ($2F2E is 1) where each direction is one command and L and R open those windows. $0094
 * and $0096 ask for the cursor's and the choice's sound.
 * With every command barred the steps would never end.
 * WAITS: no.
 * Entry: the high byte of A goes into indexes; the carry is handed back if the menu closes.
 * Exit: A the last value stored, the carry of the last step.
 */
struct r_a16_c BattleGfxCommandMenu(u16 a, bool c)
{
    u16 member;
    u8 first;
    u8 pressed;

    wr8(battle_menu_open, 0);
    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        wr8(menu_steps, MENU_COMMANDS_CLOSING);
        return (struct r_a16_c){W(HI(a), MENU_COMMANDS_CLOSING), c};
    }
    wr8(two_targets_wanted, 0);
    wr8(first_target_taken, 0);
    if (rd8(battle_pad_repeating) == BUTTON_X) {
        inc8(sound_hand_moves_asked);
        inc8(menu_close_asked);
        wr8(menu_left_how, 1);
        return (struct r_a16_c){W(HI(a), 1), true};
    }
    pressed = rd8(battle_pad_repeating + 1);
    if (pressed == BUTTON_Y) {
        inc8(sound_hand_moves_asked);
        inc8(menu_close_asked);
        wr8(menu_left_how, 2);
        return (struct r_a16_c){W(HI(a), 2), true};
    }
    c = pressed >= BUTTON_Y;
    member = W(HI(a), rd8(menu_member));

    if (rd8(menu_kind + member) != 0) {
        /* the enemy under control */
        member = rd16(menu_member);
        first = rd8(member_commands_at + member);
        step_in_column(BattleGfxControlCommandBarred, a, member, first, c);
        if (rd8(battle_pad_repeating) & BUTTON_A) {
            struct r_a16_y16_c turn;
            u16 command;
            u8 attack;

            inc8(sound_chosen_asked);
            command = BattleGfxPlaceOfCommand(a, false);
            turn = BattleGfxEmptyCommandRecord(a);
            wr8(targeting_flags, rd8(control_commands + 2 + command));
            wr8(command_records + 1 + turn.y, COMMAND_CONTROL);
            attack = rd8(control_commands + command);
            wr8(chosen_action, attack);
            return BattleGfxOpenTargets(W(HI(turn.a), attack), turn.c);
        }
        return show_hand(a, control_hand_places, control_hand_places + 1);
    }

    if (rd8(command_menu_short) == 0) {
        /* the window */
        u8 pad;

        member = rd16(menu_member);
        first = rd8(member_commands_at + member);
        step_in_column(BattleGfxCommandBarred, a, member, first, c);
        if (rd8(battle_pad_repeating) & BUTTON_A) {
            inc8(sound_chosen_asked);
            inc8(battle_menu_open);
            return BattleGfxChooseCommand(a, false);
        }
        pad = rd8(battle_pad_repeating + 1) & 0x0F;
        if (pad == PAD_LEFT) {
            return open_side_window(BattleGfxStepOpenRow, a);
        }
        if (pad == PAD_RIGHT) {
            return open_side_window(BattleGfxStepOpenDefend, a);
        }
        return show_hand(a, command_hand_places, command_hand_places + 1);
    }

    /* the cross */
    member = rd16(menu_member);
    first = rd8(member_commands_at + member);
    while ((c = BattleGfxCommandBarred(a, member, first, c))) {
        inc8(command_cursor + member);
    }
    if (rd8(battle_pad_repeating + 1) & PAD_UP) {
        a = 0;
        c = try_command(a, member, first, 0, c);
    }
    if (rd8(battle_pad_repeating + 1) & PAD_DOWN) {
        c = try_command(a, member, first, 3, c);
    }
    if (rd8(battle_pad_repeating + 1) & PAD_LEFT) {
        c = try_command(a, member, first, 1, c);
    }
    if (rd8(battle_pad_repeating + 1) & PAD_RIGHT) {
        c = try_command(a, member, first, 2, c);
    }
    pressed = rd8(battle_pad_repeating) & (BUTTON_L | BUTTON_R);
    if (pressed == BUTTON_L) {
        return open_side_window(BattleGfxStepOpenRow, a);
    }
    if (pressed == BUTTON_R) {
        return open_side_window(BattleGfxStepOpenDefend, a);
    }
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        inc8(sound_chosen_asked);
        inc8(battle_menu_open);
        return BattleGfxChooseCommand(a, pressed >= BUTTON_R);
    }
    return show_hand(a, cross_hand_places, cross_hand_places + 1);
}

/*
 * @routine C1:7CA6 BattleGfxEmptyCommandRecord
 * WHAT IT DOES: Empties the record of the command queue that the menu fills next.
 * HOW: Eight bytes a record at $2BAE: the member, then two sets of command, what it is done
 * with, and two bytes of targets. Commands and what goes with them become $FF, targets 0. The
 * member's byte is left alone.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A 0, Y the record, the carry of C1:6D53.
 */
struct r_a16_y16_c BattleGfxEmptyCommandRecord(u16 a)
{
    struct r_y16_c record = BattleGfxCommandRecord(a);

    wr8(chosen_action, 0xFF);
    wr8(command_records + 1 + record.y, 0xFF);
    wr8(command_records + 2 + record.y, 0xFF);
    wr8(command_records + 5 + record.y, 0xFF);
    wr8(command_records + 3 + record.y, 0);
    wr8(command_records + 4 + record.y, 0);
    wr8(command_records + 6 + record.y, 0);
    wr8(command_records + 7 + record.y, 0);
    return (struct r_a16_y16_c){0, record.y, record.c};
}

/*
 * @routine C1:7CC5 BattleGfxChooseCommand
 * WHAT IT DOES: The player has chosen a command: opens what it needs, a list, a target or an
 * input of its own.
 * HOW: Empties the record, notes the command and its targeting, and goes to one of thirty
 * routines by the command's number.
 * WAITS: no.
 * Entry: the high byte of A and the carry are passed on. Exit: what the routine hands back.
 */
struct r_a16_c BattleGfxChooseCommand(u16 a, bool c)
{
    u16 place = BattleGfxPlaceOfCommand(a, c);
    struct r_a16_y16_c record = BattleGfxEmptyCommandRecord(a);
    u8 command;
    u16 index;

    wr8(targeting_flags, rd8(member_commands + 2 + place));
    command = rd8(member_commands + place);
    wr8(command_records + 1 + record.y, command);
    index = W(HI(record.a), (command & 0x7F) << 1);
    return BattleGfxChooseCommandTable(index, index, false);
}

/*
 * @routine C1:7CDE BattleGfxOpenTwoSpells
 * WHAT IT DOES: The command for two spells in a turn was chosen: opens the spell list for it.
 * HOW: Raises $7AE8, by which the list knows, and goes on as for one spell.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: as C1:579D.
 */
struct r_a16_c BattleGfxOpenTwoSpells(u16 a)
{
    wr8(two_targets_wanted, 1);
    return BattleGfxListSpells(W(HI(a), 1));
}

/* What sets the Row window and the Defend window apart. */
struct side_window {
    u8 closing_state;
    u8 command;
    u8 shoulder; /* the button that holds it open in the cross layout */
    u8 back;     /* the direction that leads back to the commands */
    u8 cross_x;
    u8 window_x;
    struct r_a16_c (*close)(void);
};

/* One frame of either window: A takes the command, B or the way back closes it. */
static struct r_a16_c run_side_window(const struct side_window *w, u16 a, bool c)
{
    bool stays;
    u8 row;
    u8 hand_y;
    u16 index;

    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        wr8(menu_steps, w->closing_state);
        return (struct r_a16_c){W(HI(a), w->closing_state), c};
    }
    if (rd8(battle_pad_repeating) & BUTTON_A) {
        struct r_y16_c record;
        u8 member;

        inc8(sound_hand_moves_asked);
        record = BattleGfxCommandRecord(a);
        wr8(command_records + 1 + record.y, w->command);
        member = rd8(menu_member);
        wr8(command_records + record.y, member);
        inc8(command_records_filled);
        inc8(menu_close_asked);
        return (struct r_a16_c){W(HI(a), member), record.c};
    }
    if (rd8(command_menu_short) != 0) {
        stays = (rd8(battle_pad_held) & (BUTTON_L | BUTTON_R)) == w->shoulder;
    } else {
        u8 buttons = rd8(battle_pad_new + 1);

        stays = (buttons & BUTTON_B) == 0 && buttons != w->back;
    }
    if (!stays) {
        inc8(sound_hand_moves_asked);
        return w->close();
    }
    row = rd8(command_cursor + rd16(menu_member));
    index = W(HI(a), row << 1);
    if (rd8(command_menu_short) != 0) {
        wr8(menu_hand_x, w->cross_x);
        hand_y = 0xA0;
    } else {
        wr8(menu_hand_x, w->window_x);
        hand_y = rd8(command_hand_places + 1 + index);
    }
    wr8(menu_hand_y, hand_y);
    inc8(hand_cursors);
    return (struct r_a16_c){W(HI(a), hand_y), row >> 7};
}

/*
 * @routine C1:7E02 BattleGfxDefendWindow
 * WHAT IT DOES: One frame of the Defend window, at the right of the commands.
 * HOW: A files the command. The window closes by B or left, or in the cross layout as soon as
 * R alone is no longer held.
 * WAITS: no.
 * Entry: the high byte of A goes into an index; the carry is handed back if the menu closes.
 * Exit: A the last value stored.
 */
struct r_a16_c BattleGfxDefendWindow(u16 a, bool c)
{
    static const struct side_window defend = {
        MENU_DEFEND_CLOSING, COMMAND_DEFEND, BUTTON_R, PAD_LEFT, 0x70, 0x38, BattleGfxStepCloseDefend
    };

    return run_side_window(&defend, a, c);
}

/*
 * @routine C1:7E70 BattleGfxRowWindow
 * WHAT IT DOES: One frame of the Row window, at the left of the commands.
 * HOW: As the Defend window, with right to go back and L to hold it.
 * WAITS: no.
 * Entry: as C1:7E02. Exit: as C1:7E02.
 */
struct r_a16_c BattleGfxRowWindow(u16 a, bool c)
{
    static const struct side_window row = {
        MENU_ROW_CLOSING, COMMAND_ROW, BUTTON_L, PAD_RIGHT, 0x10, 0x08, BattleGfxStepCloseRow
    };

    return run_side_window(&row, a, c);
}

/*
 * @routine C1:84A8 BattleGfxPlaceOfCommand
 * WHAT IT DOES: Finds the chosen command in the member's list.
 * HOW: The cursor times three, added to where the member's list begins.
 * WAITS: no.
 * Entry: the high byte of A goes into the place, the carry into the multiplication's scratch.
 * Exit: the place, counted from $202E (or $205E for an enemy under control).
 */
u16 BattleGfxPlaceOfCommand(u16 a, bool c)
{
    u8 first;

    wr8(battle_nmi_scratch_1, rd8(command_cursor + rd16(menu_member)));
    wr8(battle_nmi_scratch_2, COMMAND_BYTES);
    (void)BattleGfxMultiplyBytesByShifts(c);
    first = rd8(member_commands_at + rd16(menu_member));
    return W(HI(a), first + rd8(battle_nmi_scratch_3));
}
