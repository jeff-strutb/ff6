/* battle_tables.c: the lines' scrolls that the display makes once, and the opening of the picture at a battle's
   start. */
#include <string.h>
#include "btlgfx/btlgfx_enemies.h"

enum { FIRST_MENU_LINE = BATTLE_PICTURE_LINES, MENU_LINES = SCREEN_LINES - FIRST_MENU_LINE };
enum { ROW_LINES = 12, ROW_STEP = 4 };  /* a list's row has 8 lines in the map and 12 on the screen */

LineScroll command_scroll_lines[64];
LineScroll side_scroll_lines[72];
LineScroll conditions_scroll_lines[80];
LineScroll list_scroll_lines[64];
LineScroll cost_scroll_lines[40];
LineScroll hands_scroll_lines[48];
LineScroll list_scroll_start[60];

PictureOpening picture_opening;

/* Lines that show the map's right half, the first `until` of them at `down` and each ROW_LINES after those one step
   on. */
static void spread_rows(LineScroll *lines, u8 count, s16 down, u8 until)
{
    for (u8 n = 0; n < count; n++) {
        if (n == until) {
            down += ROW_STEP;
            until += ROW_LINES;
        }
        lines[n] = (LineScroll){ .x = 0x100, .y = down };
    }
}

/*
 * @routine C2:B6F7 BattleGfxBuildScrollTables
 * WHAT IT DOES: Fills in the scrolls of the battle's layers line by line, and those that windows start from, as they
 * are to begin with.
 * HOW: Those of the command window, of the side windows and of the conditions are the text layer's lines, their
 * middle part moved on to where in the map each window lies.
 */
void BattleGfxBuildScrollTables(void)
{
    enum { TEXT_LINE = 8, TEXT_LINES = 48, FRAMES_DOWN = 0x68, FRAME_LINES = 64 };
    const LineScroll *menu = &layer_3_lines[FIRST_MENU_LINE];

    memset(layer_1_lines, 0, sizeof layer_1_lines);
    memset(layer_2_lines, 0, sizeof layer_2_lines);
    memset(layer_3_lines, 0, sizeof layer_3_lines);
    for (u8 n = 0; n < MENU_LINES; n++) {
        layer_2_lines[FIRST_MENU_LINE + n].y = n < FRAME_LINES ? FRAMES_DOWN : (s16)(-87 - n);
        layer_3_lines[FIRST_MENU_LINE + n].y = (s16)(-154 - n);
    }
    for (u8 n = 0; n < TEXT_LINES; n++) {
        layer_3_lines[FIRST_MENU_LINE + TEXT_LINE + n].y = (s16)(100 + n / ROW_LINES * ROW_STEP);
    }

    memset(conditions_scroll_lines, 0, sizeof conditions_scroll_lines);
    memcpy(command_scroll_lines, menu, sizeof command_scroll_lines);
    memcpy(side_scroll_lines, menu, sizeof side_scroll_lines);
    memcpy(conditions_scroll_lines, menu, MENU_LINES * sizeof *menu);
    for (u8 n = TEXT_LINE; n < TEXT_LINE + TEXT_LINES; n++) {
        command_scroll_lines[n].y = (s16)(menu[n].y + 0x40);
        side_scroll_lines[n].y = (s16)(menu[n].y + 0x80);
        conditions_scroll_lines[n].y = (s16)(menu[n].y + 0x78);
    }
    for (u8 n = 0; n < TEXT_LINE; n++) {
        u8 below = (u8)(TEXT_LINE + TEXT_LINES + n);

        conditions_scroll_lines[n].y = (s16)(menu[n].y - 8);
        conditions_scroll_lines[below].y = (s16)(menu[below].y - 8);
    }

    for (u8 n = 0; n < COUNT(cost_scroll_lines); n++) {
        cost_scroll_lines[n] = (LineScroll){ .x = 0, .y = 0x13C };
    }
    spread_rows(hands_scroll_lines, 24, 0xDC, 24);
    spread_rows(&hands_scroll_lines[24], 24, 0xDC + ROW_STEP, 24);
    memset(list_scroll_lines, 0, sizeof list_scroll_lines);
    spread_rows(list_scroll_lines, 56, 0x60, 20);
    spread_rows(list_scroll_start, COUNT(list_scroll_start), 0x60, ROW_LINES);
}

/* The whole picture dark but for its middle line, where the light starts. */
void BattleGfxOpenPictureStart(void)
{
    enum { MIDDLE_LINE = OPENING_LINES / 2, DARKEST = 31 };

    picture_opening = (PictureOpening){ .on = true, .upper = MIDDLE_LINE, .lower = MIDDLE_LINE };
    memset(picture_opening.dark, DARKEST, sizeof picture_opening.dark);
}

/*
 * @routine C2:B8A4 BattleGfxOpenPictureStep
 * WHAT IT DOES: A frame's step of the picture opening at the start of a battle: the light grows from the middle line
 * up and down.
 * HOW: The brightness goes up by one to 15. From the line the light has reached above the middle the lines get a step
 * darker by twos up to the picture's edge, and the same below; then both move on by two. When the upper one is at the
 * edge the opening is over.
 */
void BattleGfxOpenPictureStep(void)
{
    enum { FULL_LIGHT = 15, DARKEST = 31 };

    if (!picture_opening.on) {
        return;
    }
    if (battle_brightness < FULL_LIGHT) {
        battle_brightness++;
    }
    for (u8 away = 0; away < picture_opening.upper; away += 2) {
        u8 dark = away / 2 < DARKEST ? away / 2 : DARKEST;

        picture_opening.dark[picture_opening.upper - away] = dark;
        picture_opening.dark[picture_opening.upper - away - 1] = dark;
        picture_opening.dark[picture_opening.lower + away] = dark;
        picture_opening.dark[picture_opening.lower + away + 1] = dark;
    }
    picture_opening.lower += 2;
    picture_opening.upper -= 2;
    if (picture_opening.upper == 0) {
        picture_opening.on = false;
    }
}
