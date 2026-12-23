/* The list of espers on the skills screen, and the page that shows what one of them teaches. */
#include "data/btlgfx_menus_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include <string.h>

enum { MAP_ROWS = 32, PAGE_COLUMN = 32 };       /* the page stands in the right half of the map */
enum { LETTER_DOTS = 0xC7, LETTER_PER_CENT = 0xCD };

/*
 * @routine C3:5574 MenuEsperWearer
 * WHAT IT DOES: Looks for the character who wears an esper; NULL when nobody does.
 */
static const Character *wearer_of(u8 esper)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (game.characters[n].esper == esper) {
            return &game.characters[n];
        }
    }
    return NULL;
}

static u8 colour_of(u8 esper)
{
    return wearer_of(esper) != NULL ? LETTERS_1_GREY : LETTERS_WHITE;
}

/*
 * @routine C3:5486 MenuEsperList
 * WHAT IT DOES: Lists the espers the party owns, in the order the menu shows them.
 */
static void list_espers(void)
{
    memset(menu_list_entries, NOTHING, sizeof menu_list_entries);
    for (u8 esper = 0; esper < ESPERS; esper++) {
        if (bit_get(game.espers, esper)) {
            menu_list_entries[esper_list_order[esper]] = esper;
        }
    }
}

/*
 * @routine C3:5509 MenuEsperEntry
 * WHAT IT DOES: Writes one esper with what calling it costs, or blanks if the party lacks it. Grey if somebody wears
 * it.
 */
static void draw_entry(u8 entry, u8 column, u8 row)
{
    enum { ENTRY_LETTERS = ESPER_NAME_LETTERS + 4 };
    BuiltText text = { .length = 0 };
    u8 esper = menu_list_entries[entry], colour = LETTERS_WHITE;

    if (esper == NOTHING) {
        MenuBuildBlanks(&text, ENTRY_LETTERS);
    } else {
        colour = colour_of(esper);
        MenuBuildName(&text, esper_names[esper], ESPER_NAME_LETTERS);
        MenuBuildLetter(&text, LETTER_DOTS);
        MenuBuildNumber(&text, MenuAttackCost(FIRST_ESPER_ATTACK + esper), 3);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, column, row + VER(1, 0)), text.letters, colour);
}

/*
 * @routine C3:54E3 MenuEsperLine
 * WHAT IT DOES: Writes one line of the esper list: two espers.
 */
void MenuEsperLine(u16 entry, u8 row)
{
    draw_entry((u8)entry, 3, row);
    draw_entry((u8)(entry + 1), 17, row);
}

/*
 * @routine C3:546C MenuEsperLines
 * WHAT IT DOES: Lists the espers and writes the lines that are on the screen: eight, Japanese nine.
 */
void MenuEsperLines(void)
{
    MenuListRow at;

    list_espers();
    at = MenuListFirstRow();
    for (unsigned n = 0; n < VER(8, 9); n++) {
        MenuEsperLine(at.entry, at.row);
        at.entry += 2;
        at.row = (at.row + 2) % MAP_ROWS;
    }
}

/*
 * @routine C3:5452 MenuEsperDraw
 * WHAT IT DOES: Draws the list of espers with its heading.
 */
void MenuEsperDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuEsperLines();
    MenuTextHere(&menu_items_texts, ITEMS_TEXT_ESPERS, LETTERS_3_BLUE);
    MenuStatusPortraitStart();
}

/* ---- the page about one of them ---- */

static u8 page_esper;                   /* whose page is open */

/*
 * @routine C3:559A MenuEsperWornMessage
 * WHAT IT DOES: Writes who wears the esper already: the name and " has it!".
 */
static void draw_worn_message(const Character *wearer)
{
    BuiltText text = { .length = 0 };

    for (unsigned n = 0; n < NAME_LETTERS && wearer->name[n] != LETTER_EMPTY; n++) {
        MenuBuildLetter(&text, wearer->name[n]);
    }
    MenuBuildWords(&text, esper_worn_words);
    MenuBuiltText(MENU_PLACE(LAYER_1, VER(34, 42), 2), text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:597D MenuEsperPageHandLayout
 * WHAT IT DOES: The hand to the name on the esper's page.
 */
static void page_hand_layout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_ESPER_PAGE));
}

/*
 * @routine C3:5986 MenuEsperPageHandPlace
 * WHAT IT DOES: Finds the hand's place on the esper's page.
 */
static void page_hand_place(void)
{
    MenuHandPlaceAcrossFirst(items_hand_places(ITEMS_HAND_ESPER_PAGE));
}

/*
 * @routine C3:5983 MenuEsperPageHandMove
 * WHAT IT DOES: Moves the hand on the esper's page.
 */
static void page_hand_move(void)
{
    MenuHandMove();
    page_hand_place();
}

/*
 * @routine C3:5A84 MenuEsperPageProgress
 * WHAT IT DOES: Writes how far the member has learned a spell that the esper teaches, in per cent; blanks if there is
 * no spell.
 */
static void draw_progress(u8 y, u8 spell)
{
    enum { COLUMN = PAGE_COLUMN + 24, PROGRESS_LETTERS = 4 };
    BuiltText text = { .length = 0 };

    if (spell == NOTHING) {
        MenuBuildBlanks(&text, PROGRESS_LETTERS);
    } else {
        u8 progress = MenuSpellProgress(spell);

        MenuBuildNumber(&text, progress == SPELL_LEARNT ? 100 : progress, 3);
        MenuBuildLetter(&text, LETTER_PER_CENT);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, COLUMN, y), text.letters, LETTERS_WHITE);
}

