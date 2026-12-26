/*
 * battle_touch.c: a battle played by touch (input/touch_game.h).
 *
 * What the pad reaches with the hand is touched itself. A finger takes the hand along, and what is under it when it is
 * lifted is chosen; lifted beside everything it chooses nothing.
 *   commands   the command. Who else is ready is touched too, he or his name: then the menu is his. Row and Defend, and
 *              Run for as long as it is held, are buttons (SPOT_ROW and so on)
 *   lists      the entry. A finger that goes up or down takes a long list along, a quick one leaves it rolling, and the
 *              mark beside it can be taken hold of. An item is used at once; one that a finger rests on is carried to
 *              another place
 *   targets    the enemy or the member, or his name. All and One are a button where the command allows both. For whom
 *              nothing can be chosen, a touch on the picture is a yes
 *   the rest   the bar of the sword techniques and the reels stop at a touch; messages go on by one, and one that
 *              waits for it has a button too
 *
 * It leads the menus' own steps: it puts their cursor where the finger is, and adds the button that says yes there to
 * those of the pad. So it is read behind the pad, for the step of the next frame (frame_services.c).
 */
#include "battle/battle.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/pads.h"
#include "input/touch.h"

#include <stdlib.h>

enum { WINDOWS_TOP = 151, WINDOWS_END = 214, LIST_ROWS = 4, HAND_WIDE = 16 };

/* ---- the lists ---- */

typedef struct TouchList {
    ListCursor *cursor;                 /* NULL: this step has no list */
    const u8 *columns;                  /* where the hand stands in each */
    u8 last_column;
    u8 last_top;                        /* 0: it is all in its window */
    s16 right;                          /* its entries end here */
} TouchList;

enum { LIST_RIGHT = 232, COSTS_LEFT = 184 };    /* beside the spells and lores is what they cost */

/* The step that is there, or that a list which slides or is drawn anew goes back to. */
static BattleMenuStep step_there(void)
{
    switch ((BattleMenuStep)menu_steps[0]) {
    case MENU_STEP_SLIDE_DOWN:
    case MENU_STEP_SLIDE_UP:
    case MENU_STEP_REDRAW_ITEMS:
        return (BattleMenuStep)menu_steps[1];
    default:
        return (BattleMenuStep)menu_steps[0];
    }
}

static TouchList list_of(BattleMenuStep step)
{
    MenuCursors *cursors = &menu_cursors[open_menu_member];

    switch (step) {
    case MENU_STEP_SPELLS:
        return (TouchList){ &cursors->spells, spell_hand_columns, VER(1, 2), (u8)BattleGfxSpellListLastTop(),
                            COSTS_LEFT };
    case MENU_STEP_LORES:
        return (TouchList){ &cursors->lores, lore_hand_columns, VER(0, 1), VER(0x14, 0x08), COSTS_LEFT };
    case MENU_STEP_RAGES:
        return (TouchList){ &cursors->rages, rage_hand_columns, 1, 0x7C, LIST_RIGHT };
    case MENU_STEP_ITEMS:
        return (TouchList){ &cursors->items, item_menu_columns, VER(0, 1), VER(0xFC, 0x7C), LIST_RIGHT };
    case MENU_STEP_THROW:
        return (TouchList){ &cursors->throwing, item_menu_columns, VER(0, 1), VER(0xFC, 0x7C), LIST_RIGHT };
    case MENU_STEP_DANCES:
        return (TouchList){ &cursors->dances, dance_hand_columns, 1, 0, LIST_RIGHT };
    case MENU_STEP_MAGITEK:
        return (TouchList){ &cursors->magitek, rage_hand_columns, 1, 0, LIST_RIGHT };
    case MENU_STEP_BLITZES:
        return (TouchList){ &blitz_cursor, rage_hand_columns, 1, 0, LIST_RIGHT };
    case MENU_STEP_TOOLS:
        return (TouchList){ &cursors->tools, tools_hand_columns, 1, 0, LIST_RIGHT };
    default:
        return (TouchList){ 0 };
    }
}

/* ---- what the finger is doing ---- */

typedef struct BattleFinger {
    u8 number;                          /* TouchPoint's */
    bool on;                            /* on the picture */
    bool spent;                         /* it has done what it was for */
    bool placed;                        /* a step has taken it; then `step` and `member` are whose */
    BattleMenuStep step;
    u8 member;
    bool drags;                         /* it takes a list along */
    bool on_bar;                        /* by the mark beside it */
    bool carries;                       /* it has taken hold of an item */
    u8 frames;
    s16 from_column, from_line;         /* where it came down */
    s16 column, line;
    s16 moved;                          /* lines further down than there */
    s16 rows;                           /* the list has been asked to go so far */
} BattleFinger;

