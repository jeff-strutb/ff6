/* field_language.c: the map's screen put into the other language while it is shown (system/language.h). */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/* The signs of shops and inns are pictures of their own in each language, and stand in the map with tiles of their own.
   What the scrolling has just brought in is drawn with the rest. */
static void draw_map_anew(void)
{
    MapLoadGraphics();
    FieldLoadWindowGraphics();
    MapAnimationPutBack();
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (map_layers[layer].row == STRIP_BUILT) {
            map_layers[layer].row = STRIP_NONE;
        }
        if (map_layers[layer].column == STRIP_BUILT) {
            map_layers[layer].column = STRIP_NONE;
        }
    }
    MapDrawAllLayers();
}

/* The map's name stays for as long as it would have. */
static void show_title_anew(void)
{
    u8 frames_left = map_name_clock;

    DialogReset();
    MapShowTitle();
    map_name_clock = frames_left;
}

void FieldLanguageChanged(void)
{
    draw_map_anew();
    FieldTimerLoadDigits();
    if (map_title_shown) {
        show_title_anew();
    } else if (dialog_window_state == DIALOG_WINDOW_OPEN && dialog_state != DIALOG_NONE) {
        DialogReset();
        DialogOpenAgain();
    }
}
