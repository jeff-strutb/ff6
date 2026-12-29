/* target_choose.c: choosing whom a command is for: buttons, the cursor that goes round by itself, the order. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"

#include <string.h>

u8 target_aim;
u8 target_members, target_enemies;
bool several_targets_chosen;
bool first_target_taken;
u8 column_masks[TARGET_COLUMNS];
u8 cursor_column, cursor_place;
u8 step_after_targets;

/* The cursor that goes round by itself. */
static bool round_slowing;              /* $62B1: he has been told to stop */
static bool round_resting;              /* $62B4: he rests where he stopped */
static u8 round_count;                  /* $62B2: slow steps still to go, then frames of rest */
static u8 round_figure;                 /* $62B3: whom he is on: eight places for enemies, then eight for members */

void target_round_start(void)
{
    round_slowing = false;
    round_resting = false;
    round_count = 0;
}

void BattleGfxTargetsStart(void)
{
    target_aim = 0;
    target_members = 0;
    target_enemies = 0;
    several_targets_chosen = false;
    first_target_taken = false;
    memset(column_masks, 0, sizeof column_masks);
    cursor_column = COLUMN_ENEMIES;
    cursor_place = 0;
    step_after_targets = MENU_STEP_NOTHING;
    target_round_start();
    round_figure = 0;
    target_hands_start();
    window_text_start();
    message_text_start();
}

/*
 * @routine C1:6D53 BattleGfxCommandRecord
 * WHAT IT DOES: Finds the command record to fill next.
 */
MenuChoice *BattleGfxCommandRecord(void)
{
    return &menu_commands[command_records_filled % MENU_CHOICES];
}

static bool party_column(u8 column)
{
    return column == COLUMN_PARTY || column == COLUMN_PARTY_RIGHT;
}

/* Chooses everybody of the column the cursor is in. */
static void choose_column(void)
{
    if (party_column(cursor_column)) {
        target_members = members_targetable() & column_masks[cursor_column];
    } else {
        target_enemies = enemies_seen & column_masks[cursor_column];
    }
    several_targets_chosen = true;
}

void BattleGfxChooseColumn(u8 column)
{
    target_members = 0;
    target_enemies = 0;
    cursor_column = column;
    choose_column();
}

void BattleGfxForgetTargets(void)
{
    target_members = 0;
    target_enemies = 0;
    several_targets_chosen = false;
    menu_steps[0] = step_after_targets;
}

static void give_up(void)
{
    BattleGfxForgetTargets();
    first_target_taken = false;
}

/* Whom the choice names, among the battlers. A member who stands on the enemies' side has the place of one of them. */
static BattlerSet chosen_targets(void)
{
    u8 members = target_members;
    u8 enemies = target_enemies;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if (member_as_enemy[enemy] != NOBODY && (enemies >> enemy & 1) != 0) {
            members |= (u8)(1u << member_as_enemy[enemy]);
            enemies &= (u8)~(1u << enemy);
        }
    }
    return battlers_from(members, enemies);
}

/* Takes one away from an item's entry; the last one leaves it empty. */
static void use_up(BattleItem *entry)
{
    if (entry->count >= 2) {
        entry->count--;
    } else {
        *entry = (BattleItem){ .item = NOTHING, .flags = BATTLE_ITEM_NOT_USED };
    }
}

/*
 * @routine C1:7093 BattleGfxStoreCommand
 * WHAT IT DOES: Puts the finished choice into the command record, and takes a used or thrown item out of the member's
 * hand or the battle's bag. The member's number goes in last, and not yet when a second target is still to come: the
 * battle takes the command by it.
 */
static void BattleGfxStoreCommand(void)
{
    MenuChoice *record = BattleGfxCommandRecord();
    ChosenAct act = { .what = chosen_action, .targets = chosen_targets() };

    if (first_target_taken) {
        record->second = act;
        record->member = open_menu_member;
        return;
    }
    record->first = act;
    if (!two_targets_wanted) {
        record->member = open_menu_member;
    }

    if (record->command != COMMAND_ITEM && record->command != COMMAND_THROW) {
        return;
    }
    if (item_from_hand) {
        use_up(&hand_items[menu_cursors[open_menu_member].items.column & 1][open_menu_member]);
        return;
    }
    for (u16 place = 0; place < BAG_PLACES; place++) {
        if (battle_items[place].item == act.what) {
            use_up(&battle_items[place]);
            return;
        }
    }
}

/* The choice is made. When two are wanted the menu goes on for the second after the first. */
static void take_choice(void)
{
    BattleGfxStoreCommand();
    BattleGfxForgetTargets();
    if (two_targets_wanted && !first_target_taken) {
        first_target_taken = true;
        return;
    }
    menu_close_asked = true;
    command_records_filled++;
}

typedef enum { ROUND_GOES_ON, ROUND_STOPS, ROUND_IS_OVER } RoundStep;

/* The cursor goes round by itself, from figure to figure over both sides: a step every fourth frame, every eighth once
   he slows down; at last he rests. */
