/*
 * menu_commands.c: the battle's command menu: moving through a member's commands, choosing one, and the two side
 * windows with Row and Defend.
 */
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/pads.h"

/* The buttons A, X, L and R alone, and the others alone: a button that has to be the only one is so among these. */
enum { BUTTONS_FIRST = BUTTON_A | BUTTON_X | BUTTON_L | BUTTON_R, BUTTONS_SECOND = 0xFF00 };

/*
 * @routine C1:7A4B BattleGfxCommandBarred
 * @routine C1:7A6D BattleGfxControlCommandBarred
 * WHAT IT DOES: Tells whether the command under the open menu's cursor cannot be chosen, in one
 * of the two lists: the member's own, or the attacks of the monster he controls.
 */
static bool BattleGfxCommandBarred(const MemberCommand *commands)
{
    u8 *cursor = &menu_cursors[open_menu_member].command;

    *cursor %= MENU_COMMANDS;
    return commands[*cursor].barred;
}

/* The same commands and `step` from one to the next until one can be chosen; false if none can. */
static bool step_over_barred(const MemberCommand *commands, int step)
{
    for (u8 tried = 0; tried < MENU_COMMANDS; tried++) {
        if (!BattleGfxCommandBarred(commands)) {
            return true;
        }
        menu_cursors[open_menu_member].command = (u8)(menu_cursors[open_menu_member].command + step);
    }
    return !BattleGfxCommandBarred(commands);
}

/* Up or down through commands that stand below each other, over the barred ones. False if all are barred. */
static bool step_in_column(const MemberCommand *commands)
{
    if (!BattleGfxCommandBarred(commands) && (buttons.repeating & (BUTTON_UP | BUTTON_DOWN))) {
        int step = (buttons.repeating & BUTTON_UP) ? -1 : 1;

        sound_asks.hand_moves = true;
        menu_cursors[open_menu_member].command = (u8)(menu_cursors[open_menu_member].command + step);
        return step_over_barred(commands, step);
    }
    return step_over_barred(commands, 1);
}

/* Commands in a cross: puts the cursor on one of them, unless that one is barred. */
static void try_command(const MemberCommand *commands, u8 command)
{
    u8 *cursor = &menu_cursors[open_menu_member].command;

    if (commands[command].barred || *cursor == command) {
        return;
    }
    *cursor = command;
    sound_asks.hand_moves = true;
}

/* The hand beside the command. */
static void show_hand(const MenuHandPlace *places)
{
    MenuHandPlace place = places[menu_cursors[open_menu_member].command];

    battle_menu_hand = (MenuPointer){ .shown = true, .x = place.x, .y = place.y };
}

/*
 * @routine C1:7CA6 BattleGfxEmptyCommandRecord
 * WHAT IT DOES: Empties the record that the menu fills next: no command, nothing it is done
 * with, no targets. Whose it is stays: a record without a member's number is not yet taken.
 */
static MenuChoice *BattleGfxEmptyCommandRecord(void)
{
    MenuChoice *record = BattleGfxCommandRecord();

    chosen_action = NOTHING;
    record->command = NOTHING;
    record->first = (ChosenAct){ .what = NOTHING, .targets = 0 };
    record->second = (ChosenAct){ .what = NOTHING, .targets = 0 };
    return record;
}

/* The member's number goes into the record: the battle takes it from there, and the menu closes. */
void menu_order_given(void)
{
    BattleGfxCommandRecord()->member = open_menu_member;
    command_records_filled++;
    menu_close_asked = true;
}

/*
 * @routine C1:7CDE BattleGfxOpenTwoSpells
 * WHAT IT DOES: The command for two spells in a turn was chosen: opens the spell list for it.
 */
static void BattleGfxOpenTwoSpells(void)
{
    two_targets_wanted = true;
    BattleGfxListSpells();
}

/*
 * @routine C1:7CC5 BattleGfxChooseCommand
 * @routine C1:84A8 BattleGfxPlaceOfCommand
 * WHAT IT DOES: The player has chosen a command: opens what it needs, a list, a target or an
 * input of its own.
 */
