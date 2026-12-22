/* The number that counts down over a condemned party member's head. */
#include "ff6.h"

/*
 * A member's picture has room for two extra tiles, laid down once for each way he can
 * face. The pictures of the ten digits lie ready in work RAM, as they are at $7F:BE00 on and
 * mirrored at $7F:C000 on.
 */

enum { TILE_WORDS = 16 };

/*
 * @routine C2:BF53 BattleGfxShowCountdown
 * WHAT IT DOES: Every fourth frame brings the countdown over one party member's head up to
 * date, one member after the other.
 * HOW: Bits 2 and 3 of the counter at $E9DB pick the member. $202A has his count, one more
 * than the number shown; with 0 his two tiles are blanked, for both ways he can face.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0 when a member was seen to, else the
 * counter's two low bits.
 */
u16 BattleGfxShowCountdown(u16 a)
{
    enum { BLANK_WORDS = 32 };
    u16 left = W(HI(a), rd8(countdown_turn) & 3);

    if (LO(left) == 0) {
        u8 member = (rd8(countdown_turn) >> 2) & 3;
        u8 count = rd8(member_countdown + W(HI(a), member));

        if (count != 0) {
            left = BattleGfxDrawCountdown(W(HI(a), count), W(HI(a), member));
        } else {
            u16 to = rd16(countdown_places + W(HI(a), member << 1));
            u16 i;

            for (i = 0; i != BLANK_WORDS; i++) {
                wr16(picture_ram + to, 0);
                wr16(picture_ram + 256 + to, 0);
                to += 2;
            }
            left = 0;
        }
    }
    inc8(countdown_turn);
    return left;
}

/*
 * @routine C2:BF8E BattleGfxDrawCountdown
 * WHAT IT DOES: Puts a member's count over his head as two digits, ready for both ways he
 * can face.
 * HOW: Tens by taking off ten again and again. For the usual way tens and units go to the
 * place from C2:BF43; for the other way the mirrored digits go to the place from C2:BF4B
 * in the turned order, as the whole picture is mirrored later.
 * WAITS: no.
 * Entry: the high byte of a, always 0; x, the member. Exit: 0.
 */
u16 BattleGfxDrawCountdown(u16 a, u16 x)
{
    u8 units = (u8)(rd8(member_countdown + x) - 1);
    u16 tens = 0;
    u16 member = W(HI(a), LO(x) << 1);
    u16 to;

    while (units >= 10) {
        units -= 10;
        tens++;
    }
    wr8(display_scratch_1, units);
    wr16(display_scratch_2, tens);

    to = rd16(countdown_places + member);
    to = BattleGfxCopyDigit(LO(rd16(display_scratch_2)), to);
    (void)BattleGfxCopyDigit(LO(rd16(display_scratch_1)), to);

    to = rd16(countdown_places_mirrored + member);
    to = BattleGfxCopyMirroredDigit(LO(rd16(display_scratch_1)), to);
    (void)BattleGfxCopyMirroredDigit(LO(rd16(display_scratch_2)), to);
    return 0;
}

/*
 * @routine C2:BFD3 BattleGfxCopyMirroredDigit
 * WHAT IT DOES: Copies the mirrored picture of a digit into a figure.
 * HOW: The digit's place comes from the table at C2:C013.
 * WAITS: no.
 * Entry: a, the digit; x, where to, in bank $7F. Exit: the place after it.
 */
u16 BattleGfxCopyMirroredDigit(u8 a, u16 x)
{
    return BattleGfxCopyDigitTile(rd16(digit_tile_places_mirrored + (a << 1)), x);
}

/*
 * @routine C2:BFDF BattleGfxCopyDigit
 * WHAT IT DOES: Copies the picture of a digit into a figure.
 * HOW: The digit's place comes from the table at C2:BFFF.
 * WAITS: no.
 * Entry: a, the digit; x, where to, in bank $7F. Exit: the place after it.
 */
u16 BattleGfxCopyDigit(u8 a, u16 x)
{
    return BattleGfxCopyDigitTile(rd16(digit_tile_places + (a << 1)), x);
}

/*
 * @routine C2:BFE9 BattleGfxCopyDigitTile
 * WHAT IT DOES: Copies one tile of 16 colours inside bank $7F.
 * HOW: 16 words, counted down at $14.
 * WAITS: no.
 * Entry: a, where from; s1, where to. Exit: the place after the copy.
 */
u16 BattleGfxCopyDigitTile(u16 a, u16 s1)
{
    u16 from = a;
    u16 to = s1;

    wr16(display_scratch_3, TILE_WORDS);
    do {
        wr16(picture_ram + to, rd16(picture_ram + from));
        to += 2;
        from += 2;
    } while (dec16(display_scratch_3) != 0);
    return to;
}
