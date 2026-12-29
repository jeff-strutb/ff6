/* From the list of pictures to sprites: each picture is made of several. */
#include "world/world_flight.h"

/* Places the parts of one picture from `sprite` on, and hands back the first sprite after them. A sprite's size stays
   as it was set for its place. */
static unsigned draw_picture(const WorldPicture *picture, unsigned sprite)
{
    const WorldPictureShape *shape = &world_picture_shapes[picture->shape];

    for (unsigned i = 0; i < shape->count; i++) {
        const WorldPicturePart *part = &world_picture_parts[shape->first + i];
        Sprite *to = &world_sprites[sprite++];

        to->x = (s16)(picture->x + part->x);
        to->y = (s16)(picture->y + part->y);
        to->tile = part->tile;
        to->palette = part->palette;
        to->priority = part->priority;
        to->hflip = part->hflip;
        to->vflip = part->vflip;
        to->shown = true;
    }
    return sprite;
}

/* Draws the first `count` pictures, then hides the sprites from there to `end`. */
static void draw_list(unsigned count, unsigned end)
{
    unsigned sprite = WORLD_SPRITE_PICTURES;

    for (unsigned i = 0; i < count; i++) {
        if (world_pictures[i].shape != WORLD_NO_SHAPE) {
            sprite = draw_picture(&world_pictures[i], sprite);
        }
    }
    for (; sprite < end; sprite++) {
        world_sprites[sprite].shown = false;
    }
}

/*
 * @routine EE:427C WorldPicturesDrawMap
 * WHAT IT DOES: Turns the first eight pictures of the list into sprites while the map is up: the party, what it rides
 * and what stands by.
 * HOW: The haze is drawn behind them, and the sprites that the original kept for it are not used.
 */
void WorldPicturesDrawMap(void)
{
    draw_list(WORLD_PICTURES_ON_MAP, WORLD_SPRITE_HAZE);
}

/*
 * @routine EE:4302 WorldPicturesDrawCut
 * WHAT IT DOES: Turns all ten pictures of the list into sprites, for walking and for scenes in which a picture may
 * leave the screen at the sides.
 * HOW: There is no haze then, and the sprites that the original kept for it are used too.
 */
void WorldPicturesDrawCut(void)
{
    draw_list(WORLD_PICTURES, SPRITES);
    world_haze.pieces = NULL;
}
