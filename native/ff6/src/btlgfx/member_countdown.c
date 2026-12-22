/* member_countdown.c: the number that counts down over a condemned member's head. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_party.h"
#include "data/btlgfx_party_tables.h"
#include <string.h>

u8 countdown_turn;

/*
 * @routine C2:BF8E BattleGfxDrawCountdown
 * @routine C2:BFD3 BattleGfxCopyMirroredDigit
 * @routine C2:BFDF BattleGfxCopyDigit
 * @routine C2:BFE9 BattleGfxCopyDigitTile
 * WHAT IT DOES: Puts a member's count over his head as two digits, ready for both ways he can face: for the other way
 * mirrored digits in the turned order, as the whole picture is mirrored later.
 */
static void draw_countdown(u8 member, u8 number)
{
    enum { TILES_DIGITS = 208, TILES_DIGITS_MIRRORED = 224 };       /* of shared_battle_tiles */
    const Tile *plain = &shared_battle_tiles[TILES_DIGITS];
    const Tile *mirrored = &shared_battle_tiles[TILES_DIGITS_MIRRORED];
    u8 tens = number / 10 % 10;
    u8 units = number % 10;

    countdown_tiles[member][0][0] = plain[tens];
    countdown_tiles[member][0][1] = plain[units];
    countdown_tiles[member][1][0] = mirrored[units];
    countdown_tiles[member][1][1] = mirrored[tens];
}

/*
 * @routine C2:BF53 BattleGfxShowCountdown
 * WHAT IT DOES: Every fourth frame brings the countdown over one member's head up to date, one member after the other.
 * A member without one has empty tiles there.
 */
void BattleGfxShowCountdown(void)
{
    enum { FRAMES_EACH = 4 };

    if (countdown_turn % FRAMES_EACH == 0) {
        u8 member = countdown_turn / FRAMES_EACH % MEMBERS;
        u8 countdown = member_panels[member].countdown;

        if (countdown != 0) {
            draw_countdown(member, countdown - 1);
        } else {
            memset(countdown_tiles[member], 0, sizeof countdown_tiles[member]);
        }
    }
    countdown_turn++;
}
