/* map_title.c: the map's name, shown on entering a map. */
#include "data/field_events_tables.h"
#include "field/field_map.h"

bool map_name_wanted;
u8 map_name_clock;

/* How many dots long a title is. */
static u8 title_width(const u8 *text)
{
    u8 width = 0;

#if JP
    enum { LETTER_DOTS = 12, FIRST_WHOLE_CODE = 0x20 };     /* a code below is the first half of a letter */

    while (*text != 0) {
        text += *text < FIRST_WHOLE_CODE ? 2 : 1;
        width = (u8)(width + LETTER_DOTS);
    }
#else
    while (*text != 0) {
        width = (u8)(width + letter_widths[*text]);
        text++;
    }
#endif
    return width;
}

/*
 * @routine C0:7FE5 MapShowTitle
 * WHAT IT DOES: On entering a map, draws its name in the middle of a band that stays 100 frames.
 * HOW: Nothing if no name is wanted or an event flag forbids it. The space left beside the text, halved, is where it
 * starts. Then the dialogue draws it, letter after letter, until it reports the end.
 */
void MapShowTitle(void)
{
    enum { SHOWN_FRAMES = 100, CELL_DOTS = 16, FLAG_NO_MAP_NAME = 0x1CE };

    map_name_clock = 0;
    if (event_flag(FLAG_NO_MAP_NAME) || !map_name_wanted) {
        map_name_wanted = false;
        return;
    }

    map_name_clock = SHOWN_FRAMES;
    dialog_script = block(&map_titles, map_properties.title).at;
    dialog_pen = (u8)(DIALOG_RIGHT_EDGE - title_width(dialog_script)) / 2;
    dialog_cell = dialog_pen / CELL_DOTS;
    do {
#if JP
        FieldDialogStep();
#else
        FieldDialogWrapAndStep();
#endif
    } while (dialog_state != DIALOG_ENDED);
    dialog_key_wait = DIALOG_KEY_NONE;
    dialog_clear_step = 0;
    MapNameOpenWindow();
}