static BattleFinger finger;
static u8 taps_seen;                    /* TouchTap's number */
static s16 rows_left;                   /* the list has yet to go */
static bool goes_to_esper;              /* up to the first spell and one further */

/* What is done as soon as its step is there: a button, or a touch on something that belongs to that step. */
typedef struct Later { u8 left; BattleMenuStep step; Buttons button; s16 column, line; } Later; /* left: frames */
static Later later;

void battle_touch_start(void)
{
    finger = (BattleFinger){ .number = touch_point().number };
    taps_seen = touch_tap().number;
    rows_left = 0;
    goes_to_esper = false;
    later = (Later){ 0 };
}

/* As if it had just gone down on the pad. */
static void press(Buttons button)
{
    buttons.pressed |= button;
    buttons.repeating |= button;
}

enum { MOMENT = 60 };

static void press_later(BattleMenuStep step, Buttons button)
{
    later = (Later){ .left = MOMENT, .step = step, .button = button };
}

static void touch_later(BattleMenuStep step, s16 column, s16 line)
{
    later = (Later){ .left = MOMENT, .step = step, .column = column, .line = line };
}

/* ---- figures and names ---- */

typedef struct Figure { bool there, member; u8 number; } Figure;

/* How far a place is from a figure's box; 0: on it. */
static int away_from(s16 middle_x, s16 middle_y, int wide, int high, s16 column, s16 line)
{
    int across = abs(column - middle_x) - wide / 2, down = abs(line - middle_y) - high / 2;

    return (across > 0 ? across : 0) + (down > 0 ? down : 0);
}

static int away_from_member(u8 member, s16 column, s16 line)
{
    enum { WIDE = 16, HIGH = 24 };
    const MemberFigure *figure = &member_figures[member];

    return away_from(figure->middle_x, figure->middle_y, WIDE, HIGH, column, line);
}

/* The last enemy's place is a member's while he stands on their side. */
static int away_from_enemy(u8 enemy, s16 column, s16 line)
{
    const EnemyFigure *figure = &enemy_figures[enemy];

    if (enemy == MONSTERS - 1 && members_turned_round != 0) {
        for (u8 member = 0; member < MEMBERS; member++) {
            if (members_turned_round >> member & 1) {
                return away_from_member(member, column, line);
            }
        }
    }
    if (enemy_is_long_train(enemy) && column > figure->middle_x == (figure->faces_left != figure->mirror_now)) {
        column = figure->middle_x;      /* he goes on beside his picture */
    }
    return away_from(figure->middle_x, figure->middle_y, 8 * figure->width, 8 * figure->height, column, line);
}

/* The member whose line of the party's window this is, NOBODY for none. */
static u8 member_named_at(s16 column, s16 line)
{
    enum { NAMES_LEFT = 112 };

    if (column < NAMES_LEFT || column >= SCREEN_WIDTH || line < LIST_FIRST_LINE
        || line >= LIST_FIRST_LINE + LIST_LINES_SHOWN) {
        return NOBODY;
    }
    for (u8 row = 0; row <= (line - LIST_FIRST_LINE) / LIST_ROW_LINES; row++) {
        if (party_window_order[row] == NOBODY) {
            return NOBODY;
        }
    }
    return party_window_order[(line - LIST_FIRST_LINE) / LIST_ROW_LINES];
}

/* Who is nearest to a place on the picture, of these; nobody if all are far. Of two it is on, the smaller one. */
static Figure figure_at(u8 enemies, u8 members, s16 column, s16 line)
{
    enum { REACH = 16 };
    Figure found = { 0 };
    int least = REACH + 1, least_tiles = 0;

    if (line >= WINDOWS_TOP) {
        return found;
    }
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        int away = away_from_enemy(enemy, column, line);
        int size = enemy_figures[enemy].width * enemy_figures[enemy].height;

        if ((enemies >> enemy & 1) != 0 && (away < least || (away == least && size < least_tiles))) {
            found = (Figure){ .there = true, .number = enemy };
            least = away;
            least_tiles = size;
        }
    }
    for (u8 member = 0; member < MEMBERS; member++) {
        int away = away_from_member(member, column, line);

        if ((members >> member & 1) != 0 && away < least) {
            found = (Figure){ .there = true, .member = true, .number = member };
            least = away;
        }
    }
    return found;
}

