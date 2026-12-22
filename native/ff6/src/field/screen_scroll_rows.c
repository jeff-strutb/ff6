/* The layers' scroll, line by line: the map's place, the waves on it, and the lines of the dialogue window. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/* The map's place on the screen counts from 8 dots inside it, where the edge at each side ends. */
enum { LEFT_MARGIN = 8 };

/* A layer's map has the field's own cells in its upper half and the window's in its lower one, 256 lines each. */
enum { HALF_LINES = PAGE_SIDE * 8 };
typedef enum { MAP_HALF, WINDOW_HALF } MapHalf;

/* The scroll that makes a line of the screen show this row of a half, which goes round at its end. The picture shows on
   a line the row after its scroll (video/picture.h). */
static s32 scroll_for(unsigned line, s32 row, MapHalf half)
{
    s32 in_half = (row % HALF_LINES + HALF_LINES) % HALF_LINES;

    return in_half + (s32)half * HALF_LINES - (s32)line - 1;
}

/*
 * How far down a layer of the map is on one of its lines. Layers 1 and 2 sway once in 16 lines, layer 3 in 8. The wave
 * moves on with the frames and with the scroll, so that it stays with the map. An earthquake shakes a layer that sways
 * like any other.
 */
static s32 map_scroll_down(unsigned layer, unsigned map_line)
{
    s32 scroll = map_scroll_y(layer);
    s32 shaken = scroll + field_shake.layer[layer];
    unsigned phase;

    if (!map_properties.layer_waves[layer]) {
        return shaken;
    }
    if (layer == LAYER_3) {
        phase = (field_frame_count_2 / 8u + (u8)scroll) % LAYER3_WAVE_PHASES;
        return shaken + layer3_wave_sway[phase + map_line % LAYER3_WAVE_PHASES];
    }
    phase = (field_frame_count_2 / 2u + (u8)scroll + (layer == LAYER_2 ? WAVE_PHASES / 2 : 0)) % WAVE_PHASES;
    return shaken + wave_sway[phase + map_line % WAVE_PHASES];
}

/* Whether a layer shows the window's cells on these lines and not the map's, and how far down they are. */
static bool window_scroll_down(unsigned layer, LinePart here, s32 *down)
{
    enum { TITLE_EVEN_LINES = 24, TITLE_FOOT = 40, TEXT_BELOW_DOWN = 184 };

    if (layer == LAYER_1 && here.part == PART_WINDOW) {
        *down = window_squeeze[message_window.drawn_step - 1][here.line];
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
    case PART_TEXT_ONLY:                /* the lines of text stand apart only once the window is open */
        *down = window_text_scroll[message_window.drawn_step == WINDOW_STEPS ? here.line : here.line % BAND_LINES];
        return true;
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

/*
 * @routine C0:42B6 FieldScrollUpdate
 * @routine C0:4032 FieldScrollTablesInit
 * WHAT IT DOES: Gives every line of the screen the three layers' scroll: the map's, with its waves and the earthquake,
 * and on the lines of the dialogue window or of a map's name that of the frame and the text.
 * HOW: Rows go round inside the half they belong to, the map's cells or the window's. Under coarse blocks every line of
 * a block shows the row of its first line; the blocks begin anew where the map does, below a window too.
 */
void FieldScrollUpdate(void)
{
    unsigned block_first = 0;           /* the line the present block begins at */
    bool on_map = false;

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        LinePart here = field_line_part(line);
        unsigned map_line = line >= MAP_FIRST_LINE ? line - MAP_FIRST_LINE : 0;
        bool was_on_map = on_map;

        on_map = here.part == PART_MAP;
        if (!on_map || !was_on_map || line - block_first >= map_mosaic) {
            block_first = line;
        }
        for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
            s32 *across = picture_lines((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer));
            s32 *down = picture_lines((nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer));
            s32 window_down;

            if (window_scroll_down(layer, here, &window_down)) {
                across[line] = 0;
                down[line] = scroll_for(line, (s32)line + 1 + window_down, WINDOW_HALF);
            } else {
                across[line] = map_scroll_x(layer) - LEFT_MARGIN;
                down[line] = scroll_for(line, (s32)block_first + 1 + map_scroll_down(layer, map_line), MAP_HALF);
            }
        }
    }
}
