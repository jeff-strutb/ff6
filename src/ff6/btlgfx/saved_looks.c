/* Copies of the battle's colours and of the enemies' looks, kept while an effect changes
   them, and the order in which the battlers are drawn. */
#include "ff6.h"

enum { LOOKS_SIZE = 12 };

/*
 * @routine C1:94E2 BattleGfxKeepColours
 * WHAT IT DOES: Keeps a copy of all 256 colours.
 * HOW: Copies the 512 bytes that go to colour memory from $7E00 to $7C00.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxKeepColours(void)
{
    u8 v = 0;

    for (u16 i = 0; i != 0x200; i++) {
        v = rd8(battle_colours + i);
        wr8(battle_colours_kept + i, v);
    }
    return v;
}

/*
 * @routine C1:94F1 BattleGfxKeepEnemyLooks
 * WHAT IT DOES: Keeps a copy of the palette and priority of the six enemies.
 * HOW: Copies the 12 bytes at $80DB.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxKeepEnemyLooks(void)
{
    u8 v = 0;

    for (u16 i = 0; i != LOOKS_SIZE; i++) {
        v = rd8(enemy_sprite_flags + i);
        wr8(enemy_looks_kept + i, v);
    }
    return v;
}

/*
 * @routine C1:9500 BattleGfxRestoreEnemyLooks
 * WHAT IT DOES: Puts the enemies' palettes and priorities back from the copy.
 * HOW: Copies the 12 bytes at $810B.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxRestoreEnemyLooks(void)
{
    u8 v = 0;

    for (u16 i = 0; i != LOOKS_SIZE; i++) {
        v = rd8(enemy_looks_kept + i);
        wr8(enemy_sprite_flags + i, v);
    }
    return v;
}

/*
 * @routine C1:9579 BattleGfxOrderByDepth
 * WHAT IT DOES: Puts the ten battlers in the order in which they are drawn, those furthest
 * down the screen first, so that they stand before the others.
 * HOW: Makes a list of pairs, lower edge and number, 0 to 3 for the party and 4 to 9 for
 * the enemies, and sorts it by changing neighbours until a pass changes nothing. The drawing
 * clears $7B0C when it has taken the list; until then no new one is made. Also sets the
 * enemies' six bytes at $80E8 to $FF.
 * WAITS: no.
 * Entry: a's high byte goes on. Exit: 0, or $7B0C's value if nothing was done.
 */
u16 BattleGfxOrderByDepth(u16 a)
{
    enum { MEMBERS = 4, BATTLERS = 10, PAIR = 4 };
    u16 edge, next, number;
    u8 ready = rd8(depth_order_ready);
    u16 to = 0;

    if (ready != 0) {
        return W(HI(a), ready);
    }
    for (u16 i = 0; i != 12; i += 2) {
        wr8(enemy_sprite_flags_mask + i, 0xFF);
    }
    wr16(display_scratch_1, 0);
    for (u16 i = 0; to != PAIR * MEMBERS; i += 2, to += PAIR) {
        wr16(figures_by_depth + to, rd16(member_feet_y + i));
        wr16(figures_by_depth + 2 + to, rd16(display_scratch_1));
        inc16(display_scratch_1);
    }
    for (u16 i = 0; to != PAIR * BATTLERS; i += 2, to += PAIR) {
        wr16(figures_by_depth + to, rd16(enemy_depth_line + i));
        wr16(figures_by_depth + 2 + to, rd16(display_scratch_1));
        inc16(display_scratch_1);
    }
    do {
        wr16(display_scratch_1, 0);
        for (u16 i = 0; i != PAIR * (BATTLERS - 1); i += PAIR) {
            edge = rd16(figures_by_depth + i);
            if (edge < rd16(figures_by_depth + 4 + i)) {
                inc16(display_scratch_1);
                next = rd16(figures_by_depth + 4 + i);
                wr16(figures_by_depth + 4 + i, rd16(figures_by_depth + i));
                wr16(figures_by_depth + i, next);
                number = rd16(figures_by_depth + 6 + i);
                wr16(figures_by_depth + 6 + i, rd16(figures_by_depth + 2 + i));
                wr16(figures_by_depth + 2 + i, number);
            }
        }
    } while (rd16(display_scratch_1) != 0);
    inc8(depth_order_ready);
    return 0;
}
