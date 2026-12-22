/* map_clearing.c: emptying the menu's maps, one screen of 32 by 32 cells at a time. */
#include "menu/menu_core.h"

/*
 * @routine C3:6A4E MenuClearMapScreen
 * @routine C3:6A15 MenuClearLayer1
 * @routine C3:6A19 MenuClearLayer1Second
 * @routine C3:6A1E MenuClearLayer1Third
 * @routine C3:6A23 MenuClearLayer1Fourth
 * @routine C3:6A28 MenuClearLayer2
 * @routine C3:6A2D MenuClearLayer2Second
 * @routine C3:6A32 MenuClearLayer2Third
 * @routine C3:6A3C MenuClearLayer3
 * @routine C3:6A41 MenuClearLayer3Second
 * @routine C3:6A46 MenuClearLayer3Third
 * @routine C3:6A4B MenuClearLayer3Fourth
 * WHAT IT DOES: Empties one screen of a layer's map.
 */
void MenuClearMap(u8 layer, u8 screen)
{
    enum { SIDE = 32 };
    bool right = screen == SCREEN_RIGHT || screen == SCREEN_BELOW_RIGHT;
    bool below = screen == SCREEN_BELOW || screen == SCREEN_BELOW_RIGHT;

    map_fill(&menu_maps[layer], right ? SIDE : 0, below ? SIDE : 0, SIDE, SIDE, (Cell){ .tile = 0 });
}