/* ---- the commands ---- */

/* The commands that are there, and where the hand stands for each. */
static const MemberCommand *commands_there(const MenuHandPlace **places)
{
    if (menu_controls_enemy[open_menu_member]) {
        *places = control_hand_places;
        return controlled_attacks[open_menu_member];
    }
    *places = command_menu_short ? cross_hand_places : command_hand_places;
    return member_commands[open_menu_member];
}

/* The one a place is on, MENU_COMMANDS for none. */
static u8 command_at(s16 column, s16 line)
{
    enum { TEXT_MIDDLE = 9, WORD_WIDE = 64, MARGIN = 6 };
    const MenuHandPlace *places;
    const MemberCommand *commands = commands_there(&places);
    u8 nearest = MENU_COMMANDS;
    int least = LIST_ROW_LINES;

    for (u8 i = 0; i < MENU_COMMANDS; i++) {
        int down = abs(line - (places[i].y + TEXT_MIDDLE)), from = column - places[i].x;
        bool cross = command_menu_short && !menu_controls_enemy[open_menu_member];
        int wide = cross ? HAND_WIDE + WORD_WIDE / 2 : HAND_WIDE + WORD_WIDE + MARGIN;

        if (commands[i].command != NO_COMMAND && from >= -MARGIN && from < wide && down < least) {
            nearest = i;
            least = down;
        }
    }
    return nearest;
}

static bool may_have_menu(u8 member)
{
    return member != NOBODY && member != open_menu_member && menu_queue_place[member] != NOT_QUEUED;
}

/* The menu goes to another member who waits for his: he comes to the front of the line, and the one who has it goes to
   its end, as X has it. */
static void give_menu_to(u8 member)
{
    for (u8 other = 0; other < MEMBERS; other++) {
        if (other != open_menu_member && other != member && menu_queue_place[other] != NOT_QUEUED) {
            menu_queue_place[other]++;
        }
    }
    menu_queue_place[member] = 0;
    press(BUTTON_X);
}

static void touch_commands(s16 column, s16 line, bool chosen)
{
    const MenuHandPlace *places;
    const MemberCommand *commands = commands_there(&places);
    u8 command = command_at(column, line);
    u8 member = member_named_at(column, line);

    if (command != MENU_COMMANDS) {
        u8 *cursor = &menu_cursors[open_menu_member].command;

        if (commands[command].barred) {
            sound_asks.refused = sound_asks.refused || chosen;
            return;
        }
        if (*cursor != command) {
            *cursor = command;
            sound_asks.hand_moves = true;
        }
        if (chosen) {
            press(BUTTON_A);
        }
        return;
    }
    if (member == NOBODY) {
        Figure figure = figure_at(0, members_targetable(), column, line);

        member = figure.there ? figure.number : NOBODY;
    }
    if (chosen && may_have_menu(member)) {
        give_menu_to(member);
    }
}

/* ---- targets ---- */

/* The column of the cursor's in which somebody stands; TARGET_COLUMNS if he cannot be chosen. */
static u8 column_with(Figure figure)
{
    static const u8 side[2][2] = {
        { COLUMN_ENEMIES, COLUMN_ENEMIES_RIGHT }, { COLUMN_PARTY, COLUMN_PARTY_RIGHT }
    };
    u8 there = figure.member ? members_targetable() : enemies_seen;

    for (u8 i = 0; i < 2; i++) {
        u8 column = side[figure.member][i];

        if (column_masks[column] & there & 1u << figure.number) {
            return column;
        }
    }
    return TARGET_COLUMNS;
}

static bool is_target(Figure figure)
{
    return ((figure.member ? target_members : target_enemies) >> figure.number & 1) != 0;
}

/* He is the only target now. */
static bool choose_one(Figure figure)
{
    u8 column = column_with(figure);
    FoundTarget found = { .bit = (u8)(1u << figure.number), .place = 0 };

    if (column == TARGET_COLUMNS) {
        return false;
    }
    while (found.place < COLUMN_PLACES - 1 && target_columns[column][found.place] != figure.number) {
        found.place++;
    }
    if (figure.member) {
        BattleGfxChooseMember(found, column);
    } else {
        BattleGfxChooseEnemy(found, column);
    }
    return true;
}

