/*
 * level_report.c: telling the S-CPU how loud each voice is at this moment.
 */
#include "driver.h"

/* One side's loudness as three bits: the voice's output times its volume. */
static u8 loudness(u8 output, u8 volume)
{
    return scale((u8)(volume << 1), output) & 0x70;
}

/*
 * @routine SPC:10DF ReportLevels
 * WHAT IT DOES: In report mode (command $FF, 1) answers the S-CPU with a level meter of
 * the voices in place of the usual answers: four voices each tick, voices 0 to 3 and 4
 * to 7 in turn.
 * HOW: Each port gets one voice: the DSP's output of the voice times its left volume in
 * bits 4 to 6 and its right in bits 0 to 2. Bit 7 is set for voices 4 to 7. zTemp to
 * zTemp + 3 collect the answer, zTemp + 5 and zTemp + 6 walk through it and through
 * zVoiceLevels. The output is signed, but is multiplied as if it were not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void ReportLevels(void)
{
    enum { VALUE = zTemp + 4, TO = zTemp + 5, FROM = zTemp + 6 };
    u8 from = zVoiceLevels;
    u8 end;

    wr8(TO, zTemp);
    wr8(zTemp2, 0);
    if (rd8(zModeFlags) & MODE_REPORT_HALF) {
        wr8(zVoiceBit, DSP_OUTPUT + 4 * DSP_VOICE);
        from += 8;
        set_bits(zTemp2, 0x80);
    } else {
        wr8(zVoiceBit, DSP_OUTPUT);
    }
    wr8(FROM, from);
    wr8(zVoiceQueue, from + 8);

    do {
        u8 output, value, to;

        from = rd8(FROM);
        copy8(DSP_ADDRESS, zVoiceBit);
        output = rd8(DSP_DATA);
        wr8(VALUE, loudness(output, rd8(from)));
        value = loudness(output, rd8((u8)(from + 1)));
        wr8(FROM, from + 2);
        to = rd8(TO);
        value >>= 4;
        value |= rd8(VALUE);
        value |= rd8(zTemp2);
        wr8(to, value);
        wr8(TO, to + 1);
        wr8(zVoiceBit, rd8(zVoiceBit) + DSP_VOICE);
        end = rd8(zVoiceQueue);
    } while (rd8(FROM) != end);
    wr16(PORT0, rd16(zTemp));
    wr16(PORT2, rd16(zTemp + 2));
    flip_bits(zModeFlags, MODE_REPORT_HALF);
}
