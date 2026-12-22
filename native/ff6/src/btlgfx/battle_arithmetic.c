/* battle_arithmetic.c: the display's own chance. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "data/world_rides_tables.h"

/*
 * @routine C1:185B BattleGfxRandom
 * WHAT IT DOES: A random byte for the display, apart from the battle's chance, so that effects do not change how a
 * battle goes.
 */
u8 BattleGfxRandom(void)
{
    return random_table[display_random_next++];
}
