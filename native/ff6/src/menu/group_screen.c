/* What stands on the screen where parties are formed: windows, texts, and the portrait and vitals of who is under the
   hand. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

u8 menu_looked_at;

/*
 * @routine C3:75F7 MenuGroupsNumber
 * WHAT IT DOES: Writes the number of parties as one digit.
 */
void MenuGroupsNumber(MenuPlace place)
{
    MenuNumber(place, group_count(), 1, LETTERS_WHITE);
}

/*
 * @routine C3:7562 MenuGroupsTitle
 * WHAT IT DOES: Writes how many parties are to be formed: the text, then the number in the gap in it.
 */
void MenuGroupsTitle(void)
{
    MenuTextHere(&party_texts, PARTY_TEXT_FORM_GROUPS, LETTERS_WHITE);
    MenuGroupsNumber(MENU_PLACE(LAYER_1, VER(15, 16), 3));
}

/*
 * @routine C3:7522 MenuGroupsDraw
 * @routine C3:755F MenuGroupsClearLayer3
 * @routine C3:7572 MenuGroupsWindows
 * @routine C3:7585 MenuGroupsWindowThird
 * @routine C3:758B MenuGroupsWindowSecond
 * @routine C3:7591 MenuGroupsWindowFirst
 * WHAT IT DOES: Draws the screen: its windows, one more for each party, and the texts.
 */
void MenuGroupsDraw(void)
{
    static const u8 windows[] = {
        PARTY_BOX_GROUPS_TITLE, PARTY_BOX_GROUPS_HEADING, PARTY_BOX_GROUPS_VITALS, PARTY_BOX_GROUPS_POOL,
        PARTY_BOX_GROUPS_BACK
    };

    for (unsigned n = 0; n < sizeof windows; n++) {
        MenuWindow(&party_boxes[windows[n]]);
    }
    for (unsigned group = group_count(); group != 0; group--) {
        MenuWindow(&party_boxes[PARTY_BOX_GROUPS_FIRST + group - 1]);
    }
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuTextHere(&party_texts, PARTY_TEXT_LINEUP, LETTERS_1_BLUE);
    MenuGroupsTitle();
}

/*
 * @routine C3:75C5 MenuGroupsScrollTable
 * WHAT IT DOES: Spreads the lines of the vitals a little apart.
 */
void MenuGroupsScrollTable(void)
{
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, group_vitals_lines);
}

/* The portrait of whoever is under the hand, and its colours. */
static void show_portrait(void)
{
    u8 who = group_places[group_hand_place()];

    MenuGroupAskPortrait(who);
    MenuGroupPortraitColours(who);
}

/*
 * @routine C3:793F MenuGroupsPortrait
 * @routine C3:7AE5 MenuGroupsPortraitStart
 * @routine C3:7B0E MenuPortraitPictures
 * WHAT IT DOES: Starts the task of the portrait on this screen, in the first member's tiles, and fills them.
 */
void MenuGroupsPortrait(void)
{
    enum { ACROSS = 26, DOWN = 0x2F };
    MenuTask *task;

    menu_chosen_number = 0;
    task = MenuTaskStart(TASKS_BEHIND, MenuPortraitTask);
    menu_portrait_tasks[0] = task;
    task->pictures = &menu_core_pictures;
    task->list = PICTURES_PORTRAITS;
    task->turned = false;
    task->across = ACROSS * 256;
    task->down = DOWN * 256;
    MenuPicturesBegin(task);
    show_portrait();
}

/*
 * @routine C3:79AC MenuGroupsClearVitals
 * WHAT IT DOES: Clears the lines of layer 1's map where the vitals stand.
 */
static void clear_vitals(void)
{
    enum { FIRST_ROW = 7, ROWS = 6, COLUMNS = 32 };

    map_fill(&menu_maps[LAYER_1], 0, FIRST_ROW, COLUMNS, ROWS, (Cell){ 0 });
}

/*
 * @routine C3:7953 MenuGroupsVitals
 * WHAT IT DOES: Writes name, level, hit and magic points, esper and states of the character under the hand. For a place
 * with nobody in it the lines are only cleared.
 */
void MenuGroupsVitals(void)
{
    enum { COLUMN = 9, STATES_X = 0x48, STATES_Y = 0x30 };
    const int STATES_ROW = VER(8, 7);
    const int NAME_ROW = VER(10, 9);
    const int ESPER_ROW = VER(12, 11);
    u8 who = group_places[group_hand_place()];

    clear_vitals();
    if (who == NOTHING) {
        return;
    }
    menu_looked_at = who;
    menu_member = &game.characters[who];
    MenuTextList(&party_texts, PARTY_TEXT_VITALS, 3, LETTERS_1_BLUE);
    MenuAilmentsDraw(STATES_X, STATES_Y, MENU_PLACE(LAYER_1, COLUMN, STATES_ROW), FIGURE_SECOND_KIND);
    MenuNameDraw(MENU_PLACE(LAYER_1, COLUMN, NAME_ROW), menu_member, LETTERS_WHITE);
    MenuEsperNameDraw(MENU_PLACE(LAYER_1, COLUMN, ESPER_ROW), menu_member, LETTERS_WHITE);
    MenuTextList(&party_texts, PARTY_TEXT_VITALS_STROKES, 2, LETTERS_WHITE);
    MenuVitals(group_vitals_places, LETTERS_WHITE);
}

/*
 * @routine C3:75B8 MenuGroupsShowMember
 * WHAT IT DOES: Shows portrait, name and vitals of whoever is under the hand; done every frame.
 */
void MenuGroupsShowMember(void)
{
    figures_shown |= FIGURES_SECOND_GO | FIGURES_THIRD_GO;
    show_portrait();
    MenuGroupsVitals();
}
