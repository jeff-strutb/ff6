/* What the screen for naming a character shows: windows, letters, name, portrait and line effects. */
#include "menu/menu_gear.h"
#include "menu/menu_shops.h"

/*
 * @routine C3:66D8 MenuNamePortraitStart
 * WHAT IT DOES: Starts the portrait of the character being named, in the upper left corner.
 */
void MenuNamePortraitStart(void)
{
    enum { PORTRAIT_X = 16, PORTRAIT_Y = 16 };
    MenuTask *task = shops_task_start(TASKS_BEHIND, MenuPortraitTask, PICTURES_PORTRAITS, PORTRAIT_X, PORTRAIT_Y);

    task->pictures = &menu_core_pictures;
    MenuPicturesBegin(task);
}

/*
 * @routine C3:675B MenuNameWrite
 * WHAT IT DOES: Writes the name as it stands on the naming screen.
 */
void MenuNameWrite(void)
{
    MenuNameDraw(MENU_PLACE(LAYER_1, 48, VER(7, 2)), menu_member, LETTERS_WHITE);
}

/*
 * @routine C3:67BF MenuNameLettersDraw
 * WHAT IT DOES: Draws the table of letters: rows of ten, with a gap after the fifth.
 * HOW: Each has two tiles, the upper for a mark. The voiced and half voiced kana of the Japanese version are drawn as
 * the plain ones with their mark; all other letters have none.
 */
static void MenuNameLettersDraw(void)
{
    enum { FIRST_COLUMN = 9, GAP_BEHIND = 5 };
    const int FIRST_ROW = VER(4, 0);
    enum { VOICED = 0x20, HALF_VOICED = 0x49, PLAIN = 0x53, MARK_VOICED = 0x51, MARK_HALF_VOICED = 0x52 };
    TileMap *map = &menu_maps[LAYER_1];
    unsigned n;

    for (n = 0; n < NAME_TABLE_ROWS * NAME_TABLE_COLUMNS; n++) {
        unsigned column = n % NAME_TABLE_COLUMNS;
        u32 x = FIRST_COLUMN + 2 * column + (column >= GAP_BEHIND);
        u32 y = FIRST_ROW + 2 * (n / NAME_TABLE_COLUMNS);
        u8 letter = name_letters[n], mark = LETTER_EMPTY;

        if (letter >= VOICED && letter < HALF_VOICED) {
            mark = MARK_VOICED;
            letter += 0x40;
        } else if (letter >= HALF_VOICED && letter < PLAIN) {
            mark = MARK_HALF_VOICED;
            letter += 0x17;
        }
        map_put(map, x, y, (Cell){ .tile = mark, .palette = LETTERS_WHITE, .priority = 1 });
        map_put(map, x, y + 1, (Cell){ .tile = letter, .palette = LETTERS_WHITE, .priority = 1 });
    }
}

/*
 * @routine C3:6705 MenuNameScreenDraw
 * WHAT IT DOES: Draws the screen for naming a character: windows, the table of letters, the name, and in
 * English a line that asks for it.
 */
void MenuNameScreenDraw(void)
{
    static const MenuBox english[] = { { 7, 8, 22, 17 }, { 1, 1, 5, 5 }, { 8, 1, 20, 2 }, { 9, 5, 18, 2 } };
    static const MenuBox japanese[] = { { 9, 1, 18, 2 }, { 7, 5, 22, 20 }, { 1, 1, 5, 5 } };
    const MenuBox *windows = VER(english, japanese);
    unsigned i;

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    for (i = 0; i < VER(COUNT(english), COUNT(japanese)); i++) {
        MenuWindow(&windows[i]);
    }
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuNameLettersDraw();
    MenuNameWrite();
    if (!JP) {
        MenuTextHere(&shops_texts, SHOPS_TEXT_ASK_NAME, LETTERS_WHITE);
    }
}

/* The lines of the table are scrolled down by `scroll`; those above it, with the name, not at all. */
static void scroll_lines(s16 scroll)
{
    const LineRun runs[] = { { VER(0x47, 0x2F), 0 }, { 0x50, scroll }, { 0x50, scroll }, { 0x10, 0 }, { 0, 0 } };

    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, runs);
}

s16 name_table_scroll;

/* Slides the table of letters, for the turning of its pages. */
void MenuNameTableScroll(s16 scroll)
{
    name_table_scroll = scroll;
    scroll_lines(scroll);
}

/*
 * @routine C3:683C MenuNameLineEffects
 * WHAT IT DOES: Sets up the scrolling of layer 1 on the naming screen: at the top the name is seen, which stands on
 * the map's right half, and below it the table of letters.
 */
void MenuNameLineEffects(void)
{
    enum { TABLE_AT = -48, NAME_AT = 256 };
    const LineRun across[] = {
        { VER(0x47, 0x2F), NAME_AT }, { 0x50, 0 }, { 0x50, 0 }, { 0x10, NAME_AT }, { 0, 0 }
    };

    MenuNameTableScroll(TABLE_AT);
    menu_lines(NSHVC_LINE_SCROLL_X + LAYER_1, across);
}