/* Whether the cursor may leave the side it is on. */
static bool may_change_sides(void)
{
    return (target_aim & AIM_SELF) == 0;
}

static bool only_columns(void)
{
    return (target_aim & (AIM_MAY_MOVE | AIM_ALL | AIM_SIDE)) == AIM_SIDE;
}

/* Whom a place means, of those the command may be aimed at. */
static Figure target_at(s16 column, s16 line)
{
    bool on_members = target_members != 0, both = may_change_sides() && !only_columns();
    u8 enemies = both || !on_members ? enemies_seen : 0, members = both || on_members ? members_targetable() : 0;
    bool names_there = step_after_targets == MENU_STEP_COMMANDS || step_after_targets == MENU_STEP_CLOSE_TARGET_NAMES;
    u8 named = names_there ? member_named_at(column, line) : NOBODY;

    if (named != NOBODY && (members >> named & 1) != 0) {
        return (Figure){ .there = true, .member = true, .number = named };
    }
    return figure_at(enemies, members, column, line);
}

/* A touch on the windows that are still open behind the choice: it is given up, and what is touched there is chosen. */
static bool goes_back(s16 column, s16 line, bool chosen)
{
    BattleMenuStep before = (BattleMenuStep)step_after_targets;

    if (line < WINDOWS_TOP || before == MENU_STEP_CLOSE_TARGET_NAMES
        || (before == MENU_STEP_COMMANDS && command_at(column, line) == MENU_COMMANDS)) {
        return false;
    }
    if (chosen) {
        press(BUTTON_B);
        touch_later(before, column, line);
    }
    return true;
}

static void touch_targets(s16 column, s16 line, bool chosen)
{
    Figure figure;

    if (target_aim & AIM_GOES_ROUND) {
        if (chosen && line < WINDOWS_TOP) {
            press(BUTTON_A);
        }
        return;
    }
    if (goes_back(column, line, chosen)) {
        return;
    }
    if ((target_aim & AIM_MAY_MOVE) == 0 && !only_columns()) {
        if (chosen) {
            press(BUTTON_A);
        }
        return;
    }
    figure = target_at(column, line);
    if (!figure.there) {
        return;
    }
    if (!is_target(figure) || (!several_targets_chosen && (target_members | target_enemies) == 0)) {
        u8 in = column_with(figure);

        if (in == TARGET_COLUMNS) {
            return;
        }
        if (several_targets_chosen) {
            BattleGfxChooseColumn(in);
        } else if (!choose_one(figure)) {
            return;
        }
        sound_asks.hand_moves = true;
    }
    if (chosen) {
        press(BUTTON_A);
    }
}

/* From a whole group to one of it, and back. */
static void change_group(bool to_all)
{
    if (to_all) {
        BattleGfxChooseColumn(cursor_column);
    } else {
        bool member = target_members != 0;
        u8 group = member ? target_members : target_enemies, first = 0;

        if (group == 0) {
            return;
        }
        while ((group >> first & 1) == 0) {
            first++;
        }
        choose_one((Figure){ .there = true, .member = member, .number = first });
    }
    sound_asks.hand_moves = true;
}

/* ---- lists ---- */

/* An item that is touched is used, not held first. */
static void choose_item(const ListCursor *cursor)
{
    u8 line = (u8)(cursor->top + cursor->row);

    if (!held_item.held) {
        held_item.held = true;
        held_item.from = HELD_FROM_LIST;
        held_item.place = VER(line, (u8)(line * 2 + cursor->column));
    }
    press(BUTTON_A);
}

/* The hand goes to the entry under the finger. False when there is none. */
static bool lead_in_list(const TouchList *list, s16 column, s16 line)
{
    enum { ABOVE = 6 };
    int row = (line - LIST_FIRST_LINE) / LIST_ROW_LINES;
    u8 at = 0;

    if (line < LIST_FIRST_LINE - ABOVE || line > WINDOWS_END || column < 0 || column >= list->right) {
        return false;
    }
    row = line < LIST_FIRST_LINE ? 0 : row >= LIST_ROWS ? LIST_ROWS - 1 : row;
    while (at < list->last_column && column >= list->columns[at + 1]) {
        at++;
    }
    if (list->cursor->row != row || list->cursor->column != at) {
        list->cursor->row = (u8)row;
        list->cursor->column = at;
        sound_asks.hand_moves = true;
    }
    return true;
}

static bool slides(void)
{
    return list_scroll_frames != 0;
}

