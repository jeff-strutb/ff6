/*
 * menu_list_windows.c: the battle menu's lists on the screen, one frame of each: spells, the esper above them, lores,
 * rages, dances, Magitek attacks, Blitzes, things to throw and tools.
 *
 * The frame goes the same way for all: move the cursor, scroll if it left the window, take the entry with A, leave with
 * B, and else show the hand and the mark that says how far the list is scrolled. In the frame in which a scroll begins
 * A and B do not count, for the slide has to run to its end.
 */
#include "battle/battle_rules.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/pads.h"

/* No hand and no mark, unless this frame shows them. True when the menu is asked to close: then `closing` follows. */
static bool list_closes(BattleMenuStep closing)
{
    battle_menu_hand.shown = false;
    list_bar.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = (u8)closing;
        return true;
    }
    return false;
}

/* Moves the cursor, and the list with it when it leaves the window; it stays where it is at the list's ends. */
static void move_and_scroll(ListCursor *cursor, u8 last_column, u8 LAST_TOP, ListDrawer *draw, BattleMenuStep then)
{
    ListCursor moved = *cursor;
    ListScroll scroll = BattleGfxMoveListCursor(&moved, last_column);

    if (scroll != SCROLL_NOT) {
        bool down = scroll == SCROLL_DOWN;

        if (cursor->top == (down ? LAST_TOP : 0)) {
            return;
        }
        sound_asks.hand_moves = true;
        if (down) {
            moved.top++;
            list_scroll_down(draw, moved.top, then);
        } else {
            moved.top--;
            list_scroll_up(draw, moved.top, then);
        }
    }
    *cursor = moved;
}

/* The same for a list that is all in its window. */
static void move_in_window(ListCursor *cursor, u8 last_column)
{
    ListCursor moved = *cursor;

    if (BattleGfxMoveListCursor(&moved, last_column) == SCROLL_NOT) {
        *cursor = moved;
    }
}

/* A and B, in a frame in which no slide begins. */
static bool pressed_a(void)
{
    return list_scroll_frames == 0 && (buttons.repeating & BUTTON_A);
}

static bool pressed_b(void)
{
    return list_scroll_frames == 0 && (buttons.pressed & BUTTON_B);
}

static void leave_list(BattleMenuStep closing)
{
    sound_asks.chosen = true;
    menu_step_now(closing);
}

/* What was chosen goes with the command: whom for. */
static void choose_targets(u8 action, u8 aim)
{
    chosen_action = action;
    target_aim = aim;
    BattleGfxOpenTargets();
}

static void show_hand(const u8 *columns, const ListCursor *cursor)
{
    battle_menu_hand = (MenuPointer){ .shown = true, .x = columns[cursor->column], .y = list_hand_rows[cursor->row] };
}

/* With the three spells more there are three rows more, or two. */
int BattleGfxSpellListLastTop(void)
{
    return bonus_there() ? VER(0x1A, 0x10) : VER(0x17, 0x0E);
}

/*
 * @routine C1:8142 BattleGfxSpellList
 * WHAT IT DOES: One frame of the spell list, for one spell or for two in a turn.
 * HOW: Up from the first row leads to the esper, if the member has one that may be called and
 * this is not the list for two spells. A spell that is aimed at the party goes through the window
 * of its conditions before the target cursor.
 */
void BattleGfxSpellList(void)
{
    const int LAST_COLUMN = VER(1, 2);
    const int LAST_TOP = BattleGfxSpellListLastTop();
    const int LINE_HEIGHT = bonus_there() ? VER(0x0162, 0x0240) : VER(0x0190, 0x0292);
    ListCursor *cursor = &menu_cursors[open_menu_member].spells;
    const SpellListEntry *spell;

    if (list_closes(MENU_STEP_CLOSE_SPELLS)) {
        return;
    }
    if (cursor->top == 0 && cursor->row == 0) {
        ListCursor moved = *cursor;
        ListScroll scroll = BattleGfxMoveListCursor(&moved, LAST_COLUMN);

        if (scroll == SCROLL_UP || scroll == SCROLL_UP_BY_LEFT) {
            if (!two_targets_wanted && !BattleGfxEsperOfMember()->barred) {
                sound_asks.hand_moves = true;
                BattleGfxOpenEsper();
                return;
            }
            if (scroll == SCROLL_UP_BY_LEFT) {
                sound_asks.hand_moves = true;   /* to the last column; up stays where it is */
            }
        }
        *cursor = moved;
    } else {
        move_and_scroll(cursor, LAST_COLUMN, LAST_TOP, BattleGfxDrawSpellRow, MENU_STEP_SPELLS);
    }

    spell = BattleGfxPlaceOfSpell();
    if (pressed_a()) {
        if (spell->barred) {
            sound_asks.refused = true;
        } else {
            sound_asks.chosen = true;
            BattleGfxCommandRecord()->command = two_targets_wanted ? COMMAND_X_MAGIC : COMMAND_MAGIC;
            target_list_behind = BEHIND_NAMES_SPELLS;
            if (spell->aim & AIM_OTHER_SIDE) {
                choose_targets(spell->spell, spell->aim);
            } else {
                chosen_action = spell->spell;
                target_aim = spell->aim;
                BattleGfxStepOpenTargetNames();
            }
            return;
        }
    }
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_SPELLS);
        return;
    }
    cost_shown = spell->cost;
    BattleGfxPlaceListBar(cursor->top, LAST_TOP, LINE_HEIGHT);
    show_hand(spell_hand_columns, cursor);
}

