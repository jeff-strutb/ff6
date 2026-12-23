/* tile_animation.c: map tiles that move: eight groups of four tiles, and the third layer's own picture. */
#include "field/field_map.h"

MovingTiles moving_tiles[MOVING_GROUPS];

static u16 layer3_clock;                /* $10D1: bits 9 to 11 pick the phase */

/*
 * @routine C0:8ED5 MapAnimationLoad
 * @routine C0:8EDC MapTileAnimationLoad
 * @routine C0:8FB1 MapLayer3AnimationLoad
 * WHAT IT DOES: Sets up all the moving tiles of a map and puts in the first pictures of the groups, and behind them
 * those of eight more groups that stand still.
 */
void MapAnimationLoad(void)
{
    const MovingTileSet *set = &moving_tile_sets[map_properties.moving_tiles];

    for (unsigned n = 0; n < MOVING_GROUPS; n++) {
        const MovingGroupSource *source = &set->moving[n];
        MovingTiles *group = &moving_tiles[n];

        group->clock = 0;
        group->speed = source->speed;
        for (unsigned picture = 0; picture < MOVING_PICTURES; picture++) {
            group->pictures[picture] = source->pictures[picture];
        }
        tiles_write(&field_map_tiles, MOVING_TILES_FIRST + n * GROUP_TILES, moving_tile_pictures[source->pictures[0]],
                    GROUP_TILES);
        tiles_write(&field_map_tiles, MOVING_TILES_FIRST + (MOVING_GROUPS + n) * GROUP_TILES,
                    moving_tile_pictures[set->still[n]], GROUP_TILES);
    }
    layer3_clock = 0;
}

static void put_present_picture(unsigned n)
{
    const MovingTiles *group = &moving_tiles[n];

    tiles_write(&field_map_tiles, MOVING_TILES_FIRST + n * GROUP_TILES,
                moving_tile_pictures[group->pictures[group->clock >> 9 & 3]], GROUP_TILES);
}

/* The groups as they are now, after the map's other tiles were loaded over them. */
void MapAnimationPutBack(void)
{
    const MovingTileSet *set = &moving_tile_sets[map_properties.moving_tiles];

    for (unsigned n = 0; n < MOVING_GROUPS; n++) {
        put_present_picture(n);
        tiles_write(&field_map_tiles, MOVING_TILES_FIRST + (MOVING_GROUPS + n) * GROUP_TILES,
                    moving_tile_pictures[set->still[n]], GROUP_TILES);
    }
}

/*
 * @routine C0:903F MapTileAnimationSend
 * WHAT IT DOES: On every other frame, moves the eight groups of moving tiles on and puts in their present pictures.
 */
void MapTileAnimationSend(void)
{
    if (!map_properties.tiles_move) {
        return;
    }
    for (unsigned n = 0; n < MOVING_GROUPS; n++) {
        moving_tiles[n].clock = (u16)(moving_tiles[n].clock + moving_tiles[n].speed);
        put_present_picture(n);
    }
}

/*
 * @routine C0:9178 MapLayer3AnimationSend
 * WHAT IT DOES: On the frames between, moves the third layer's picture on and puts in its present phase.
 */
void MapLayer3AnimationSend(void)
{
    if (map_properties.layer3_animation == 0) {
        return;
    }
    unsigned set = map_properties.layer3_animation - 1u;
    const Layer3Animation *animation = &layer3_animations[set];

    layer3_clock = (u16)(layer3_clock + animation->speed);
    tiles_write(&field_layer3_tiles, 0, &layer3_animation_tiles[set][animation->phases[layer3_clock >> 9 & 7]],
                animation->tiles);
}