/* The list goes on by a row. A slide that has just begun is hurried: the step takes what is pressed behind it in the
   same frame (hurry_wanted, menu_list_scroll.c). */
static void roll_list(const TouchList *list)
{
    enum { JUST_BEGUN = 3 };
    bool down = rows_left > 0;
    Buttons way = down ? BUTTON_DOWN : BUTTON_UP;

    if (rows_left == 0) {
        return;
    }
    if (list->last_top == 0 || (list->cursor->top == (down ? list->last_top : 0) && !slides())) {
        rows_left = 0;
        return;
    }
    if (slides() && list_scroll_frames != JUST_BEGUN && list_scroll_frames != 1) {
        return;
    }
    if (list_scroll_frames == JUST_BEGUN) {
        buttons.held |= BUTTON_R;
        buttons.bare = (Buttons)((buttons.bare & ~BUTTONS_DIRECTIONS) | way);
    }
    list->cursor->row = down ? LIST_ROWS - 1 : 0;
    buttons.repeating = (Buttons)((buttons.repeating & ~BUTTONS_DIRECTIONS) | way);
    rows_left = (s16)(rows_left + (down ? -1 : 1));
}

/* The list goes to where the mark is under the finger. All rows that are seen come in anew behind a jump. */
static void drag_bar(const TouchList *list)
{
    enum { MARK_MIDDLE = 6 };
    int below = finger.line - LIST_FIRST_LINE - MARK_MIDDLE, way = LIST_LINES_SHOWN - 2 * MARK_MIDDLE;
    int top = below <= 0 ? 0 : (below * list->last_top + way / 2) / way, far;

    top = top > list->last_top ? list->last_top : top;
    far = top - list->cursor->top;
    if (!slides() && menu_steps[0] != MENU_STEP_REDRAW_ITEMS && abs(far) > LIST_RING_ROWS) {
        list->cursor->top = (u8)(far > 0 ? top - LIST_RING_ROWS : top + LIST_RING_ROWS);
        far = far > 0 ? LIST_RING_ROWS : -LIST_RING_ROWS;
    }
    rows_left = (s16)far;
}

/* It takes the list along: a row for each it goes itself. Behind a quick one the list rolls on. */
static void drag_list(const TouchList *list, bool lifted)
{
    enum { QUICK = 4, FEW_FRAMES = 20 };
    int far = -finger.moved;

    if (finger.on_bar) {
        drag_bar(list);
        return;
    }
    rows_left = (s16)(rows_left + far / LIST_ROW_LINES - finger.rows);
    finger.rows = (s16)(far / LIST_ROW_LINES);
    if (lifted && finger.frames <= FEW_FRAMES && abs(far) >= QUICK * finger.frames) {
        rows_left = (s16)(rows_left + 2 * far / finger.frames);
    }
}

/* An item is carried: at the list's upper and lower edge it goes on. Where it is lifted the two change places, and on
   its own place, or beside the list, it is let go. */
static void carry_item(const TouchList *list, bool lifted)
{
    enum { FRAMES_A_ROW = 8 };
    int way = finger.line < LIST_FIRST_LINE ? -1 : finger.line >= LIST_FIRST_LINE + LIST_LINES_SHOWN ? 1 : 0;
    u8 line = 0;

    if (!lifted) {
        if (way != 0 && battle_frames % FRAMES_A_ROW == 0) {
            rows_left = (s16)way;
        } else if (way == 0 && !slides()) {
            lead_in_list(list, finger.column, finger.line);
        }
        return;
    }
    rows_left = 0;
    if (slides()) {
        finger.on = true;               /* until the row is there */
        return;
    }
    if (way != 0 || !lead_in_list(list, finger.column, finger.line)) {
        press(BUTTON_B);
        return;
    }
    line = (u8)(list->cursor->top + list->cursor->row);
    press(held_item.place == VER(line, (u8)(line * 2 + list->cursor->column)) ? BUTTON_B : BUTTON_A);
}

static void choose_in_list(BattleMenuStep step, const TouchList *list)
{
    if (step == MENU_STEP_ITEMS) {
        choose_item(list->cursor);
    } else {
        press(BUTTON_A);
    }
}

