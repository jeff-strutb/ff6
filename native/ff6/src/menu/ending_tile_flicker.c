/* ending_tile_flicker.c: tiles of the ending's ground that change every frame. */
#include "menu/ending_scenes.h"

static void put_tile(u32 x, u32 y, u16 tile)
{
    map_put(&ending_ground_map, x, y, (Cell){ .tile = tile });
}

/*
 * @routine C3:D0A8 EndingFlickerPairTask
 * @routine C3:D0D0 EndingFlickerPairSend
 * WHAT IT DOES: The task that changes two tiles of the ground every frame in the receding scene.
 */
bool EndingFlickerPairTask(MenuTask *task)
{
    bool odd = menu_blank_count % 2 != 0;

    (void)task;
    put_tile(3, 5, odd ? 0x51 : 0x59);
    put_tile(6, 4, odd ? 0x4F : 0x5A);
    return true;
}

/*
 * @routine C3:D0F2 EndingFlickerTask
 * @routine C3:D10E EndingFlickerSend
 * WHAT IT DOES: The task that changes one tile of the ground every frame in the producer's scene.
 */
bool EndingFlickerTask(MenuTask *task)
{
    (void)task;
    put_tile(18, 17, menu_blank_count % 2 != 0 ? 0x58 : 0x34);
    return true;
}
