/* map_name_window.c: the band of the screen where a map's name is shown, put in and taken out. */
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * @routine C0:2EA8 MapNameOpenWindow
 * WHAT IT DOES: Puts the band for a map's name on the screen.
 */
void MapNameOpenWindow(void)
{
    map_title_shown = true;
}

/*
 * @routine C0:2FED MapNameCloseWindow
 * WHAT IT DOES: Takes the band with the map's name off the screen, if there is one, and has its text cleared. It goes
 * when an event is started on the map, and when its own clock runs out.
 */
void MapNameCloseWindow(void)
{
    if (!map_name_wanted) {
        return;
    }
    map_title_shown = false;
    map_name_wanted = false;
    map_name_clock = 0;
    dialog_state = DIALOG_NONE;
    dialog_clear_step = DIALOG_CLEAR_STEPS;
}
