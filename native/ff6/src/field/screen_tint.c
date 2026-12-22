/* The coloured light laid over the field: its beginning, and the map's own setting. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"

ScreenTint screen_tint;
u8 main_layers;

/*
 * @routine C0:1123 FieldTintStart
 * WHAT IT DOES: Starts to tint the screen, as an event says: which parts of the light, how fast and how strong.
 * HOW: The eight strengths of an order are 3, 7, 11 and so on up to 31. The strength it has now stays.
 */
void FieldTintStart(u8 order)
{
    screen_tint.parts = order & (TINT_RED | TINT_GREEN | TINT_BLUE);
    screen_tint.most = (u8)((order & 7) * 4 + 3);
    screen_tint.step = tint_speeds[(order >> 3) & 3];
    screen_tint.growing = true;
}

/*
 * @routine C0:1638 FieldTintLoadMapSetting
 * WHAT IT DOES: Sets the colour mathematics and the layers on both screens as the map asks for them.
 * HOW: Layer 1 is always shown. While a tint is on, its own settings stay in use, and the map's come in when it ends.
 */
void FieldTintLoadMapSetting(void)
{
    const MapScreens *screens = &map_screens[map_properties.colour_math];

    layer_math_kept = (LayerMath){ screens->math_subtract, screens->math_half, screens->math_layers };
    sub_layers_kept = screens->sub;
    main_layers = screens->main | SHOW_1;
    if (!screen_tint_runs()) {
        layer_math = layer_math_kept;
        sub_layers = sub_layers_kept;
    }
}