static void BattleGfxChooseCommand(const MemberCommand *commands)
{
    static void (*const openings[COMMANDS_OF_PLAYERS])(void) = {
        [COMMAND_FIGHT] = BattleGfxOpenFightTargets,
        [COMMAND_ITEM] = BattleGfxListItems,
        [COMMAND_MAGIC] = BattleGfxListSpells,
        [COMMAND_MORPH] = BattleGfxOpenTargets,
        [COMMAND_REVERT] = BattleGfxOpenTargets,
        [COMMAND_STEAL] = BattleGfxOpenTargets,
        [COMMAND_CAPTURE] = BattleGfxOpenTargets,
        [COMMAND_SWORDTECH] = BattleGfxStepOpenSwdTech,
        [COMMAND_THROW] = BattleGfxListThrow,
        [COMMAND_TOOLS] = BattleGfxListTools,
        [COMMAND_BLITZ] = BattleGfxOpenBlitzInput,
        [COMMAND_RUNIC] = BattleGfxOpenTargets,
        [COMMAND_LORE] = BattleGfxListLore,
        [COMMAND_SKETCH] = BattleGfxOpenTargets,
        [COMMAND_CONTROL] = BattleGfxOpenTargets,
        [COMMAND_SLOT] = BattleGfxListSlots,
        [COMMAND_RAGE] = BattleGfxListRage,
        [COMMAND_LEAP] = BattleGfxOpenTargets,
        [COMMAND_MIMIC] = BattleGfxOpenTargets,
        [COMMAND_DANCE] = BattleGfxListDance,
        [COMMAND_ROW] = BattleGfxStepOpenRow,
        [COMMAND_DEFEND] = BattleGfxStepOpenDefend,
        [COMMAND_JUMP] = BattleGfxOpenTargets,
        [COMMAND_X_MAGIC] = BattleGfxOpenTwoSpells,
        [COMMAND_COIN_TOSS] = BattleGfxOpenTargets,
        [COMMAND_SUMMON] = BattleGfxOpenTargets,
        [COMMAND_HEALTH] = BattleGfxOpenTargets,
        [COMMAND_SHOCK] = BattleGfxOpenTargets,
        [COMMAND_POSSESS] = BattleGfxOpenTargets,
        [COMMAND_MAGITEK] = BattleGfxListMagitek,
    };
    const MemberCommand *chosen = &commands[menu_cursors[open_menu_member].command];

    sound_asks.chosen = true;
    battle_menu_open = true;
    BattleGfxEmptyCommandRecord()->command = chosen->command;
    target_aim = chosen->aim;
    openings[chosen->command]();
}

/* Opens the window of Row or of Defend. */
static void open_side_window(void (*open)(void))
{
    sound_asks.hand_moves = true;
    BattleGfxEmptyCommandRecord();
    open();
}

/* The menu is left for that of another member. */
static void leave_menu(MenuLeft how)
{
    sound_asks.hand_moves = true;
    menu_close_asked = true;
    menu_left_how = how;
}

/* The attacks of the monster he controls. */
static void control_menu(void)
{
    const MemberCommand *attacks = controlled_attacks[open_menu_member];
    bool any = step_in_column(attacks);

    if (any && (buttons.repeating & BUTTON_A)) {
        const MemberCommand *chosen = &attacks[menu_cursors[open_menu_member].command];

        sound_asks.chosen = true;
        BattleGfxEmptyCommandRecord()->command = COMMAND_CONTROL;
        target_aim = chosen->aim;
        chosen_action = chosen->command;
        if (BattleMenuHasMagic(menu_cursors[open_menu_member].command)) {
            battle_menu_open = true;
            BattleGfxListSpells();
            return;
        }
        BattleGfxOpenTargets();
        return;
    }
    show_hand(control_hand_places);
}

/* The commands one below the other: left and right open the windows of Row and Defend. */
static void window_menu(void)
{
    const MemberCommand *commands = member_commands[open_menu_member];
    bool any = step_in_column(commands);

    if (any && (buttons.repeating & BUTTON_A)) {
        BattleGfxChooseCommand(commands);
    } else if ((buttons.repeating & BUTTONS_DIRECTIONS) == BUTTON_LEFT) {
        open_side_window(BattleGfxStepOpenRow);
    } else if ((buttons.repeating & BUTTONS_DIRECTIONS) == BUTTON_RIGHT) {
        open_side_window(BattleGfxStepOpenDefend);
    } else {
        show_hand(command_hand_places);
    }
}

