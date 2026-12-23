/* The skill lists of eight: SwdTech, Blitz with its buttons, and Dance. */
#include "data/btlgfx_menus_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "input/touch.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include <string.h>

/* Four lines of two, a line in every fourth row of the map, which goes round after 32. */
enum { SKILLS = 8, SKILLS_IN_LINE = 2, LINE_ROWS = 4, MAP_ROWS = 32 };

/*
 * @routine C3:536E MenuSwordTechList
 * @routine C3:561B MenuBlitzList
 * @routine C3:5620 MenuDanceList
 * @routine C3:5623 MenuListOfEight
 * WHAT IT DOES: Lists which of eight skills are known: each place has its own number, or NOTHING.
 */
static void list_known(u8 known)
{
    memset(menu_list_entries, NOTHING, sizeof menu_list_entries);
    for (u8 skill = 0; skill < SKILLS; skill++) {
        if (known >> skill & 1) {
            menu_list_entries[skill] = skill;
        }
    }
}

/* One of the eight, or blanks for NOTHING, at a place of layer 1. */
typedef void DrawSkill(u8 skill, u8 x, u8 y);

static void draw_lines(DrawSkill *draw, u8 first_column, u8 second_column, u8 rows_down)
{
    u8 row = (MenuListFirstRow().row + rows_down) % MAP_ROWS;

    for (unsigned entry = 0; entry < SKILLS; entry += SKILLS_IN_LINE) {
        draw(menu_list_entries[entry], first_column, row);
        draw(menu_list_entries[entry + 1], second_column, row);
        row = (row + LINE_ROWS) % MAP_ROWS;
    }
}

/* A name of so many letters, or as many blanks for NULL. */
static void draw_name(const u8 *name, u8 letters, u8 x, u8 y)
{
    BuiltText text = { .length = 0 };

    if (name == NULL) {
        MenuBuildBlanks(&text, letters);
    } else {
        MenuBuildName(&text, name, letters);
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, x, y), text.letters, LETTERS_WHITE);
}

static void draw_heading(ItemsText heading)
{
    MenuTextHere(&menu_items_texts, heading, LETTERS_3_BLUE);
    MenuStatusPortraitStart();
}

/*
 * @routine C3:5337 MenuSwordTechEntry
 * WHAT IT DOES: Writes one sword skill's name, or blanks if it is not known.
 */
static void draw_swordtech(u8 skill, u8 x, u8 y)
{
    draw_name(skill == NOTHING ? NULL : swordtech_act_names[skill], sizeof swordtech_act_names[0], x, y);
}

/*
 * @routine C3:52D7 MenuSwordTechDraw
 * @routine C3:52F4 MenuSwordTechLines
 * @routine C3:5311 MenuSwordTechLine
 * WHAT IT DOES: Draws the list of sword skills with its heading.
 * HOW: The Japanese version, where the player names them himself, shows those names in the small letters.
 */
void MenuSwordTechDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    list_known(game.swordtechs);
    if (JP) {
        MenuSmallSwordTechTiles();
    } else {
        draw_lines(draw_swordtech, 3, 17, 1);
    }
    draw_heading(ITEMS_TEXT_SWORDTECHS);
}

/*
 * @routine C3:5643 MenuBlitzEntry
 * @routine C3:5683 MenuBlitzButtons
 * @routine C3:56BC MenuTilesWrite
 * WHAT IT DOES: Writes the buttons of one blitz, or blanks if it is not known. With the touch controls a blitz is
 * chosen by its name, and so the name is there.
 */
static void draw_blitz(u8 blitz, u8 x, u8 y)
{
    enum { FIRST_BLITZ = 0x5D };

    if (blitz == NOTHING || touch_shows()) {
        draw_name(blitz == NOTHING ? NULL : attack_names[FIRST_BLITZ - FIRST_OTHER_ATTACK + blitz],
                  ATTACK_NAME_LETTERS, x, y);
        return;
    }
    for (unsigned n = 0; n < BLITZ_SIGNS && blitz_signs[blitz][n].tile != 0; n++) {
        map_put(&menu_maps[LAYER_1], x + n, y, blitz_signs[blitz][n]);
    }
}

/*
 * @routine C3:55D4 MenuBlitzDraw
 * @routine C3:55EA MenuBlitzLines
 * @routine C3:560A MenuBlitzLine
 * WHAT IT DOES: Draws the list of blitzes, as buttons to press, with its heading.
 */
void MenuBlitzDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    list_known(game.blitzes);
    draw_lines(draw_blitz, VER(4, 5), VER(18, 19), VER(1, 3));
    draw_heading(ITEMS_TEXT_BLITZES);
}

/*
 * @routine C3:57D0 MenuDanceEntry
 * WHAT IT DOES: Writes one dance's name, or blanks if it is not known.
 */
static void draw_dance(u8 dance, u8 x, u8 y)
{
    draw_name(dance == NOTHING ? NULL : dance_names[dance], DANCE_NAME_LETTERS, x, y);
}

/*
 * @routine C3:5774 MenuDanceDraw
 * @routine C3:578A MenuDanceLines
 * @routine C3:57AA MenuDanceLine
 * WHAT IT DOES: Draws the list of dances with its heading.
 */
void MenuDanceDraw(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    list_known(game.dances);
    draw_lines(draw_dance, VER(3, 5), VER(17, 19), VER(1, 2));
    draw_heading(ITEMS_TEXT_DANCES);
}
