/* The world map's sprites: clearing them and setting their sizes. */
#include <string.h>

#include "world/world_flight.h"

enum { LARGE_FIRST = WORLD_SPRITE_PICTURES, HAZE = WORLD_HAZE_ROWS * WORLD_HAZE_COLUMNS };

Sprite world_sprites[SPRITES];
WorldPicture world_pictures[WORLD_PICTURES];

static void hide(unsigned first, unsigned count)
{
    for (unsigned i = first; i < first + count; i++) {
        world_sprites[i].shown = false;
    }
}

/* The marks, the shadow and the small map are large; `rest_large` is for the sprites from the haze on. The pictures
   between them are made of small ones. */
static void set_sizes(bool rest_large)
{
    for (unsigned i = 0; i < SPRITES; i++) {
        world_sprites[i].large = i < LARGE_FIRST || (rest_large && i >= WORLD_SPRITE_HAZE);
    }
}

/*
 * @routine EE:3FC4 WorldSpritesInit
 * WHAT IT DOES: Hides every sprite. The haze along the horizon is set up whenever it is placed.
 */
void WorldSpritesInit(void)
{
    WorldSpritesHide();
}

/*
 * @routine EE:4015 WorldSpritesHide
 * WHAT IT DOES: Hides all sprites of the world map.
 */
void WorldSpritesHide(void)
{
    hide(0, SPRITES);
    world_side_haze_count = 0;
}

/*
 * @routine EE:4032 WorldSpriteSizesMapBoot
 * @routine EE:4074 WorldSpriteSizesMap
 * WHAT IT DOES: Sets the sprites' sizes for the world map: all are large but those of the pictures.
 */
void WorldSpriteSizesMap(void)
{
    set_sizes(true);
}

/*
 * @routine EE:40BE WorldSpriteSizesFlight
 * WHAT IT DOES: Sets the sprites' sizes for walking and for scenes: there is no haze, and what lies in its place may
 * be used for pictures, so it is small as they are.
 */
void WorldSpriteSizesFlight(void)
{
    set_sizes(false);
}

/*
 * @routine EE:40F0 WorldSpriteRowsHide
 * WHAT IT DOES: Hides the haze.
 */
void WorldSpriteRowsHide(void)
{
    hide(WORLD_SPRITE_HAZE, HAZE);
    world_side_haze_count = 0;
}

void world_shadow_hide(void)
{
    hide(WORLD_SPRITE_SHADOW, 2);
}

/*
 * @routine EE:4118 WorldPicturesClear
 * WHAT IT DOES: Clears the list of pictures the world map draws with sprites.
 */
void WorldPicturesClear(void)
{
    memset(world_pictures, 0, sizeof world_pictures);
}
