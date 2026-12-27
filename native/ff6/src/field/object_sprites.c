/* object_sprites.c: making the sprites of a frame from the objects. */
#include "data/field_objects_tables.h"
#include "field/field_map.h"
#include "field/field_objects.h"

#include <string.h>

enum { OBJECTS_AT_ONCE = 24 };

Sprite field_sprites[SPRITES];
u8 field_frame_count;
u8 shake_objects;

/* A group of sprites has two parts of so many places each, and is filled from the last place down: who comes first in
   the order has the highest places and is drawn behind the others. */
typedef struct SpritePlaces {
    u8 upper, lower;                    /* where the parts begin */
    u8 count;
} SpritePlaces;
static const SpritePlaces sprite_places[] = {
    [GROUP_USUAL] = { 16, 64, 40 }, [GROUP_OVER] = { 0, 8, 8 }, [GROUP_UNDER] = { 112, 120, 8 }
};
static u8 places_left[COUNT(sprite_places)];    /* $D4, $D6, $D8 */

bool SpriteTakePlaces(SpriteGroup group, unsigned count, Sprite **upper, Sprite **lower)
{
    if (places_left[group] < count) {
        return false;
    }
    places_left[group] -= (u8)count;
    *upper = &field_sprites[sprite_places[group].upper + places_left[group]];
    *lower = &field_sprites[sprite_places[group].lower + places_left[group]];
    return true;
}

/* The places for a person's halves. The leader has some of his own, which put him right against a bridge and its
   people: his upper half goes before the others, or behind them under a bridge, the lower half always behind. */
static bool take_person_places(const Object *object, Sprite **upper, Sprite **lower)
{
    enum { HEAD_BEFORE = 62, HEAD_BEHIND = 110, FEET = 111 };

    if (object == leader_object() && object->group == GROUP_USUAL) {
        *upper = &field_sprites[leader_head_behind ? HEAD_BEHIND : HEAD_BEFORE];
        *lower = &field_sprites[FEET];
        return true;
    }
    return SpriteTakePlaces(object->group, 1, upper, lower);
}

void object_in_picture(const Object *object, s16 *x, s16 *y)
{
    unsigned layer = object->movement.on_layer_2 ? LAYER_2 : LAYER_1;

    *x = (s16)(object_dots_x(object) - map_scroll_x(layer) + MIDDLE_LEFT + field_layer_slide(layer));
    *y = (s16)(object_dots_y(object) - map_scroll_y(layer) - 1 - shake_objects - object->height
               + field_layer_slide_down(layer));
}

/*
 * @routine C0:5B8B SpriteBuildPerson
 * @routine C0:5938 SpriteOrderLeaderHalves
 * WHAT IT DOES: Makes the two sprites of an ordinary object, an upper and a lower half, if it is on the screen.
 */
static void SpriteBuildPerson(const Object *object)
{
    enum { HALF = 16 };
    const Pose *pose = &poses[object->pose_drawn];
    u16 tile = tile_slot_tile(object->tile_slot);
    u8 upper_priority = object->upper_priority, lower_priority = object->lower_priority;
    Sprite *upper, *lower;
    s16 x, y;

    object_in_picture(object, &x, &y);
    if (infusion_in_chamber(object, &x, &y)) {
        upper_priority = lower_priority = PRIORITY_FRONT;
    }
    if (!field_view_shows(x, y - HALF, HALF, 2 * HALF)) {
        return;
    }
    if (!take_person_places(object, &upper, &lower)) {
        return;
    }
    *upper = (Sprite){
        .x = x, .y = (s16)(y - HALF), .tile = tile, .palette = object->palette, .priority = upper_priority,
        .hflip = pose->upper_mirrored, .shown = true
    };
    *lower = (Sprite){
        .x = x, .y = y, .tile = (u16)(tile + 2), .palette = object->palette, .priority = lower_priority,
        .hflip = pose->lower_mirrored, .shown = true
    };
}

/*
 * @routine C0:5AEB SpriteBuildNext
 * WHAT IT DOES: Draws one object in the way of its kind, if it is shown.
 */
static void SpriteBuildNext(const Object *object)
{
    if (!object->state.shown || field_view_waits_outside(object)) {
        return;
    }
    if (object_is_special(object)) {
        ObjectDrawSpecial(object);
        return;
    }
    if (object->clock.on) {
        SpriteBuildPerson(object);
        return;
    }
    switch (object->look.vehicle) {
    case ON_FOOT:
        SpriteBuildPerson(object);
        break;
    case ON_CHOCOBO:
        ObjectDrawChocobo(object);
        break;
    case ON_ARMOR:
        ObjectDrawWalkingArmor(object);
        break;
    case ON_RAFT:
        ObjectDrawRaft(object);
        break;
    }
}

/*
 * @routine C0:5A2D SpriteBuildAll
 * @routine C0:5B34 SpriteBuildLoopEnd
 * WHAT IT DOES: Makes this frame's sprites from the first 24 objects of the order.
 * HOW: First the six objects whose pictures the next frame work puts among the tiles take over the pose chosen for
 * them.
 */
void SpriteBuildAll(void)
{
    unsigned first_slot = (object_frame_count & 3) * TILE_SLOTS_A_FRAME;

    memset(field_sprites, 0, sizeof field_sprites);
    for (unsigned slot = first_slot; slot < first_slot + TILE_SLOTS_A_FRAME; slot++) {
        u8 owner = tile_slot_objects[slot];

        if (owner != OBJECT_NOBODY) {
            objects[owner].pose_drawn = objects[owner].pose;
        }
    }
    for (unsigned group = 0; group < COUNT(sprite_places); group++) {
        places_left[group] = sprite_places[group].count;
    }
    for (unsigned i = 0; i < OBJECTS_AT_ONCE && i < object_order_length; i++) {
        current_object = object_order[i];
        SpriteBuildNext(&objects[current_object]);
    }
    infusion_place_rig();
}
