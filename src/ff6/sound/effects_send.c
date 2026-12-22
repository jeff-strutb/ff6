/* Sending the game's effects again after a long song, and the step that every transfer is made of. */
#include "ff6.h"

/*
 * @routine C5:0640 SoundSendEffects
 * WHAT IT DOES: Sends the sequences of the game's effects to the sound program once more, after a song
 * that was so long that it was loaded over them.
 * HOW: Command $FE makes the sound program ready to receive; then one block to $2C00, two bytes a
 * step, from C5:205E with its length in front, and the end mark in ports 0 and 1. Clears the note
 * at $13F3 that the effects are gone.
 * WAITS: for the sound program after every step, without a limit; at the end at most $400 looks.
 * Entry: nothing. Exit: nothing.
 */
void SoundSendEffects(void)
{
    enum { RECEIVE = 0xFE, FIRST_COUNT = (RECEIVE + 1) & 0x7F, EFFECTS = 0x2C00, TWO_BYTES = 2, END = 0xF0 };
    u16 offset;
    u16 tries;

    do {
        wr8(APUIO0, RECEIVE);
    } while (rd8(APUIO0) != RECEIVE);

    wr16(APUIO2, EFFECTS);
    wr8(APUIO1, TWO_BYTES);
    wr8(APUIO0, FIRST_COUNT);
    while (rd8(APUIO0) != FIRST_COUNT) {
    }
    wr8(sound_port_count, (FIRST_COUNT + 1) & 0x7F);

    wr8(sound_length_scratch, rd8(sound_effects_length));
    wr8(sound_length_scratch + 1, rd8(sound_effects_length + 1));
    offset = 0;
    do {
        wr8(APUIO2, rd8(sound_effects_data + offset));
        wr8(APUIO3, rd8(sound_effects_data + 1 + offset));
        offset += 2;
        wr8(sound_port_count, SoundPortStep(rd8(sound_port_count)));
    } while (offset != rd16(sound_length_scratch));

    wr8(APUIO1, END);
    wr8(APUIO0, END);
    for (tries = 0x400; tries != 0; tries--) {
        if (rd8(APUIO0) == END) {
            break;
        }
    }
    wr8(sound_effects_gone, 0);
}

/*
 * @routine C5:06A9 SoundPortStep
 * WHAT IT DOES: One step of a transfer: tells the sound program that the other ports are filled, and waits
 * until it has taken them.
 * HOW: Puts the count in port 0 and waits for it to come back. The next count stays below $80, so
 * that it is never taken for the end mark $F0; the first one after that mark is $71.
 * WAITS: for the sound program's answer, without a limit.
 * Entry: A the count. Exit: A the count for the next step.
 */
u8 SoundPortStep(u8 a)
{
    u8 count = a;

    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
    return (count + 1) & 0x7F;
}