/*
 * @routine C1:82B0 BattleGfxEsperWindow
 * WHAT IT DOES: One frame of the esper's own row above the spell list.
 * HOW: Down or right leads back to the spells, right to the first column. A gives the Summon
 * command with the esper and goes to the target cursor.
 */
void BattleGfxEsperWindow(void)
{
    enum { HAND_X = 0x38, HAND_Y = 0xA8 };

    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = MENU_STEP_CLOSE_ESPER;
        return;
    }
    if (buttons.repeating & (BUTTON_DOWN | BUTTON_RIGHT)) {
        sound_asks.hand_moves = true;
        if (buttons.repeating & BUTTON_RIGHT) {
            menu_cursors[open_menu_member].spells.column = 0;
        }
        menu_step_now(MENU_STEP_CLOSE_ESPER);
        return;
    }
    if (buttons.repeating & BUTTON_A) {
        const SpellListEntry *esper = BattleGfxEsperOfMember();

        if (!esper->barred) {
            sound_asks.chosen = true;
            BattleGfxCommandRecord()->command = COMMAND_SUMMON;
            choose_targets(esper->spell, esper->aim);
            return;
        }
        sound_asks.refused = true;
    }
    battle_menu_hand = (MenuPointer){ .shown = true, .x = HAND_X, .y = HAND_Y };
}

/*
 * @routine C1:8305 BattleGfxLoreList
 * WHAT IT DOES: One frame of the Lore list: one column in English, two in Japanese.
 */
void BattleGfxLoreList(void)
{
    const int LAST_TOP = VER(0x14, 0x08);
    const int LINE_HEIGHT = VER(0x01CD, 0x0480);
    ListCursor *cursor = &menu_cursors[open_menu_member].lores;
    const SpellListEntry *lore;

    if (list_closes(MENU_STEP_CLOSE_LORES)) {
        return;
    }
    move_and_scroll(cursor, VER(0, 1), LAST_TOP, BattleGfxDrawLoreRow, MENU_STEP_LORES);

    lore = BattleGfxPlaceOfLore();
    if (pressed_a()) {
        if (!lore->barred) {
            sound_asks.chosen = true;
            choose_targets(lore->spell, lore->aim);
            return;
        }
        sound_asks.refused = true;
    }
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_LORES);
        return;
    }
    cost_shown = lore->cost;
    BattleGfxPlaceListBar(cursor->top, LAST_TOP, LINE_HEIGHT);
    show_hand(lore_hand_columns, cursor);
}

/*
 * @routine C1:84C3 BattleGfxRageList
 * WHAT IT DOES: One frame of the Rage list, two columns and 128 rows. An empty place is refused.
 * The rage is aimed at the one who acts.
 */
void BattleGfxRageList(void)
{
    enum { LAST_TOP = 0x7C, LINE_HEIGHT = 0x004B };
    ListCursor *cursor = &menu_cursors[open_menu_member].rages;

    if (list_closes(MENU_STEP_CLOSE_RAGES)) {
        return;
    }
    move_and_scroll(cursor, 1, LAST_TOP, BattleGfxDrawRageRow, MENU_STEP_RAGES);

    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_RAGES);
        return;
    }
    if (pressed_a()) {
        u16 rage = rage_list[BattleGfxPlaceOfRage()];

        if (rage != NO_RAGE) {
            sound_asks.chosen = true;
            choose_targets((u8)rage, AIM_SELF);
            return;
        }
        sound_asks.refused = true;
    }
    BattleGfxPlaceListBar(cursor->top, LAST_TOP, LINE_HEIGHT);
    show_hand(rage_hand_columns, cursor);
}

/*
 * @routine C1:85B1 BattleGfxDanceList
 * @routine C1:85C2 BattleGfxDanceListFrame
 * WHAT IT DOES: One frame of the Dance list, two columns and four rows. A dance not learned is
 * refused. The dance is aimed at the one who acts.
 */