static void touch_list(BattleMenuStep step, const TouchList *list, bool lifted)
{
    enum { BEGINS = 7, CARRIES_AFTER = 24, BAR_LEFT = 232 };
    bool moves = abs(finger.moved) >= BEGINS;

    if (finger.carries) {
        carry_item(list, lifted);
        return;
    }
    if (list->last_top != 0 && finger.frames == 1 && finger.column >= BAR_LEFT && finger.column < SCREEN_WIDTH
        && finger.line >= WINDOWS_TOP) {
        finger.drags = true;
        finger.on_bar = true;
    }
    if (!finger.drags && list->last_top != 0 && moves && finger.from_line >= WINDOWS_TOP) {
        finger.drags = true;
    }
    if (finger.drags) {
        drag_list(list, lifted);
        return;
    }
    if (slides() || !lead_in_list(list, finger.column, finger.line)) {
        return;
    }
    if (lifted) {
        choose_in_list(step, list);
    } else if (step == MENU_STEP_ITEMS && finger.frames == CARRIES_AFTER && !held_item.held) {
        finger.carries = true;
        press(BUTTON_A);
    }
}

/* The two hands above the items: what is in one is held, and the list shows what goes with the other. */
static void touch_hands(s16 column, s16 line, bool chosen)
{
    enum { TOP = LIST_FIRST_LINE - 6, BOTTOM = 200 };
    u8 hand = column >= hand_menu_columns[1] ? 1 : 0;

    if (line < TOP) {
        return;
    }
    if (line >= BOTTOM) {
        if (chosen) {
            press(BUTTON_DOWN);
        }
        return;
    }
    if (menu_cursors[open_menu_member].items.column != hand) {
        menu_cursors[open_menu_member].items.column = hand;
        sound_asks.hand_moves = true;
    }
    if (chosen) {
        press(BUTTON_A);
        if (!hands_locked[open_menu_member]) {
            press_later(MENU_STEP_HANDS, BUTTON_DOWN);
        }
    }
}

/* ---- a step and a touch ---- */

/* The finger is at a place now; `chosen`: it has been lifted there. */
static void touch_step(BattleMenuStep step, s16 column, s16 line, bool chosen)
{
    enum { UNDER_ESPER = 188 };
    TouchList list = list_of(step);

    if (list.cursor != NULL) {
        if (!slides() && lead_in_list(&list, column, line) && chosen) {
            choose_in_list(step, &list);
        }
        return;
    }
    switch (step) {
    case MENU_STEP_COMMANDS:
        touch_commands(column, line, chosen);
        break;
    case MENU_STEP_CHOOSE_TARGET:
        touch_targets(column, line, chosen);
        break;
    case MENU_STEP_HANDS:
        touch_hands(column, line, chosen);
        break;
    case MENU_STEP_ESPER:
        if (chosen && line >= WINDOWS_TOP) {
            press(line < UNDER_ESPER ? BUTTON_A : BUTTON_DOWN);
        }
        break;
    case MENU_STEP_ROW:
    case MENU_STEP_DEFEND:
        if (chosen) {
            press(line >= WINDOWS_TOP ? BUTTON_A : BUTTON_B);
        }
        break;
    default:
        break;
    }
}

/* No menu is open, or one that stops at a touch: the finger counts as it comes down. */
static void touch_at_once(BattleMenuStep step)
{
    enum { AGAIN_AFTER = 30, AGAIN = 6 };
    bool held_on = finger.frames >= AGAIN_AFTER && finger.frames % AGAIN == 0;

    if (step == MENU_STEP_NOTHING) {
        if (finger.frames == 1 || held_on) {
            press(BUTTON_A);            /* a message goes on */
        }
    } else if (finger.frames == 1 && finger.line >= WINDOWS_TOP) {
        press(BUTTON_A);
    }
}

/* ---- the buttons beside the windows ---- */

static bool may_run(void)
{
    return !battle_record.no_running && !battle_marks.no_running && !running_forbidden && !battle_held
        && !battle_opening && !after_win_begun;
}

static u32 target_spots(void)
{
    if (target_aim & AIM_GOES_ROUND) {
        return SPOT_BIT(SPOT_BACK) | SPOT_BIT(SPOT_STOP);
    }
    if ((target_aim & AIM_MAY_MOVE) != 0 && several_targets_chosen) {
        return SPOT_BIT(SPOT_BACK) | SPOT_BIT(SPOT_ONE);
    }
    if ((target_aim & AIM_MAY_MOVE) != 0 && (target_aim & AIM_ONE_OR_SIDE) != 0) {
        return SPOT_BIT(SPOT_BACK) | SPOT_BIT(SPOT_ALL);
    }
    return SPOT_BIT(SPOT_BACK);
}

