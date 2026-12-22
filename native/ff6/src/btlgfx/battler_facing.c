/* battler_facing.c: which way the figures look, told to the battle's rules. */
#include "btlgfx/btlgfx_party.h"

/*
 * @routine C2:B41A BattleGfxReportFacing
 * WHAT IT DOES: Tells the battle's rules which way every member and enemy looks: who is struck from behind goes by it.
 */
void BattleGfxReportFacing(void)
{
    members_facing_bits = 0;
    for (u8 member = 0; member < MEMBERS; member++) {
        members_facing_bits |= (u8)(member_figures[member].facing_right << member);
    }
    enemies_facing_bits = 0;
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemies_facing_bits |= (u8)((enemy_figures[enemy].faces_left == enemy_figures[enemy].mirror_now) << enemy);
    }
}