/* The page's last line: what the esper gives at a new level, or blanks. */
static void draw_level_bonus(u8 bonus)
{
    const int LINE_LETTERS = VER(23, 19);
    BuiltText text = { .length = 0 };

    if (bonus == NOTHING) {
        MenuBuildBlanks(&text, LINE_LETTERS);
    } else {
        MenuBuildWords(&text, esper_bonus_words);
        MenuBuildName(&text, esper_bonus_names[bonus], BONUS_NAME_LETTERS);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, PAGE_COLUMN + 5, VER(27, 28)), text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:599F MenuEsperPageDraw
 * @routine C3:5AE1 MenuEsperSpellLine
 * WHAT IT DOES: Draws an esper's page: its name, grey if somebody wears it, the spells it teaches with how fast, how
 * far the member has learned them, and what it gives at a new level.
 */
static void draw_page(void)
{
    const int NAME_ROW = VER(15, 16);
    const int FIRST_ROW = VER(17, 18);
    const EsperRecord *record = &esper_records[page_esper];
    BuiltText name = { .length = 0 };

    MenuTextList(&menu_items_texts, ITEMS_TEXT_ESPER_PAGE, 2, LETTERS_WHITE);
    MenuBuildName(&name, esper_names[page_esper], ESPER_NAME_LETTERS);
    MenuBuiltText(MENU_PLACE(LAYER_1, PAGE_COLUMN + 4, NAME_ROW), name.letters, colour_of(page_esper));
    for (unsigned n = 0; n < ESPER_LESSONS; n++) {
        u8 row = (u8)(FIRST_ROW + 2 * n);
        u8 spell = record->lessons[n].spell;

        MenuEsperSpellText(MENU_PLACE(LAYER_1, PAGE_COLUMN + 5, row), record->lessons[n].rate, spell);
        draw_progress(row, spell);
    }
    draw_level_bonus(record->bonus);
}

/*
 * @routine C3:5897 MenuEsperPageOpen
 * @routine C3:5B54 MenuEsperLinesTake
 * WHAT IT DOES: Turns from the list of espers to the page of the one chosen.
 * HOW: The page is drawn beside the list; a frame later the list's window shows it. Its lines are those of a list that
 * begins on the map's seventh line, where the page stands still.
 */
Flow MenuEsperPageOpen(u8 esper)
{
    enum { DRAWS, SHOWS };
    enum { PAGE_MAP_ROW = 7 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DRAWS:
        page_esper = esper;
        menu_list_kept = (ListPlaceKept){ { menu_hand.list_column, menu_hand.list_row }, menu_list.first_row };
        draw_page();
        step->at = SHOWS;
        return flow_wait();
    case SHOWS:
        MenuListPartAcross(PART_ESPER_PAGE);
        menu_row_kept = menu_list.map_row;
        menu_list.map_row = PAGE_MAP_ROW;
        MenuListScrollTable();
        menu_hands_shown &= ~ARROWS;
        page_hand_layout();
        page_hand_place();
        break;
    }
    return flow_done();
}

/*
 * @routine C3:5913 MenuEsperPageClose
 * WHAT IT DOES: Goes back from an esper's page to the list, and the hand to where it was.
 * HOW: The list is drawn a frame before its window shows it again.
 */
Flow MenuEsperPageClose(void)
{
    enum { DRAWS, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DRAWS:
        menu_shows.no_description = true;
        menu_list.map_row = menu_row_kept;
        MenuEsperLines();
        MenuEsperMarkStart();
        MenuEsperHandLayout();
        menu_hand.column = menu_list_kept.hand.column;
        menu_hand.list_column = menu_list_kept.hand.column;
        menu_hand.list_row = menu_list_kept.hand.row;
        menu_list.first_row = menu_list_kept.first_row;
        menu_hand.row = menu_hand.list_row - menu_list.first_row;
        MenuEsperHandPlace();
        menu_list.last_first_row = VER(6, 5);
        menu_list.page_rows = VER(8, 9);
        menu_list.columns = 2;
        step->at = SHOWS;
        return flow_wait();
    case SHOWS:
        MenuListPartAcross(PART_LIST);
        MenuShowListHalf();
        MenuListScrollTable();
        menu_step = STEP_ESPER_LIST;
        break;
    }
    return flow_done();
}

/*
 * @routine C3:58CE MenuStepEsperPage
 * WHAT IT DOES: An esper's page is open: A on the name puts the esper on, B goes back to the list.
 * HOW: If somebody wears it already, a message says who for 32 frames.
 */
Flow MenuStepEsperPage(void)
{
    enum { LOOKS, CLOSES };
    enum { MESSAGE_FRAMES = 32 };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const Character *wearer;

    switch (step->at) {
    case LOOKS:
        page_hand_move();
        MenuEsperHelpText(page_esper);
        if ((buttons.pressed & BUTTON_A) && menu_hand.number == 0) {
            wearer = wearer_of(page_esper);
            if (wearer != NULL) {
                MenuSoundWrong();
                menu_shows.no_description = true;
                draw_worn_message(wearer);
                menu_wait_frames = MESSAGE_FRAMES;
                menu_step = STEP_ESPER_REFUSED;
                break;
            }
            MenuSoundChosen();
            MenuEsperPutOn(page_esper);
        } else if (buttons.pressed & BUTTON_B) {
            MenuSoundHandAlways();
        } else {
            break;
        }
        step->at = CLOSES;
        // fall through
    case CLOSES:
        if (MenuEsperPageClose() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}
