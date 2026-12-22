/* What each line of the field's screen shows: the layers on both screens, and the coarse blocks. */
#include "field/field_frame.h"
#include "field/field_map.h"

/* The layers of a line on both screens. */
typedef struct LineLayers { u8 main, sub; } LineLayers;

static LineLayers layers_of(ScreenPart part)
{
    enum { FRAME_AND_TEXT = SHOW_1 | SHOW_3, TEXT = SHOW_3 };
    enum { EVERYTHING = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_4 | SHOW_SPRITES };

    switch (part) {
    case PART_BLACK:
        break;
    case PART_MAP:
        return (LineLayers){ main_layers, sub_layers };
    case PART_WINDOW:
    case PART_TITLE:
        return (LineLayers){ .main = FRAME_AND_TEXT };
    case PART_TEXT_ONLY:
        return (LineLayers){ .main = field_text_below() ? TEXT : EVERYTHING };
    case PART_TEXT_BELOW:
        return (LineLayers){ .main = TEXT };
    }
    return (LineLayers){ 0 };
}

/*
 * @routine C0:3A05 FieldLayersPointersInit
 * @routine C0:3A28 FieldLayersSetsInit
 * @routine C0:3EE7 FieldTilemapRowsInit
 * WHAT IT DOES: Gives every line of the picture its layers: the map's own choice, the frame and the text for the window
 * and a map's name, everything for a text over the map, the text alone below a picture that ends early. Only the map's
 * own lines break up into blocks. Above and below the map the picture is black.
 */
void FieldLayerLines(void)
{
    s32 *black = picture_lines_tall(NSHVC_LINE_BLANK);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        ScreenPart part = field_line_part(line).part, beside = field_line_part_beside(line).part;
        LineLayers middle = layers_of(part), sides = layers_of(beside);

        picture_line_set_tall(LINE_SET_MAIN, line, middle.main);
        picture_line_set_tall(LINE_SET_SUB, line, middle.sub);
        picture_line_set_beside(LINE_SET_MAIN, line, sides.main);
        picture_line_set_beside(LINE_SET_SUB, line, sides.sub);
        for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
            nshvc_line_field mosaic = (nshvc_line_field)(NSHVC_LINE_MOSAIC + layer);

            picture_lines_tall(mosaic)[line] = part == PART_MAP ? map_mosaic : 1;
            picture_lines_beside(mosaic)[line] = beside == PART_MAP ? map_mosaic : 1;
        }
        black[line] = part == PART_BLACK;
    }
}
