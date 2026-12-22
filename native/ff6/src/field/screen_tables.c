/* How the field's screen is divided: which lines belong to the map, the dialogue, a map's name and the text below. */
#include "data/field_frame_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"

MessageWindow message_window;
bool map_title_shown;

static bool text_below;                 /* the lines under a picture that ends early are given over to the text */

/*
 * @routine C0:3821 FieldScreenTablesInit
 * WHAT IT DOES: Gives the whole screen to the map: no window, no name, no text below, and light everywhere.
 */
void FieldScreenTablesInit(void)
{
    message_window = (MessageWindow){ 0 };
    map_title_shown = false;
    text_below = false;
    FieldShapeSetsInit();
}

/*
 * @routine C0:39A8 FieldScreenSplitForText
 * WHAT IT DOES: On scenes that ask for it, gives the lowest 64 lines to the text alone. The picture above them is
 * darkened softly along its top and bottom edges (FieldColourLines).
 */
void FieldScreenSplitForText(void)
{
    text_below = event_flag(FLAG_TEXT_BELOW);
}

bool field_text_below(void)
{
    return text_below;
}

/* The map's line at which the window's drawing begins when it is so many steps open. The map's bands count from 1. */
static unsigned window_begins(unsigned step)
{
    return (message_window.first_row - 1 + WINDOW_STEPS - step) * BAND_LINES;
}

LinePart field_line_part_beside(unsigned line)
{
    unsigned map_line;

    if (line < MAP_FIRST_LINE || line >= MAP_FIRST_LINE + MAP_LINES) {
        return (LinePart){ PART_BLACK, 0 };
    }
    map_line = line - MAP_FIRST_LINE;
    if (text_below && map_line >= SHORT_MAP_LINES) {
        return (LinePart){ PART_TEXT_BELOW, (u8)(map_line - SHORT_MAP_LINES) };
    }
    return (LinePart){ PART_MAP, (u8)map_line };
}

/* What a line of the screen shows. The dialogue lies over a map's name, and both over the rest. */
LinePart field_line_part(unsigned line)
{
    unsigned map_line;

    if (line < MAP_FIRST_LINE || line >= MAP_FIRST_LINE + MAP_LINES) {
        return (LinePart){ PART_BLACK, 0 };
    }
    map_line = line - MAP_FIRST_LINE;

    if (message_window.step != 0) {
        unsigned first = window_begins(message_window.step);
        unsigned lines = (2u * message_window.step - 1) * BAND_LINES;

        if (map_line >= first && map_line < first + lines) {
            return (LinePart){
                .part = message_window.text_only ? PART_TEXT_ONLY : PART_WINDOW,
                .line = (u8)(map_line - window_begins(message_window.drawn_step))
            };
        }
    }
    if (map_title_shown && map_line < TITLE_LINES) {
        return (LinePart){ PART_TITLE, (u8)map_line };
    }
    if (text_below && map_line >= SHORT_MAP_LINES) {
        return (LinePart){ PART_TEXT_BELOW, (u8)(map_line - SHORT_MAP_LINES) };
    }
    return (LinePart){ PART_MAP, (u8)map_line };
}
