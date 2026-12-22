/* Battle animations: palettes whose colours run, for the enemies. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * @routine C2:C115 BattleGfxScriptTurnedEnemyColours
 * WHAT IT DOES: Script command: puts one of a row of palettes into the first enemy palette.
 * HOW: The palettes are one another's colours moved on by a place, so that showing them in turn makes the colours run.
 */
void BattleGfxScriptTurnedEnemyColours(void)
{
    enum { PALETTE_COLOURS = 16 };
    const u16 *colours = running_enemy_palettes[anim_script[1]];

    for (int i = 0; i < PALETTE_COLOURS; i++) {
        battle_colours[COLOURS_ENEMIES + i] = colours[i];
    }
    anim_script++;
}
