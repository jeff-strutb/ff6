/* Emptying the menu's tile maps in work RAM, one screen of 32 by 32 tiles at a time. */
#include "ff6.h"

/* Offsets of the screens from $7E:3849 on: four of layer 1, four of layer 2, four of layer 3. */
enum {
    LAYER_1_SECOND = 0x0800,
    LAYER_1_THIRD = 0x1000,
    LAYER_1_FOURTH = 0x1800,
    LAYER_2_FIRST = 0x2000,
    LAYER_2_SECOND = 0x2800,
    LAYER_2_THIRD = 0x3000,
    LAYER_3_FIRST = 0x4000,
    LAYER_3_SECOND = 0x4800,
    LAYER_3_THIRD = 0x5000,
    LAYER_3_FOURTH = 0x5800
};

/*
 * @routine C3:6A15 MenuClearLayer1
 * WHAT IT DOES: Empties the first screen of layer 1's tile map in work RAM.
 * HOW: The common part with its offset, 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer1(void)
{
    (void)MenuClearMapScreen(rd16(zero_word));
}

/*
 * @routine C3:6A19 MenuClearLayer1Second
 * WHAT IT DOES: Empties the second screen of layer 1's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer1Second(void)
{
    (void)MenuClearMapScreen(LAYER_1_SECOND);
}

/*
 * @routine C3:6A1E MenuClearLayer1Third
 * WHAT IT DOES: Empties the third screen of layer 1's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer1Third(void)
{
    (void)MenuClearMapScreen(LAYER_1_THIRD);
}

/*
 * @routine C3:6A23 MenuClearLayer1Fourth
 * WHAT IT DOES: Empties the fourth screen of layer 1's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer1Fourth(void)
{
    (void)MenuClearMapScreen(LAYER_1_FOURTH);
}

/*
 * @routine C3:6A28 MenuClearLayer2
 * WHAT IT DOES: Empties the first screen of layer 2's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: Y is 0.
 */
u16 MenuClearLayer2(void)
{
    return MenuClearMapScreen(LAYER_2_FIRST).y;
}

/*
 * @routine C3:6A2D MenuClearLayer2Second
 * WHAT IT DOES: Empties the second screen of layer 2's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer2Second(void)
{
    (void)MenuClearMapScreen(LAYER_2_SECOND);
}

/*
 * @routine C3:6A32 MenuClearLayer2Third
 * WHAT IT DOES: Empties the third screen of layer 2's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer2Third(void)
{
    (void)MenuClearMapScreen(LAYER_2_THIRD);
}

/*
 * @routine C3:6A3C MenuClearLayer3
 * WHAT IT DOES: Empties the first screen of layer 3's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer3(void)
{
    (void)MenuClearMapScreen(LAYER_3_FIRST);
}

/*
 * @routine C3:6A41 MenuClearLayer3Second
 * WHAT IT DOES: Empties the second screen of layer 3's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer3Second(void)
{
    (void)MenuClearMapScreen(LAYER_3_SECOND);
}

/*
 * @routine C3:6A46 MenuClearLayer3Third
 * WHAT IT DOES: Empties the third screen of layer 3's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 MenuClearLayer3Third(void)
{
    return MenuClearMapScreen(LAYER_3_THIRD).a;
}

/*
 * @routine C3:6A4B MenuClearLayer3Fourth
 * WHAT IT DOES: Empties the fourth screen of layer 3's tile map in work RAM.
 * HOW: The common part with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearLayer3Fourth(void)
{
    (void)MenuClearMapScreen(LAYER_3_FOURTH);
}

/*
 * @routine C3:6A4E MenuClearMapScreen
 * WHAT IT DOES: Empties one screen of a tile map in work RAM.
 * HOW: $400 words of 0 from $7E:3849 plus the offset on.
 * WAITS: no.
 * Entry: X is the screen's offset. Exit: A and Y are 0.
 */
struct r_a16_y16 MenuClearMapScreen(u16 x)
{
    u16 left;

    for (left = 0x400; left != 0; left--) {
        wr16(menu_layer1_map + x, 0);
        x = (u16)(x + 2);
    }
    return (struct r_a16_y16){ 0, 0 };
}
