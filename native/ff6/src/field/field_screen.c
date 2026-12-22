/* Turning the field's screen off and on, and the picture as a map needs it. */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "system/system.h"

/*
 * @routine C0:0374 FieldScreenOff
 * WHAT IT DOES: Blanks the screen and stops the frame work, before a map is brought in or another part of the game
 * takes over.
 */
void FieldScreenOff(void)
{
    picture.off = true;
    picture_lines_off_all();
    (void)system_frame_work(NULL);
}

/*
 * @routine C0:0386 FieldScreenOn
 * WHAT IT DOES: Lets the screen and the frame work run again, with the picture still dark for the fade to raise.
 */
void FieldScreenOn(void)
{
    static const FrameWork work = { .run = FieldVblank, .frames_late = 1 };

    picture.off = false;
    picture.brightness = 0;
    field_frame_shown = false;
    (void)system_frame_work(&work);
}

/*
 * @routine C0:0592 FieldSetScreen
 * WHAT IT DOES: Sets the picture up for a map, with the screen off: three layers, the third in front, sprites of 16 and
 * of 32 dots, what is not to be seen cut off at each side, and no colour mathematics there nor out of the light.
 */
void FieldSetScreen(void)
{
    picture_reset();
    picture.wide = true;
    picture.tall = true;
    picture.mode = 1;
    picture.layer_3_front = true;
    picture.layer[LAYER_1].tiles = &field_map_tiles;
    picture.layer[LAYER_2].tiles = &field_map_tiles;
    picture.layer[LAYER_3].tiles = &field_layer3_tiles;
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        picture.layer[layer].map = &map_layer_maps[layer][map_layers[layer].page];
    }
    picture.sprite_tiles = &field_sprite_tiles;
    picture.sprite_small = 16;
    picture.sprite_large = 32;

    picture.window[0] = (nshvc_window){ .left = MIDDLE_LEFT, .right = MIDDLE_RIGHT };   /* by line: field_cut */
    picture.window[1] = (nshvc_window){ .left = PICTURE_LEFT, .right = PICTURE_RIGHT };
    FieldLightWindows();
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_off = REGION_INSIDE;
}

/*
 * @routine C0:0FE9 FieldHideSprites
 * WHAT IT DOES: Empties the list of sprites.
 */
void FieldHideSprites(void)
{
    memset(field_sprites, 0, sizeof field_sprites);
}
