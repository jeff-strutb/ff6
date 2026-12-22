/* member_panels.c: the panels of the four party members: portrait, name, level, hit and magic points, and what ails
   them; and the writing of names. */
#include "data/btlgfx_menus_tables.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

enum { ESPER_LETTERS = 8 };

/* Letters as a table has them, which have no 0 at their end. */
static void write_letters(MenuPlace place, const u8 *letters, u8 count, u8 colour)
{
    BuiltText text = { .length = 0 };

    MenuBuildName(&text, letters, count);
    MenuBuiltText(place, text.letters, colour);
}

/*
 * @routine C3:34CF MenuNameDraw
 * @routine C3:34D2 MenuNameDrawOf
 * WHAT IT DOES: Writes a character's name.
 */
void MenuNameDraw(MenuPlace place, const Character *character, u8 colour)
{
    write_letters(place, character->name, NAME_LETTERS, colour);
}

#if JP
/*
 * @routine_jp C3:3580 MenuCallingDraw
 * @routine_jp C3:3583 MenuCallingDrawOf
 * WHAT IT DOES: Writes the title of a character's calling, and a blank.
 */
void MenuCallingDraw(MenuPlace place, const Character *character, u8 colour)
{
    BuiltText text = { .length = 0 };

    MenuBuildName(&text, character_titles[character->number], TITLE_LETTERS);
    MenuBuildLetter(&text, LETTER_EMPTY);
    MenuBuiltText(place, text.letters, colour);
}
#endif

/*
 * @routine C3:34E6 MenuEsperNameDraw
 * WHAT IT DOES: Writes the name of the esper a character has, or blanks.
 */
void MenuEsperNameDraw(MenuPlace place, const Character *character, u8 colour)
{
    if (character->esper == NOTHING) {
        BuiltText blanks = { .length = 0 };

        MenuBuildBlanks(&blanks, ESPER_LETTERS);
        MenuBuiltText(place, blanks.letters, colour);
        return;
    }
    write_letters(place, esper_names[character->esper], ESPER_LETTERS, colour);
}

/* Shows the signs of what ails menu_member, or the word for a fallen one; tells which. */
Ailing menu_ailments(u8 x, u8 y, MenuPlace word, u8 kind)
{
    enum { STONE = 0x40, IMP = 0x20, VANISHED = 0x10, POISON = 0x04, ZOMBIE = 0x02, DARK = 0x01 };
    enum { FLOATS = 0x80, DOTS_APART = 10 };
    static const u8 signs[] = { STONE, IMP, VANISHED, POISON, ZOMBIE, DARK };
    bool ails[1 + COUNT(signs)];
    Ailing answer = AILS_NOTHING;

    if (menu_member->states & MEMBER_FALLEN) {
        MenuBuiltText(word, text_fallen, LETTERS_1_GREY);
        return AILS_FALLEN;
    }
    ails[0] = (menu_member->states_more & FLOATS) != 0;
    for (unsigned n = 0; n < COUNT(signs); n++) {
        ails[1 + n] = (menu_member->states & signs[n]) != 0;
    }
    for (unsigned n = 0; n < COUNT(ails); n++) {
        MenuTask *task;

        if (!ails[n]) {
            continue;
        }
        task = MenuTaskStart(TASKS_BEHIND, MenuFigureGroupTask);
        task->with_layer = true;
        task->turned = false;
        task->state = kind;
        task->who = NOTHING;
        task->pictures = &menu_gear_pictures;
        task->list = (u16)(GEAR_PICTURES_AILMENTS + n);
        menu_task_place(task, x, y);
        x = (u8)(x + DOTS_APART);
        answer = AILS_SOMETHING;
    }
    return answer;
}

/*
 * @routine C3:3427 MenuAilmentsDraw
 * WHAT IT DOES: Shows what ails menu_member: the word for a fallen one, else a small picture for each ailment. When
 * nothing ails him the Japanese version writes the title of his calling.
 */
void MenuAilmentsDraw(u8 x, u8 y, MenuPlace word, u8 kind)
{
#if JP
    if (menu_ailments(x, y, word, kind) == AILS_NOTHING) {
        MenuCallingDraw(word, menu_member, LETTERS_WHITE);
    }
#else
    menu_ailments(x, y, word, kind);
#endif
}

/*
 * @routine C3:341B MenuPortraitHide
 * WHAT IT DOES: Hides a portrait below the picture.
 */
static void MenuPortraitHide(MenuTask *task)
{
    enum { BELOW_PICTURE = 0xD8 };

    menu_task_place_y(task, BELOW_PICTURE);
}

/*
 * @routine C3:32EB MenuPanelFirstEmpty
 * @routine C3:32F1 MenuPanelFirst
 * @routine C3:3337 MenuPanelSecondEmpty
 * @routine C3:333D MenuPanelSecond
 * @routine C3:3383 MenuPanelThirdEmpty
 * @routine C3:3389 MenuPanelThird
 * @routine C3:33CF MenuPanelFourthEmpty
 * @routine C3:33D5 MenuPanelFourth
 * WHAT IT DOES: Draws a party member's panel. Where nobody is, the portrait is started and hidden.
 */
void MenuPanel(u8 place)
{
    enum { ROWS_APART = 6, NAME_COLUMN = 8, NAME_ROW = VER(3, 2), WORD_COLUMN = 15 };
    enum { SIGNS_X = 0x78, SIGNS_Y = 0x15, SIGNS_APART = 0x30, LABELS = 3, STROKES = 2 };
    u8 row = (u8)(NAME_ROW + place * ROWS_APART);
    u8 colour;

    if (menu_party[place].character == NULL) {
        MenuPortraitHide(MenuPortraitStart(place));
        return;
    }
    menu_member = menu_party[place].character;
    MenuTextList(&menu_gear_texts, GEAR_TEXT_PANEL_LABELS + place * LABELS, LABELS, LETTERS_1_BLUE);
    MenuAilmentsDraw(SIGNS_X, (u8)(SIGNS_Y + place * SIGNS_APART), MENU_PLACE(LAYER_1, WORD_COLUMN, row),
                     FIGURE_FIRST_KIND);
    /* The strokes and what follows are white, but for a fallen member they have the colour of the word for him. */
    colour = menu_member->states & MEMBER_FALLEN ? LETTERS_1_GREY : LETTERS_WHITE;
    MenuTextList(&menu_gear_texts, GEAR_TEXT_PANEL_STROKES + place * STROKES, STROKES, colour);
    MenuNameDraw(MENU_PLACE(LAYER_1, NAME_COLUMN, row), menu_member, colour);
    MenuVitals(&menu_gear_vitals[VITALS_PANELS + place], colour);
    MenuPortraitStart(place);
}
