/* The layers' scroll, line by line: the map's place, the waves on it, and the lines of the dialogue window. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_events.h"
#include "field/field_map.h"

/* A layer's map has the field's own cells in its upper part, the window's under them, and under these the text of the
   list of chapters. */
typedef enum { MAP_PART, WINDOW_PART, LIST_PART } MapPart;

/* The rest that is never below 0. */
static s32 rest_of(s32 number, s32 by)
{
    return (number % by + by) % by;
}

/* The scroll that makes a line of the picture show this row of a part, which goes round at its end. The picture shows
   on a line the row after its scroll (video/picture.h). */
static s32 scroll_for(int line, s32 row, MapPart part)
{
    enum { MAP_ROWS = PAGE_ROWS * 8, WINDOW_ROWS = WINDOW_PART_ROWS * 8 };
    s32 in_part = part == MAP_PART ? rest_of(row, MAP_ROWS)
        : MAP_ROWS + (part - WINDOW_PART) * WINDOW_ROWS + rest_of(row, WINDOW_ROWS);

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

/* The list of chapters is as high as its lines ask for: the frame keeps its first and its last band, and those between
   them come again and again. Its text has a map of its own, whose first row is TEXT_DOWN lines below the frame's. */
enum { TEXT_DOWN = 4 };

static s32 list_frame_row(int line)
{
    enum { PATTERN_BANDS = 4, LAST_BAND = WINDOW_BANDS - 1 };
    int band = line / BAND_LINES, last = 2 * message_window.drawn_step - 2;

    if (band != 0) {
        band = band == last ? LAST_BAND : 1 + (band - 1) % PATTERN_BANDS;
    }
    return (1 + band) * BAND_LINES + line % BAND_LINES;
}

static s32 list_text_row(int line)
{
    enum { BLANK_ROW = -1 };
    int lines = (2 * message_window.drawn_step - 1) * BAND_LINES;

    if (line < TEXT_DOWN || line >= lines - TEXT_DOWN) {
        return BLANK_ROW;
    }
    return field_window_begins(message_window.drawn_step) - field_window_begins(field_window_steps()) + line - TEXT_DOWN;
}

/* Which cells of a layer a line shows if not the map's, and which row of them. */
static MapPart window_row(unsigned layer, int line, LinePart here, s32 *row)
{
    enum { TITLE_EVEN_LINES = 24, TITLE_FOOT = 40, TEXT_BELOW_DOWN = 184 };

    if (layer == LAYER_1 && here.part == PART_WINDOW) {
        *row = chapter_menu ? list_frame_row(here.line) : line + 1 + window_squeeze[message_window.drawn_step - 1][here.line];
        return WINDOW_PART;
    }
    if (layer == LAYER_1 && here.part == PART_TITLE) {      /* the window's upper part, then its lower edge */
        *row = line + 1 + (here.line < TITLE_EVEN_LINES ? 0 : TITLE_FOOT);
        return WINDOW_PART;
    }
    if (layer != LAYER_3) {
        return MAP_PART;
    }
    switch (here.part) {
    case PART_WINDOW:
    case PART_TEXT_ONLY:
        if (chapter_menu) {
            *row = list_text_row(here.line);
            return LIST_PART;
        }
        *row = line + 1 + window_text_scroll[message_window.drawn_step == WINDOW_STEPS ? here.line : here.line % BAND_LINES];
        return WINDOW_PART;
    case PART_TITLE:
        *row = line + 1 + title_text_scroll[here.line];
        return WINDOW_PART;
    case PART_TEXT_BELOW:
        *row = line + 1 + TEXT_BELOW_DOWN;
        return WINDOW_PART;
    case PART_BLACK:
    case PART_MAP:
        break;
    }
    return MAP_PART;
}

/* The text's cells are two rows high, and the window's begin so many rows down in their part of the map as the window
   has it on the screen (FieldWindowTextCells). */
int field_text_line_at(int line)
{
    enum { WINDOW_ROWS = WINDOW_PART_ROWS * 8, TEXT_LINE = 16 };
    LinePart here = field_line_part(line);
    MapPart part;
    s32 row;

    if (here.part != PART_WINDOW && here.part != PART_TEXT_ONLY && here.part != PART_TEXT_BELOW) {
        return -1;
    }
    part = window_row(LAYER_3, line, here, &row);
    if (part == WINDOW_PART) {
        row = rest_of(row, WINDOW_ROWS) - dialog_window_first_row * BAND_LINES;
    }
    return row >= 0 && row < (int)dialog_lines() * TEXT_LINE ? row / TEXT_LINE : -1;
}

/* Where a line shows the three layers. */
typedef struct LineScrolls { s32 across[MAP_LAYERS], down[MAP_LAYERS]; } LineScrolls;

/* The scroll of one line that has the map's cells in every layer, but where a window or a text takes some of them. The
   map's place on the screen counts from the first column of the original's that is seen. */
static LineScrolls scroll_line(int line, LinePart here, int block_first)
{
    LineScrolls to;

    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        s32 row;
        MapPart part = window_row(layer, line, here, &row);

        if (part != MAP_PART) {
            to.across[layer] = 0;
            to.down[layer] = scroll_for(line, row, part);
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
