/* special_sprites.c: drawing the objects that are one sprite with pictures of their own. */
#include "field/field_map.h"
#include "field/field_objects.h"

/*
 * @routine C0:64F5 ObjectDrawSpecial
 * WHAT IT DOES: Draws an object that is a single sprite of its own, small or large, with up to four pictures shown in
 * turn, at its own place or riding on another object.
 */
void ObjectDrawSpecial(const Object *object)
{
    static const u8 picture_masks[] = { [CLOCK_ONE] = 0, [CLOCK_MIRRORS] = 0, [CLOCK_TWO] = 1, [CLOCK_FOUR] = 3 };
    const SpecialPicture *special = &object->special;
    const Object *carrier = special->rides ? &objects[special->carrier] : object;
    unsigned layer = object->movement.on_layer_2 ? LAYER_2 : LAYER_1;
    unsigned tiles_across = special->large ? 4 : 2;
    s16 y = (s16)(object_dots_y(carrier) + special->shift_y - carrier->height - map_scroll_y(layer) - 1
                  - shake_objects - 8 + field_layer_slide_down(layer));
    s16 x = (s16)(object_dots_x(carrier) + special->shift_x - map_scroll_x(layer) + MIDDLE_LEFT
                  + field_layer_slide(layer));
    unsigned picture = field_frame_count >> 2 >> object->clock.slowness & picture_masks[object->clock.way];
    Sprite *sprite, *unused;

    if (!field_view_shows(x, y, 32, 32)) {
        return;
    }
    if (!SpriteTakePlaces(object->group, 1, &sprite, &unused)) {
        return;
    }
    *sprite = (Sprite){
        .x = x, .y = y, .tile = (u16)(SPRITE_TILES_MAP + special->place * 2 + picture * tiles_across),
        .palette = object->palette, .priority = object->upper_priority, .hflip = object->look.walks,
        .large = special->large, .shown = true
    };
}
