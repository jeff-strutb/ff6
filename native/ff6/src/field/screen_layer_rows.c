/* What each line of the field's screen shows: the layers on both screens, and the coarse blocks. */
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * @routine C0:3A05 FieldLayersPointersInit
 * @routine C0:3A28 FieldLayersSetsInit
 * @routine C0:3EE7 FieldTilemapRowsInit
 * WHAT IT DOES: Gives every line of the screen its layers: the map's own choice, the frame and the text for the window
 * and a map's name, everything for a text over the map, the text alone below a picture that ends early. Only the map's
 * own lines break up into blocks. Below the map the screen is black.
 */
void FieldLayerLines(void)
{
    enum { NO_LAYERS = 0, FRAME_AND_TEXT = SHOW_1 | SHOW_3, TEXT = SHOW_3 };
    enum { EVERYTHING = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_4 | SHOW_SPRITES };
    s32 *black = picture_lines(NSHVC_LINE_BLANK);

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        ScreenPart part = field_line_part(line).part;
        u8 main = NO_LAYERS, sub = NO_LAYERS;

        switch (part) {
        case PART_BLACK:
            break;
        case PART_MAP:
            main = main_layers;
            sub = sub_layers;
            break;
        case PART_WINDOW:
        case PART_TITLE:
            main = FRAME_AND_TEXT;
            break;
        case PART_TEXT_ONLY:
            main = field_text_below() ? TEXT : EVERYTHING;
            break;
        case PART_TEXT_BELOW:
            main = TEXT;
            break;
        }
        picture_line_set(LINE_SET_MAIN, line, main);
        picture_line_set(LINE_SET_SUB, line, sub);
        for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
            picture_lines((nshvc_line_field)(NSHVC_LINE_MOSAIC + layer))[line] = part == PART_MAP ? map_mosaic : 1;
        }
        black[line] = line >= MAP_FIRST_LINE + MAP_LINES;
    }
}