void BattleGfxDanceList(void)
{
    ListCursor *cursor = &menu_cursors[open_menu_member].dances;

    if (list_closes(MENU_STEP_CLOSE_DANCES)) {
        return;
    }
    move_in_window(cursor, 1);
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_DANCES);
        return;
    }
    if (pressed_a()) {
        u8 dance = dance_list[BattleGfxPlaceOfDance()];

        if (dance != NOTHING) {
            sound_asks.chosen = true;
            choose_targets(dance, AIM_SELF);
            return;
        }
        sound_asks.refused = true;
    }
    show_hand(dance_hand_columns, cursor);
}

/*
 * @routine C1:8622 BattleGfxMagitekList
 * WHAT IT DOES: One frame of the list of Magitek attacks, two columns and four rows. A gap in the
 * list is refused.
 */
void BattleGfxMagitekList(void)
{
    ListCursor *cursor = &menu_cursors[open_menu_member].magitek;

    if (list_closes(MENU_STEP_CLOSE_MAGITEK)) {
        return;
    }
    move_in_window(cursor, 1);
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_MAGITEK);
        return;
    }
    if (pressed_a()) {
        u8 place = BattleGfxPlaceOfMagitek();
        u8 attack = magitek_attacks_of(open_menu_member)[place];

        if (attack != NOTHING) {
            sound_asks.chosen = true;
            choose_targets(attack, magitek_targeting[place]);
            return;
        }
        sound_asks.refused = true;
    }
    show_hand(rage_hand_columns, cursor);
}

ListCursor blitz_cursor;

/*
 * WHAT IT DOES: One frame of the list of Blitzes, two columns and four rows. The chosen one is the order, as if its
 * buttons had been entered. An empty place is refused.
 */
void BattleGfxBlitzList(void)
{
    if (list_closes(MENU_STEP_CLOSE_BLITZES)) {
        return;
    }
    move_in_window(&blitz_cursor, 1);
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_BLITZES);
        return;
    }
    if (pressed_a()) {
        u8 blitz = BattleGfxBlitzAt((u8)(2 * blitz_cursor.row + blitz_cursor.column));

        if (blitz != NOTHING) {
            sound_asks.chosen = true;
            blitz_entered = blitz;
            BattleGfxCommandRecord()->first = (ChosenAct){
                .what = blitz, .targets = battlers_from((u8)(1u << open_menu_member), 0)
            };
            menu_order_given();
            return;
        }
        sound_asks.refused = true;
    }
    show_hand(rage_hand_columns, &blitz_cursor);
}

/* A on one of the picked out items. False when there is none, or A is not pressed. */
static bool choose_picked(const PickedItem *picked)
{
    if (!pressed_a()) {
        return false;
    }
    if (picked->item == NOTHING) {
        sound_asks.refused = true;
        return false;
    }
    sound_asks.chosen = true;
    choose_targets(picked->item, picked->aim);
    return true;
}

/*
 * @routine C1:86B2 BattleGfxThrowList
 * WHAT IT DOES: One frame of the list of things to throw: one column in English, two in the
 * Japanese one. An empty place is refused.
 */
void BattleGfxThrowList(void)
{
    const int LAST_TOP = VER(0xFC, 0x7C);
    const int LINE_HEIGHT = VER(0x0025, 0x004B);
    ListCursor *cursor = &menu_cursors[open_menu_member].throwing;

    if (list_closes(MENU_STEP_CLOSE_THROW)) {
        return;
    }
    move_and_scroll(cursor, VER(0, 1), LAST_TOP, BattleGfxDrawThrowRow, MENU_STEP_THROW);
    if (choose_picked(BattleGfxPlaceOfThrow())) {
        return;
    }
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_THROW);
        return;
    }
    BattleGfxPlaceListBar(cursor->top, LAST_TOP, LINE_HEIGHT);
    show_hand(item_menu_columns, cursor);
}

/*
 * @routine C1:879A BattleGfxToolList
 * WHAT IT DOES: One frame of the list of tools, two columns and four rows, which hold all eight.
 * An empty place is refused.
 */
void BattleGfxToolList(void)
{
    ListCursor *cursor = &menu_cursors[open_menu_member].tools;

    if (list_closes(MENU_STEP_CLOSE_TOOLS)) {
        return;
    }
    move_in_window(cursor, 1);
    if (choose_picked(BattleGfxPlaceOfTool())) {
        return;
    }
    if (pressed_b()) {
        leave_list(MENU_STEP_CLOSE_TOOLS);
        return;
    }
    show_hand(tools_hand_columns, cursor);
}