static RoundStep go_round(void)
{
    enum { FRAMES_OF_REST = 32, PLACES = 8 };

    if (round_resting) {
        round_count--;
        return round_count != 0 ? ROUND_GOES_ON : ROUND_IS_OVER;
    }
    if (battle_frames % (round_slowing ? 8 : 4) != 0) {
        return ROUND_GOES_ON;
    }
    if (round_slowing) {
        round_count--;
        if (round_count == 0) {
            round_resting = true;
            round_count = FRAMES_OF_REST;
            several_targets_chosen = true;      /* so the hand blinks */
            return ROUND_STOPS;
        }
    }

    for (;;) {
        u8 bit;

        sound_asks.hand_moves = true;
        round_figure = (round_figure + 1) % (2 * PLACES);
        bit = (u8)(1u << round_figure % PLACES);
        if (round_figure >= PLACES) {
            if ((members_targetable() & bit) != 0) {
                target_members = bit;
                target_enemies = 0;
                return ROUND_GOES_ON;
            }
        } else if ((enemies_seen & bit) != 0) {
            target_enemies = bit;
            target_members = 0;
            return ROUND_GOES_ON;
        }
    }
}

/*
 * @routine C1:6D6D BattleGfxCanChooseGroup
 * WHAT IT DOES: Tells whether a column has anybody who can be chosen. (The original asked only whether his side has.)
 */
static bool BattleGfxCanChooseGroup(u8 column)
{
    return (column_masks[column] & (party_column(column) ? members_targetable() : enemies_seen)) != 0;
}

/* Left or right with a command for whole columns: true if the cursor went to the other column of the same side. */
static bool change_column(void)
{
    bool to_left = (buttons.repeating & BUTTON_LEFT) != 0;
    bool on_right = cursor_column == COLUMN_ENEMIES_RIGHT || cursor_column == COLUMN_PARTY_RIGHT;
    u8 other = (cursor_column + 2) % TARGET_COLUMNS;

    if ((buttons.repeating & (BUTTON_LEFT | BUTTON_RIGHT)) == 0) {
        return false;
    }
    sound_asks.hand_moves = true;
    if (to_left != on_right || !BattleGfxCanChooseGroup(other)) {
        return false;
    }
    cursor_column = other;
    return true;
}

/* The player's buttons move the cursor. */
static void steer(void)
{
    enum { DIRECTIONS_AND_BUTTONS_BESIDE = 0xFF00 };
    Buttons shoulders = buttons.repeating & (BUTTON_L | BUTTON_R);

    if ((target_aim & (AIM_MAY_MOVE | AIM_ALL | AIM_SIDE)) == AIM_SIDE && change_column()) {
        choose_column();
        return;
    }
    if ((target_aim & AIM_MAY_MOVE) == 0) {
        return;
    }

    if (shoulders == BUTTON_L || shoulders == BUTTON_R) {
        sound_asks.hand_moves = true;
        if ((target_aim & AIM_ONE_OR_SIDE) != 0) {
            choose_column();
            return;
        }
    }

    if ((buttons.repeating & BUTTONS_DIRECTIONS) != 0) {
        sound_asks.hand_moves = true;
    }
    /* A direction counts only alone: not with another, nor with Start, Select, Y or B. */
    switch (buttons.repeating & DIRECTIONS_AND_BUTTONS_BESIDE) {
    case BUTTON_UP:
        BattleGfxTargetUp();
        break;
    case BUTTON_DOWN:
        BattleGfxTargetDown();
        break;
    case BUTTON_LEFT:
        BattleGfxTargetLeft();
        break;
    case BUTTON_RIGHT:
        BattleGfxTargetRight();
        break;
    default:
        break;
    }
}

/*
 * @routine C1:6D8D BattleGfxStepChooseTarget
 * WHAT IT DOES: The menu's step while a target is being chosen, once a frame: moves the cursor, takes the choice or
 * gives it up.
 * HOW: When the menu closes, or nothing that is chosen is there any more, the choice is given up. A command that needs
 * no choice is taken at once. For one whose cursor goes round by itself A only slows it down, for 8 to 15 slow steps;
 * it then rests for 32 frames on where it stopped and is taken, and B does nothing any more.
 */
void BattleGfxStepChooseTarget(void)
{
    enum { LEAST_SLOW_STEPS = 8, MORE_SLOW_STEPS = 8 };
    bool goes_round = (target_aim & AIM_GOES_ROUND) != 0;

    if (menu_close_asked) {
        give_up();
        return;
    }
    if ((target_aim & AIM_AT_ONCE) != 0) {
        take_choice();
        return;
    }
    if ((members_targetable() & target_members) == 0 && (enemies_seen & target_enemies) == 0) {
        give_up();
        return;
    }

    if (goes_round) {
        switch (go_round()) {
        case ROUND_IS_OVER:
            take_choice();
            return;
        case ROUND_STOPS:
            return;
        case ROUND_GOES_ON:
            break;
        }
    } else {
        steer();
    }

    if ((buttons.repeating & BUTTON_A) != 0) {
        sound_asks.chosen = true;
        if (!goes_round) {
            take_choice();
            return;
        }
        if (!round_slowing) {
            round_slowing = true;
            round_count = (u8)(BattleGfxRandom() % MORE_SLOW_STEPS + LEAST_SLOW_STEPS);
        }
    }
    if ((buttons.pressed & BUTTON_B) != 0 && !round_slowing) {
        sound_asks.chosen = true;
        give_up();
    }
}
