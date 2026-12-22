/* The battle's sprite list. */
#include "ff6.h"

/*
 * @routine C1:07A3 BattleGfxClearSprites
 * WHAT IT DOES: Takes the sprites of the last frame off the screen before the next ones
 * are drawn.
 * HOW: Places them at line $E0. The hundred and seven sprites from $0320 on are written
 * as eight runs side by side and three more; the last nine of the list are not touched.
 * Their high bits, 27 bytes from $0501, are zeroed, all but the bit that makes the
 * last sprite of the 28th byte a large one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearSprites(void)
{
    enum { OFF_SCREEN = 0xE0E0, RUN_BYTES = 13 * 4 };

    for (u8 i = 0; i != 0x1B; i++) {
        wr8(sprite_high_bits + 1 + i, 0);
    }
    wr8(sprite_high_bits + 28, 0x80);
    for (u8 i = 0; i != RUN_BYTES; i += 4) {
        wr16(sprite_table + 32 + i, OFF_SCREEN);
        wr16(sprite_table + 84 + i, OFF_SCREEN);
        wr16(sprite_table + 136 + i, OFF_SCREEN);
        wr16(sprite_table + 188 + i, OFF_SCREEN);
        wr16(sprite_table + 240 + i, OFF_SCREEN);
        wr16(sprite_table + 292 + i, OFF_SCREEN);
        wr16(sprite_table + 344 + i, OFF_SCREEN);
        wr16(sprite_table + 396 + i, OFF_SCREEN);
    }
    wr16(sprite_table + 448, OFF_SCREEN);
    wr16(sprite_table + 452, OFF_SCREEN);
    wr16(sprite_table + 456, OFF_SCREEN);
}
