/* The layers' scroll, line by line: the map's place, the waves on it, and the lines of the dialogue window. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_events.h"
#include "field/field_map.h"

/* A layer's map has the field's own cells in its upper part and the window's under them. */
typedef enum { MAP_PART, WINDOW_PART } MapPart;

/* The rest that is never below 0. */
static s32 rest_of(s32 number, s32 by)
{
    return (number % by + by) % by;
}

/* The scroll that makes a line of the picture show this row of a part, which goes round at its end. The picture shows
   on a line the row after its scroll (video/picture.h). */
static s32 scroll_for(int line, s32 row, MapPart part)
{
    enum { MAP_ROWS = PAGE_ROWS * 8, WINDOW_ROWS = (PAGE_MAP_ROWS - PAGE_ROWS) * 8 };
    s32 in_part = part == MAP_PART ? rest_of(row, MAP_ROWS) : MAP_ROWS + rest_of(row, WINDOW_ROWS);

    return in_part - line - 1;
}

/*
 * How far down a layer of the map is on one of its lines. Layers 1 and 2 sway once in 16 lines, layer 3 in 8. The wave
 * moves on with the frames and with the scroll, so that it stays with the map. An earthquake shakes a layer that sways
 * like any other.
 */
static s32 map_scroll_down(unsigned layer, int map_line)
{
    s32 scroll = map_scroll_y(layer);
    s32 shaken = scroll + field_shake.layer[layer];
    unsigned phase;

    if (!map_properties.layer_waves[layer]) {
        return shaken;
    }
    if (layer == LAYER_3) {
        phase = (field_frame_count_2 / 8u + (u8)scroll) % LAYER3_WAVE_PHASES;
        return shaken + layer3_wave_sway[phase + (unsigned)rest_of(map_line, LAYER3_WAVE_PHASES)];
    }
    phase = (field_frame_count_2 / 2u + (u8)scroll + (layer == LAYER_2 ? WAVE_PHASES / 2 : 0)) % WAVE_PHASES;
    return shaken + wave_sway[phase + (unsigned)rest_of(map_line, WAVE_PHASES)];
}

/* Whether a layer shows the window's cells on these lines and not the map's, and how far down they are. */
static bool window_scroll_down(unsigned layer, LinePart here, s32 *down)
{
    enum { TITLE_EVEN_LINES = 24, TITLE_FOOT = 40, TEXT_BELOW_DOWN = 184 };

    if (layer == LAYER_1 && here.part == PART_WINDOW) {
        /* Repeat two interior bands, keeping the frame's original top and bottom edges. */
        if (message_window.drawn_step > WINDOW_STEPS) {
            *down = here.line >= 5 * BAND_LINES ? -2 * BAND_LINES : 0;
        } else {
            *down = window_squeeze[message_window.drawn_step - 1][here.line];
            if (chapter_menu) {
                *down -= BAND_LINES;
            }
        }
        return true;
    }
    if (layer == LAYER_1 && here.part == PART_TITLE) {      /* the window's upper part, then its lower edge */
        *down = here.line < TITLE_EVEN_LINES ? 0 : TITLE_FOOT;
        return true;
    }
    if (layer != LAYER_3) {
        return false;
    }
    switch (here.part) {
    case PART_WINDOW:
    case PART_TEXT_ONLY: {
        int row = message_window.drawn_step >= WINDOW_STEPS ? here.line : here.line % BAND_LINES;
        if (message_window.drawn_step > WINDOW_STEPS && row >= 5 * BAND_LINES) {
            row -= 2 * BAND_LINES;
        }
        *down = window_text_scroll[row];
        return true;
    }
    case PART_TITLE:
        *down = title_text_scroll[here.line];
        return true;
    case PART_TEXT_BELOW:
        *down = TEXT_BELOW_DOWN;
        return true;
    case PART_BLACK:
    case PART_MAP:
        break;
    }
    return false;
}

/* The text's cells are two rows high, and the window's begin so many rows down in their part of the map as the window
   has it on the screen (FieldWindowTextCells). */
int field_text_line_at(int line)
{
    enum { WINDOW_ROWS = (PAGE_MAP_ROWS - PAGE_ROWS) * 8, TEXT_LINE = 16 };
    LinePart here = field_line_part(line);
    s32 down;

    if ((here.part != PART_WINDOW && here.part != PART_TEXT_ONLY && here.part != PART_TEXT_BELOW)
        || !window_scroll_down(LAYER_3, here, &down)) {
        return -1;
    }
    down = rest_of(line + 1 + down, WINDOW_ROWS) - dialog_window_first_row * BAND_LINES;
    return down >= 0 && down < (int)dialog_lines() * TEXT_LINE ? down / TEXT_LINE : -1;
}

/* Where a line shows the three layers. */
typedef struct LineScrolls { s32 across[MAP_LAYERS], down[MAP_LAYERS]; } LineScrolls;

/* The scroll of one line that has the map's cells in every layer, but where a window or a text takes some of them. The
   map's place on the screen counts from the first column of the original's that is seen. */
static LineScrolls scroll_line(int line, LinePart here, int block_first)
{
    LineScrolls to;

    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        s32 window_down;

        if (window_scroll_down(layer, here, &window_down)) {
            to.across[layer] = 0;
            to.down[layer] = scroll_for(line, line + 1 + window_down, WINDOW_PART);
        } else {
            to.across[layer] = map_scroll_x(layer) - MIDDLE_LEFT - field_layer_slide(layer);
            to.down[layer] = scroll_for(line, block_first + 1 + map_scroll_down(layer, line - MAP_FIRST_LINE)
                                        - field_layer_slide_down(layer), MAP_PART);
        }
    }
    return to;
}

/* The line at which the coarse block of a line begins, by that of the line before it. */
static int block_of(int line, int block_before, bool on_map, bool was_on_map)
{
    return !on_map || !was_on_map || line - block_before >= map_mosaic ? line : block_before;
}

/*
 * @routine C0:42B6 FieldScrollUpdate
 * @routine C0:4032 FieldScrollTablesInit
 * WHAT IT DOES: Gives every line of the picture the three layers' scroll: the map's, with its waves and the earthquake,
 * and on the lines of the dialogue window or of a map's name that of the frame and the text.
 * HOW: Rows go round inside the part they belong to, the map's cells or the window's. Under coarse blocks every line of
 * a block shows the row of its first line; the blocks begin anew where the map does, below a window too. At the sides
 * of a wide picture the map goes on beside a window.
 */
void FieldScrollUpdate(void)
{
    int block = 0, block_beside = 0;
    bool was_on_map = false, was_beside = false;

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        LinePart here = field_line_part(line), beside = field_line_part_beside(line);
        bool on_map = here.part == PART_MAP, map_beside = beside.part == PART_MAP;
        LineScrolls middle, sides;

        block = block_of(line, block, on_map, was_on_map);
        block_beside = block_of(line, block_beside, map_beside, was_beside);
        was_on_map = on_map;
        was_beside = map_beside;
        middle = scroll_line(line, here, block);
        sides = scroll_line(line, beside, block_beside);
        for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
            nshvc_line_field across = (nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer);
            nshvc_line_field down = (nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer);

            picture_lines_tall(across)[line] = middle.across[layer];
            picture_lines_tall(down)[line] = middle.down[layer];
            picture_lines_beside(across)[line] = sides.across[layer];
            picture_lines_beside(down)[line] = sides.down[layer];
        }
    }
}
