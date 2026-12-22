/* btlgfx_effects_tables.c: the sections of btlgfx_effects_tables.h. */
#include "data/btlgfx_effects_tables.h"

const u16 *fade_greys;
const u16 *fade_text_colours;
const u16 (*look_colours)[16];
const u16 *chosen_esper_pictures;
const TrailShare *trail_shares;
const PlanePicture *plane_pictures;

_Static_assert(sizeof(TrailShare) == 2, "TrailShare is not as the converter writes it");
_Static_assert(sizeof(PlanePicture) == 63 * 64 + 32 * 32, "PlanePicture is not as the converter writes it");

void data_bind_btlgfx_effects(void)
{
    DATA_BIND(fade_greys, "fade_greys", FADE_GREYS);
    DATA_BIND(fade_text_colours, "fade_text_colours", FADE_TEXT_COLOURS);
    DATA_BIND(look_colours, "look_colours", LOOK_COLOUR_SETS);
    DATA_BIND(chosen_esper_pictures, "chosen_esper_pictures", CHOSEN_ESPERS);
    DATA_BIND(trail_shares, "trail_shares", TRAIL_ROWS);
    DATA_BIND(plane_pictures, "plane_pictures", PLANE_PICTURES);
}
