/* The turned and tilted ground of the ending: mode 7 tables, one set of numbers for every two lines. */
#include "ff6.h"

/* The size of a signed number. */
static u16 size_of(u16 v)
{
    return (v & 0x8000) ? (u16)-v : v;
}

/* The divider's result with the sign of the number kept at `whole`. */
static u16 quotient_signed(u32 whole)
{
    u16 sign = rd16(whole);
    u16 quotient = rd16(RDDIVL);

    return (sign & 0x8000) ? (u16)-quotient : quotient;
}

/*
 * @routine C3:DDD2 EndingGroundTables
 * WHAT IT DOES: Works out the mode 7 tables that show the ground turned by an angle and seen at a
 * slant.
 * HOW: The angle's cosine and sine go to $CB and $C9, without sign and halved, and with sign to $EB
 * and $ED. From the last pair of lines up, both are divided by the high byte of a distance that
 * starts at $C5 and shrinks by $C7 each step. The cosines go to the table at $0602, the sines
 * to $07C4 and their negatives to $0986, each number twice. The hardware divider has its few
 * cycles between the last write and the read.
 * WAITS: no.
 * Entry: the angle at $C3, 256 to a turn; the distance at $C5; its step at $C7. Exit: nothing.
 */
void EndingGroundTables(void)
{
    enum { LAST_ENTRY = VER(0x01BE, 0x01C0), ENTRY_BYTES = 4 };
    u16 value;
    int at;

    value = EndingCosine(LO(rd16(ending_ground_angle)));
    wr16(menu_scratch_byte_1, value);
    wr16(menu_scratch_address_2, value);
    value = size_of(rd16(menu_scratch_byte_1));
    wr16(menu_scratch_byte_1, value);
    wr16(ending_ground_cosine, value >> 1);
    value = EndingSine(LO(rd16(ending_ground_angle)));
    wr16(menu_scratch_byte_1, value);
    wr16(menu_scratch_bank_2, value);
    value = size_of(rd16(menu_scratch_byte_1));
    wr16(menu_scratch_byte_1, value);
    wr16(ending_ground_sine, value >> 1);

    wr16(menu_scratch_address_1, rd16(ending_ground_distance));
    for (at = LAST_ENTRY; at >= 0; at -= ENTRY_BYTES) {
        u16 distance;

        wr16(WRDIVL, rd16(ending_ground_cosine));
        wr8(WRDIVB, rd8(menu_scratch_address_1 + 1));
        value = quotient_signed(menu_scratch_address_2);
        wr16(ending_ground_cosines + (u32)at, value);
        wr16(ending_ground_cosines + 2 + (u32)at, value);

        wr16(WRDIVL, rd16(ending_ground_sine));
        wr8(WRDIVB, rd8(menu_scratch_address_1 + 1));
        distance = rd16(menu_scratch_address_1);
        distance = (u16)(distance - rd16(ending_ground_step));
        wr16(menu_scratch_address_1, distance);
        value = quotient_signed(menu_scratch_bank_2);
        wr16(ending_ground_sines + (u32)at, value);
        wr16(ending_ground_sines + 2 + (u32)at, value);
        value = (u16)-value;
        wr16(ending_ground_sines_negative + (u32)at, value);
        wr16(ending_ground_sines_negative + 2 + (u32)at, value);
    }
}

/*
 * @routine C3:DE76 EndingCosine
 * WHAT IT DOES: Gives the cosine of an angle.
 * HOW: The sine a quarter turn further on.
 * WAITS: no.
 * Entry: A is the angle, 256 to a turn. Exit: A is the cosine, a signed fraction of $7FFF.
 */
u16 EndingCosine(u8 a)
{
    return EndingSine((u8)(a + 0x40));
}

/*
 * @routine C3:DE7A EndingSine
 * WHAT IT DOES: Gives the sine of an angle.
 * HOW: From a table of 256 words.
 * WAITS: no.
 * Entry: A is the angle, 256 to a turn. Exit: A is the sine, a signed
 * fraction of $7FFF.
 */
u16 EndingSine(u8 a)
{
    return rd16(sine_words + ((u32)a << 1));
}
