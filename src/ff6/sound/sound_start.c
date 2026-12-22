/* At reset: the sound program and what goes with it, sent through the sound processor's boot program. */
#include "ff6.h"

/* Waits until the sound processor has answered with the number it was given. */
static void wait_for_answer(u8 count)
{
    while (rd8(APUIO0) != count) {
    }
}

/*
 * Sends one block's bytes the way the boot program takes them: the byte in
 * port 1, its number in port 0. `block` is the block's offset in the table of
 * addresses. Hands back the number that opens the next block: past the last
 * one's, and never 0.
 */
static u8 send_boot_block(u16 block)
{
    bool carry = false;
    u8 count = 0;
    u16 offset = 2;
    u8 length;

    wr8(sound_data_pointer, rd8(sound_boot_blocks + block));
    wr8(sound_data_pointer + 1, rd8(sound_boot_blocks + 1 + block));
    wr8(sound_data_pointer + 2, BANK(sound_boot_blocks));
    /* The block starts with its length; the end is counted from that word. */
    length = rd8(rd24(sound_data_pointer));
    wr8(sound_length_scratch, add8(length, 2, &carry));
    length = rd8(rd24(sound_data_pointer) + 1);
    wr8(sound_length_scratch + 1, add8(length, 0, &carry));
    do {
        wr8(APUIO1, rd8(rd24(sound_data_pointer) + offset));
        wr8(APUIO0, count);
        wait_for_answer(count);
        count++;
        offset++;
    } while (offset != rd16(sound_length_scratch));

    count = (u8)(count + 3);
    if (count == 0) {
        count = 1;
    }
    return count;
}

/*
 * @routine C5:0000 SoundDoorStart
 * WHAT IT DOES: Door to the routine that starts the sound processor.
 * HOW: A jump at a fixed place at the head of the bank.
 * WAITS: for the sound processor, as SoundStart does.
 * Entry: nothing. Exit: nothing.
 */
void SoundDoorStart(void)
{
    SoundStart();
}

/*
 * @routine C5:0034 SoundStart
 * WHAT IT DOES: Brings the sound processor up at reset: sends it the sound program, the game's
 * effects and the eight samples that are always there, starts it, and sets up the S-CPU's
 * record of what the sound processor holds.
 * HOW: Writes $FF and $F0 to ports 0 and 1 until the boot program's $AA and $BB show: after a
 * reset button the sound program is still running, and that pair sends it back to the boot program.
 * Six blocks follow, their ROM addresses at C5:0010 and their targets at C5:001C: program
 * to $0200, effects to $2C00, samples to $4800, their directory to $1B00, envelopes to $1A80,
 * tunings to $1A00. Each has its length in front. Then the boot program is told to
 * jump to $0200. $7E:1300 to $13FF is cleared from the top down, the song now playing is
 * set to $FF for none, and the first free place for a song's samples is put after the fixed ones. The
 * echo delay starts at 5, which puts the start of the echo buffer, the samples' limit, at $CD00.
 * WAITS: for the sound processor after every byte, without a limit; then a short fixed pause.
 * Entry: nothing. Exit: nothing; every register is as it was.
 */
void SoundStart(void)
{
    enum { BLOCKS_END = 6 * 2, FIRST_COUNT = 0xCC, PROGRAM = 0x0200, SAMPLES = 0x4800, ECHO_DELAY = 5 };
    u8 count = FIRST_COUNT;
    u16 block;
    u16 i;
    u16 first_free;

    do {
        wr16(APUIO0, 0xF0FF);
    } while (rd16(APUIO0) != 0xBBAA);

    for (block = 0; block != BLOCKS_END; block += 2) {
        wr8(APUIO2, rd8(sound_boot_targets + block));
        wr8(APUIO3, rd8(sound_boot_targets + 1 + block));
        wr8(APUIO1, count);
        wr8(APUIO0, count);
        wait_for_answer(count);
        count = send_boot_block(block);
    }

    /* A 0 in port 1 means: no more blocks, jump there. */
    wr16(APUIO2, PROGRAM);
    wr8(APUIO1, 0);
    wr8(APUIO0, count);
    wait_for_answer(count);
    wr8(APUIO0, 0);

    for (i = 0x100; i != 0; i--) {
        wr8(sound_area_base + i, 0);
    }
    wr8(sound_playing_song, 0xFF);
    first_free = (u16)(rd16(sound_fixed_samples_length) + SAMPLES);
    wr16(sound_song_samples_start, first_free);
    wr16(sound_loaded_addresses, first_free);

    for (i = 0x800; i != 0; i--) { /* gives the program time to set itself up */
    }

    wr8(sound_start_mark_low, 0);
    wr8(sound_start_mark_high, 0xC5);
    /* The echo buffer ends at $F500 and has 2 KB for each step of the delay. */
    wr8(sound_echo_delay, ECHO_DELAY);
    wr8(sound_echo_start + 1, 0xF5 - ECHO_DELAY * 8);
    wr8(sound_echo_start, 0);
    SoundRequestDone(0, 0); /* the saved Y and A, which go back as they were */
}