/* What there is beside a step's windows. False for one on the way to another: then all stays as it is. */
static bool step_spots(BattleMenuStep step, u64 *spots)
{
    *spots = SPOT_BIT(SPOT_BACK);
    switch (step) {
    case MENU_STEP_NOTHING:
        *spots = 0;
        return true;
    case MENU_STEP_COMMANDS:
        *spots = menu_controls_enemy[open_menu_member] ? 0 : SPOT_BIT(SPOT_ROW) | SPOT_BIT(SPOT_DEFEND);
        return true;
    case MENU_STEP_SPELLS:
        if (!two_targets_wanted && !BattleGfxEsperOfMember()->barred) {
            *spots |= SPOT_BIT(SPOT_ESPER);
        }
        return true;
    case MENU_STEP_ITEMS:
        if (!hands_locked[open_menu_member]) {
            *spots |= SPOT_BIT(SPOT_HANDS);
        }
        return true;
    case MENU_STEP_SWORDTECH:
        *spots |= SPOT_BIT(SPOT_STRIKE);
        return true;
    case MENU_STEP_SLOTS:
        *spots = slot_reels_stand() ? SPOT_BIT(SPOT_DONE)
            : SPOT_BIT(SPOT_STOP) | (slot_reels_asked() ? 0 : SPOT_BIT(SPOT_BACK));
        return true;
    case MENU_STEP_CHOOSE_TARGET:
        *spots = target_spots();
        return true;
    case MENU_STEP_HANDS:
    case MENU_STEP_ESPER:
    case MENU_STEP_ROW:
    case MENU_STEP_DEFEND:
        return true;
    default:
        return list_of(step).cursor != NULL;
    }
}

static u64 spots_shown;

/* Whose menu is open, else the first who is there: he is on the buttons. */
static TouchFigure figure_shown(void)
{
    u8 member = menu_open && open_menu_member < MEMBERS ? open_menu_member : 0;

    while (member < MEMBERS && member_looks[member].character == NOBODY) {
        member++;
    }
    if (member == MEMBERS || member_looks[member].picture >= LOOKS) {
        return (TouchFigure){ 0 };
    }
    return (TouchFigure){ .there = true, .pictures = member_looks[member].picture,
                          .colours = look_colour_set[member_looks[member].picture] };
}

TouchGame BattleTouchGame(void)
{
    u64 spots;

    if (step_spots(step_there(), &spots)) {
        spots_shown = spots;
    }
    if (!menu_open) {
        spots_shown = 0;
    }
    spots = spots_shown;
    if (message_text.waits) {           /* where the others at the right are */
        spots = (spots & SPOT_BIT(SPOT_BACK)) | SPOT_BIT(SPOT_NEXT);
    }
    return (TouchGame){
        .layout = TOUCH_BATTLE, .spots = spots | (may_run() ? SPOT_BIT(SPOT_RUN) : 0), .leader = figure_shown(),
        .reels = step_there() == MENU_STEP_SLOTS
    };
}

/* Up from the first item the list makes way for the two hands; from further down it is drawn from its head first. */
static void open_hands(void)
{
    enum { LINE_UNDER_HANDS = 0xC8 };
    ListCursor *cursor = &menu_cursors[open_menu_member].items;
    bool at_head = cursor->top == 0;

    if (held_item.held && held_item.from == HELD_FROM_LIST) {
        held_item_drop();
    }
    *cursor = (ListCursor){ 0 };
    list_top_line = LINE_UNDER_HANDS;
    sound_asks.hand_moves = true;
    if (at_head) {
        menu_steps[0] = MENU_STEP_OPEN_HANDS;
    } else {
        BattleGfxItemListRedraw(MENU_STEP_OPEN_HANDS);
    }
}

static void tap_back(BattleMenuStep step)
{
    if (step == MENU_STEP_ESPER || (step == MENU_STEP_HANDS && !held_item.held)) {
        press(BUTTON_DOWN);
    } else {
        press(BUTTON_B);
    }
}

/* Row and Defend have windows of their own beside the commands; in the short form L or R opens them. */
static void order_beside(BattleMenuStep window, Buttons way, Buttons short_way)
{
    press(command_menu_short ? short_way : way);
    press_later(window, BUTTON_A);
}