/* The commands in a cross: each direction is one of them, L and R open the two windows. */
static void cross_menu(void)
{
    enum { AT_TOP, AT_LEFT, AT_RIGHT, AT_BOTTOM };
    const MemberCommand *commands = member_commands[open_menu_member];
    bool any = step_over_barred(commands, 1);

    if (buttons.repeating & BUTTON_UP) {
        try_command(commands, AT_TOP);
    }
    if (buttons.repeating & BUTTON_DOWN) {
        try_command(commands, AT_BOTTOM);
    }
    if (buttons.repeating & BUTTON_LEFT) {
        try_command(commands, AT_LEFT);
    }
    if (buttons.repeating & BUTTON_RIGHT) {
        try_command(commands, AT_RIGHT);
    }

    if ((buttons.repeating & (BUTTON_L | BUTTON_R)) == BUTTON_L) {
        open_side_window(BattleGfxStepOpenRow);
    } else if ((buttons.repeating & (BUTTON_L | BUTTON_R)) == BUTTON_R) {
        open_side_window(BattleGfxStepOpenDefend);
    } else if (any && (buttons.repeating & BUTTON_A)) {
        BattleGfxChooseCommand(commands);
    } else {
        show_hand(cross_hand_places);
    }
}

/*
 * @routine C1:7A8F BattleGfxCommandMenu
 * WHAT IT DOES: One frame of the command menu: moves the hand, chooses a command, opens the Row
 * and Defend windows, or hands the turn to another member with X or Y.
 */
void BattleGfxCommandMenu(void)
{
    battle_menu_open = false;
    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = MENU_STEP_CLOSE_COMMANDS;
        return;
    }
    two_targets_wanted = false;
    first_target_taken = false;
    if ((buttons.repeating & BUTTONS_FIRST) == BUTTON_X) {
        leave_menu(MENU_LEFT_FOR_NEXT);
    } else if ((buttons.repeating & BUTTONS_SECOND) == BUTTON_Y) {
        leave_menu(MENU_LEFT_FOR_BEFORE);
    } else if (menu_controls_enemy[open_menu_member]) {
        control_menu();
    } else if (command_menu_short) {
        cross_menu();
    } else {
        window_menu();
    }
}

/* What sets the Row window and the Defend window apart. */
typedef struct SideWindow {
    BattleMenuStep closing;
    BattleCommand command;
    Buttons shoulder;                   /* holds it open when the commands stand in a cross */
    Buttons back;                       /* the direction that leads back to the commands */
    u8 cross_x, window_x;               /* where the hand stands */
} SideWindow;

/* One frame of either window: A takes the command, B or the way back closes it. */
static void run_side_window(const SideWindow *window)
{
    enum { CROSS_Y = 0xA0 };
    bool stays;

    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = (u8)window->closing;
        return;
    }
    if (buttons.repeating & BUTTON_A) {
        sound_asks.hand_moves = true;
        BattleGfxCommandRecord()->command = (u8)window->command;
        menu_order_given();
        return;
    }
    if (command_menu_short) {
        stays = (buttons.held & (BUTTON_L | BUTTON_R)) == window->shoulder;
    } else {
        stays = !(buttons.pressed & BUTTON_B) && (buttons.pressed & BUTTONS_SECOND) != window->back;
    }
    if (!stays) {
        sound_asks.hand_moves = true;
        menu_step_now(window->closing);
        return;
    }
    battle_menu_hand.shown = true;
    if (command_menu_short) {
        battle_menu_hand.x = window->cross_x;
        battle_menu_hand.y = CROSS_Y;
    } else {
        battle_menu_hand.x = window->window_x;
        battle_menu_hand.y = command_hand_places[menu_cursors[open_menu_member].command].y;
    }
}

/*
 * @routine C1:7E02 BattleGfxDefendWindow
 * WHAT IT DOES: One frame of the Defend window, at the right of the commands. A gives the
 * command. It closes by B or left, or with the commands in a cross as soon as R alone is no
 * longer held.
 */
void BattleGfxDefendWindow(void)
{
    static const SideWindow defend = { MENU_STEP_CLOSE_DEFEND, COMMAND_DEFEND, BUTTON_R, BUTTON_LEFT, 0x70, 0x38 };

    run_side_window(&defend);
}

/*
 * @routine C1:7E70 BattleGfxRowWindow
 * WHAT IT DOES: One frame of the Row window, at the left of the commands. As the Defend window,
 * with right to go back and L to hold it.
 */
void BattleGfxRowWindow(void)
{
    static const SideWindow row = { MENU_STEP_CLOSE_ROW, COMMAND_ROW, BUTTON_L, BUTTON_RIGHT, 0x10, 0x08 };

    run_side_window(&row);
}
