/* sword_name_drawing.c: the Japanese version's screen for naming a sword technique: what it shows, and its hand. */
#include "menu/menu_gear.h"

#if JP
#include "data/menu_gear_tables.h"
#include "data/menu_items_tables.h"
#include "menu/menu_items.h"

/* The letters' own palette on layer 3, and that of the gauge. */
enum { STRIP_PALETTE = 5, GAUGE_COLOUR = 4 };
enum { LETTER_TILES = 4, SWORD_LETTERS = 2 * SWORD_HALF_LETTERS };
enum { TEXT_COLUMNS = 21, NAME_COLUMNS = 9 };

bool menu_sword_second_half;

/* The technique that is named. */
static u8 technique(void)
{
    return menu_request.operand;
}

/*
 * @routine_jp C3:BF8A MenuSwordTextTiles
 * WHAT IT DOES: Lays out the tiles for the text about the technique: two rows.
 */
static void MenuSwordTextTiles(void)
{
    enum { COLUMN = 35, ROW = 6 };

    MenuTileRow(COLUMN, ROW, TEXT_COLUMNS, LETTERS_3_SWORD_MORE, STRIP_PALETTE);
    MenuTileRow(COLUMN, ROW + 1, TEXT_COLUMNS, LETTERS_3_SWORD_MORE + 1, STRIP_PALETTE);
}

/*
 * @routine_jp C3:BFB3 MenuSwordTextDraw
 * WHAT IT DOES: Draws the text about the technique.
 */
static void MenuSwordTextDraw(void)
{
    const u8 *letters = block(&swordtech_texts, technique()).at;

    MenuLettersClear(&menu_letters_3, LETTERS_3_SWORD_MORE, 2 * TEXT_COLUMNS);
    MenuLettersBegin(&menu_letters_3, LETTERS_3_SWORD_MORE);
    while (*letters != 0) {
        MenuLetterJoin(MenuLetterNext(&letters));
    }
}

/*
 * @routine_jp C3:C00A MenuSwordNameTiles
 * WHAT IT DOES: Lays out the tiles for the technique's name: two rows.
 */
static void MenuSwordNameTiles(void)
{
    enum { COLUMN = 47, ROW = 2 };

    MenuTileRow(COLUMN, ROW, NAME_COLUMNS, LETTERS_3_SWORD, STRIP_PALETTE);
    MenuTileRow(COLUMN, ROW + 1, NAME_COLUMNS, LETTERS_3_SWORD + 1, STRIP_PALETTE);
}

/*
 * @routine_jp C3:C033 MenuSwordNameDraw
 * WHAT IT DOES: Draws the technique's name.
 */
void MenuSwordNameDraw(void)
{
    MenuLettersClear(&menu_letters_3, LETTERS_3_SWORD, 2 * NAME_COLUMNS);
    MenuLettersBegin(&menu_letters_3, LETTERS_3_SWORD);
    for (unsigned n = 0; n < NAME_LETTERS; n++) {
        MenuLetterJoin(LETTER_SET_3 + game.swordtech_names[technique()][n]);
    }
}

/*
 * @routine_jp C3:C07F MenuSwordNameHandData
 * WHAT IT DOES: Gives the hand the layout of the name's six places.
 */
void MenuSwordNameHandData(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_SWORD_NAME]);
}

/*
 * @routine_jp C3:C085 MenuSwordNameHandMove
 * WHAT IT DOES: Moves the hand along the name by the buttons.
 */
void MenuSwordNameHandMove(void)
{
    MenuHandMove();
    MenuSwordNameHandPlace();
}

/*
 * @routine_jp C3:C088 MenuSwordNameHandPlace
 * WHAT IT DOES: Puts the hand on its place in the name.
 */
void MenuSwordNameHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_SWORD_NAME);
}

/*
 * @routine_jp C3:C09F MenuSwordLetterHandData
 * WHAT IT DOES: Gives the hand the layout of the letters: seven across, eight down.
 */
void MenuSwordLetterHandData(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_SWORD_LETTERS]);
}

/*
 * @routine_jp C3:C0A5 MenuSwordLetterHandMove
 * WHAT IT DOES: Moves the hand among the letters by the buttons.
 */
void MenuSwordLetterHandMove(void)
{
    MenuHandMove();
    MenuSwordLetterHandPlace();
}

/*
 * @routine_jp C3:C0A8 MenuSwordLetterHandPlace
 * WHAT IT DOES: Puts the hand beside its letter.
 */
void MenuSwordLetterHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_SWORD_LETTERS);
}

/*
 * @routine_jp C3:C1CA MenuSwordNumberDraw
 * WHAT IT DOES: Writes the heading and the technique's number, 1 to 8.
 */
static void MenuSwordNumberDraw(void)
{
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_SWORD_HEADING, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_1, 10, 2), technique() + 1u, 1, LETTERS_WHITE);
}

/*
 * @routine_jp C3:C1F2 MenuSwordGaugeDraw
 * WHAT IT DOES: Draws the gauge of the sword techniques, filled as far as the one that is named: as many pieces as its
 * number, 0 for the first.
 */