static void tap_spot(TouchSpot spot, BattleMenuStep step)
{
    u64 spots;

    if (!step_spots(step, &spots) || !(spots >> spot & 1) || slides() || menu_steps[0] == MENU_STEP_REDRAW_ITEMS) {
        return;
    }
    rows_left = 0;
    later.left = 0;
    switch (spot) {
    case SPOT_BACK:
        tap_back(step);
        break;
    case SPOT_STRIKE:
    case SPOT_STOP:
    case SPOT_DONE:
        press(BUTTON_A);
        break;
    case SPOT_ALL:
    case SPOT_ONE:
        change_group(spot == SPOT_ALL);
        break;
    case SPOT_ROW:
        order_beside(MENU_STEP_ROW, BUTTON_LEFT, BUTTON_L);
        break;
    case SPOT_DEFEND:
        order_beside(MENU_STEP_DEFEND, BUTTON_RIGHT, BUTTON_R);
        break;
    case SPOT_HANDS:
        open_hands();
        break;
    case SPOT_ESPER:
        goes_to_esper = true;
        break;
    default:
        break;
    }
}

/* ---- once a frame ---- */

/* What the finger is doing now. False when there is none. */
static bool follow_finger(bool *lifted)
{
    TouchPoint now = touch_point();

    if (now.number != finger.number) {
        finger = (BattleFinger){ .number = now.number, .on = true, .from_column = now.column, .from_line = now.line,
                                 .spent = rows_left != 0 };
        rows_left = 0;
        goes_to_esper = false;
        later.left = 0;
    }
    if (now.given_up) {
        finger.on = false;
    }
    if (!finger.on) {
        return false;
    }
    finger.column = now.column;
    finger.line = now.line;
    finger.moved = now.moved;
    finger.on = now.held;
    if (finger.frames != UINT8_MAX) {
        finger.frames++;
    }
    *lifted = !now.held;
    return !finger.spent;
}

/* A finger belongs to the step it was on first; one that comes down while windows open belongs to the next, if it is
   still there then. */
static bool belongs_to(BattleMenuStep step, bool waits)
{
    if (!waits) {
        return false;
    }
    if (!finger.placed) {
        finger.placed = true;
        finger.step = step;
        finger.member = open_menu_member;
    }
    if (finger.step != step || finger.member != open_menu_member) {
        finger.spent = true;
    }
    return !finger.spent;
}

static void act(BattleMenuStep step, bool lifted)
{
    TouchList list = list_of(step);

    if (step == MENU_STEP_NOTHING || step == MENU_STEP_SWORDTECH || step == MENU_STEP_SLOTS) {
        touch_at_once(step);
    } else if (list.cursor != NULL) {
        touch_list(step, &list, lifted);
    } else {
        touch_step(step, finger.column, finger.line, lifted);
    }
}

static void do_later(BattleMenuStep step)
{
    if (later.left == 0) {
        return;
    }
    later.left--;
    if (step != later.step || slides() || menu_steps[0] == MENU_STEP_REDRAW_ITEMS) {
        return;
    }
    later.left = 0;
    if (later.button != 0) {
        press(later.button);
    } else {
        touch_step(step, later.column, later.line, true);
    }
}

static void roll(BattleMenuStep step)
{
    TouchList list = list_of(step);

    if (goes_to_esper && step != MENU_STEP_SPELLS) {
        goes_to_esper = false;
    }
    if (list.cursor == NULL) {
        rows_left = 0;
        return;
    }
    if (goes_to_esper) {
        rows_left = (s16)-list.cursor->top;
        if (rows_left == 0 && !slides()) {
            list.cursor->row = 0;
            press(BUTTON_UP);
        }
    }
    if (menu_steps[0] != MENU_STEP_REDRAW_ITEMS) {
        roll_list(&list);
    }
}

void BattleTouchRead(void)
{
    BattleMenuStep step = step_there();
    TouchTap tap = touch_tap();
    u64 spots;
    bool lifted = false, there = follow_finger(&lifted), waits = step_spots(step, &spots) && !menu_close_asked;

    if (touch_spot_held(SPOT_RUN) && may_run()) {
        buttons.bare |= BUTTON_L | BUTTON_R;
    }
    if (tap.number != taps_seen) {
        taps_seen = tap.number;
        if (tap.spot == SPOT_NEXT && message_text.waits) {
            press(BUTTON_A);
        } else if (waits) {
            tap_spot(tap.spot, step);
        }
    }
    if (waits) {
        do_later(step);
    }
    if (there && belongs_to(step, waits)) {
        act(step, lifted);              /* what it leaves for later is for a later frame */
    }
    if (waits) {
        roll(step);
    }
}
