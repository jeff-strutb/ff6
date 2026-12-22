/* The event timer as it is shown in a battle: minutes and seconds in five tiles. */
#include "ff6.h"

enum { DIGIT_0 = VER(0xB4, 0x53), COLON = VER(0xC1, 0xCF), BLANK = 0xFF };

/* Turns a word in memory left through the carry. */
static bool rotate_left(u32 a, bool c)
{
    u16 v = rd16(a);

    wr16(a, (u16)(v << 1 | c));
    return (v & 0x8000) != 0;
}

/*
 * @routine C2:B8F3 BattleGfxDivideWords
 * WHAT IT DOES: Divides one 16-bit number by another.
 * HOW: Bit by bit, as on paper: the dividend moves up through $32, and whenever the divisor
 * fits it is taken off there and a 1 goes into the quotient. The dividend is used up. The
 * carry that comes in ends in its top bit and changes nothing else. If either number is 0
 * both results are 0.
 * WAITS: no.
 * Entry: $2C the dividend, $2E the divisor, c the carry.
 * Exit: $30 the quotient, $32 the remainder; the carry as given if a number was 0, else false.
 */
bool BattleGfxDivideWords(bool c)
{
    u16 rest;

    wr16(battle_nmi_scratch_3, 0);
    wr16(battle_nmi_scratch_4, 0);
    if (rd16(battle_nmi_scratch_1) == 0) {
        return c;
    }
    if (rd16(battle_nmi_scratch_2) == 0) {
        return c;
    }
    for (u16 bit = 0; bit != 16; bit++) {
        c = rotate_left(battle_nmi_scratch_1, c);
        (void)rotate_left(battle_nmi_scratch_4, c);
        c = true;
        rest = rd16(battle_nmi_scratch_4);
        rest = sub16(rest, rd16(battle_nmi_scratch_2), &c);
        wr16(battle_nmi_scratch_4, rest);
        if (!c) {
            rest = rd16(battle_nmi_scratch_4);
            rest += rd16(battle_nmi_scratch_2);
            wr16(battle_nmi_scratch_4, rest);
        }
        c = rotate_left(battle_nmi_scratch_3, c);
    }
    return c;
}

/*
 * @routine C2:B925 BattleGfxDrawTimer
 * WHAT IT DOES: Works out the five tiles of the event timer, once a second.
 * HOW: Only if bit 6 of $ECEF says that the timer is shown. $628F counts 60 frames down in
 * between, which with the frame of the drawing makes 61. The timer's frames at $1189 are
 * divided by 60 and again by 60. A minute's first digit is left blank when it is 0.
 * WAITS: no.
 * Entry: the carry goes into the first division, where it has no effect. Exit: nothing.
 */
void BattleGfxDrawTimer(bool c)
{
    enum { SHOWN = 0x40, A_SECOND = 60 };
    u8 minutes, seconds;

    if ((rd8(battle_timer_flags) & SHOWN) == 0) {
        return;
    }
    if (rd8(battle_timer_wait) != 0) {
        dec8(battle_timer_wait);
        return;
    }
    wr8(battle_timer_wait, A_SECOND);
    wr8(battle_nmi_scratch_1, rd8(timer_1_frames));
    wr8(battle_nmi_scratch_1 + 1, rd8(timer_1_frames + 1));
    wr16(battle_nmi_scratch_2, A_SECOND);
    c = BattleGfxDivideWords(c);
    wr16(battle_nmi_scratch_1, rd16(battle_nmi_scratch_3));
    wr16(battle_nmi_scratch_2, A_SECOND);
    (void)BattleGfxDivideWords(c);

    minutes = rd8(battle_nmi_scratch_3);
    wr8(battle_timer_tiles + 2, DIGIT_0 + minutes % 10);
    wr8(battle_timer_tiles, minutes >= 10 ? (u8)(DIGIT_0 + minutes / 10) : BLANK);
    seconds = rd8(battle_nmi_scratch_4);
    wr8(battle_timer_tiles + 8, DIGIT_0 + seconds % 10);
    wr8(battle_timer_tiles + 6, DIGIT_0 + seconds / 10);
    wr8(battle_timer_tiles + 4, COLON);
}