static void MenuSwordGaugeDraw(void)
{
    BuiltText filled = { .length = 0 };

    MenuTextHere(&menu_gear_texts, GEAR_TEXT_SWORD_GAUGE, GAUGE_COLOUR);
    if (technique() == 0) {
        return;
    }
    MenuBuildName(&filled, sword_gauge_pieces, technique());
    MenuText(MENU_PLACE(LAYER_1, 4, 3), filled.letters, GAUGE_COLOUR);
}

/*
 * @routine_jp C3:C25A MenuSwordLetterRow
 * @routine_jp C3:C27C MenuSwordLetterTiles
 * WHAT IT DOES: Lays out the tiles for one row of seven letters.
 * HOW: Each letter has four tiles, which run down its left side and then its right, and is four columns from the next.
 */
static void MenuSwordLetterRow(const SwordLetterRow *row)
{
    enum { LETTERS = 7, COLUMNS_APART = 4 };

    for (unsigned n = 0; n < LETTERS; n++) {
        u16 first = (u16)(row->first_tile + n * LETTER_TILES);
        u8 x = (u8)(row->x + n * COLUMNS_APART);

        MenuTileRow(x, row->y, 2, first, row->palette);
        MenuTileRow(x, (u8)(row->y + 1), 2, first + 1, row->palette);
    }
}

/*
 * @routine_jp C3:C2A5 MenuSwordLettersSend
 * @routine_jp C3:C2DE MenuSwordLetterDraw
 * @routine_jp C3:B466 MenuStepShopOpen
 * WHAT IT DOES: Draws all the letters that can be chosen, both halves, each into four tiles of its own.
 */
static void MenuSwordLettersSend(void)
{
    enum { FIRST_LETTER = 0x80 };

    for (unsigned n = 0; n < SWORD_LETTERS; n++) {
        u16 first = (u16)(n * LETTER_TILES);

        /* cleared one by one: the pen may reach into the next letter's tiles */
        MenuLettersClear(&menu_letters_3, first, LETTER_TILES);
        MenuLettersBegin(&menu_letters_3, first);
        MenuLetterJoin((u16)(LETTER_SET_3 + FIRST_LETTER + n));
    }
}

/*
 * @routine_jp C3:C123 MenuSwordNameScreenDraw
 * WHAT IT DOES: Draws the whole naming screen: three windows, the heading and the technique's number on layer 1, and on
 * layer 3 the letters, the text and the name.
 */
void MenuSwordNameScreenDraw(void)
{
    enum { WINDOWS = 3 };

    for (unsigned n = 0; n < WINDOWS; n++) {
        MenuWindow(&menu_gear_boxes[GEAR_BOXES_SWORD + n]);
    }
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuSwordGaugeDraw();
    MenuSwordNumberDraw();
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    for (unsigned n = 0; n < SWORD_LETTER_ROWS; n++) {
        MenuSwordLetterRow(&sword_letter_rows[n]);
    }
    MenuSwordLettersSend();
    MenuSwordTextTiles();
    MenuSwordTextDraw();
    MenuSwordNameTiles();
    MenuSwordNameDraw();
}

/*
 * @routine_jp C3:C335 MenuSwordPlaceMarkDraw
 * WHAT IT DOES: Draws the second hand on the name while HAND_CHOSEN is set.
 */
static bool MenuSwordPlaceMarkDraw(MenuTask *task)
{
    if (!(menu_hands_shown & HAND_CHOSEN)) {
        return false;
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine_jp C3:C312 MenuSwordPlaceMarkTask
 * @routine_jp C3:C31A MenuSwordPlaceMarkBegin
 * WHAT IT DOES: Task: the second hand on the name.
 */
static bool MenuSwordPlaceMarkTask(MenuTask *task)
{
    if (task->state == 0) {
        menu_hands_shown |= HAND_CHOSEN;
        task->pictures = &menu_gear_pictures;
        task->list = GEAR_PICTURES_SWORD_PLACE;
        task->with_layer = false;
        task->turned = false;
        MenuPicturesBegin(task);
        task->state++;
    }
    return MenuSwordPlaceMarkDraw(task);
}

/*
 * @routine_jp C3:C2F9 MenuSwordPlaceMark
 * WHAT IT DOES: Leaves a second hand on the place of the name that is being changed.
 */
void MenuSwordPlaceMark(void)
{
    MenuTask *task = MenuTaskStart(TASKS_FIGURES, MenuSwordPlaceMarkTask);

    menu_task_place(task, menu_hand.x, menu_hand.y);
}

/*
 * @routine_jp C3:C357 MenuSwordHalfMarkTask
 * @routine_jp C3:C35F MenuSwordHalfMarkBegin
 * @routine_jp C3:C382 MenuSwordHalfMarkDraw
 * WHAT IT DOES: Task: the blinking mark that shows which half of the letters is there. It goes on blinking when the
 * half changes.
 */
bool MenuSwordHalfMarkTask(MenuTask *task)
{
    enum { ACROSS = 120, DOWN = 72 };
    bool begins = task->state == 0;

    task->list = (u16)(GEAR_PICTURES_SWORD_HALVES + (menu_sword_second_half ? 1 : 0));
    if (begins) {
        task->pictures = &menu_gear_pictures;
        task->with_layer = false;
        task->turned = false;
        menu_task_place(task, ACROSS, DOWN);
        MenuPicturesBegin(task);
        task->state++;
    }
    MenuTaskDraw(task);
    return true;
}
#endif
