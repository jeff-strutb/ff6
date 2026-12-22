/* Sending a song's parts to the sound program: samples, instrument tables, and the song's own data. */
#include "ff6.h"

/* What a step of a block carries, as port 1 says when the block is opened. */
enum { TWO_BYTES = 2, THREE_BYTES = 3, BLOCK_END = 0xF0 };
enum { SONG_SAMPLES_END = 16 * 2, LOADED_END = 32 * 2 };

/* Opens a block: ports 2 and 3 have its address already. */
static void open_block(u8 kind)
{
    u8 count;

    wr8(APUIO1, kind);
    count = rd8(sound_port_count);
    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
    wr8(sound_port_count, (count + 1) & 0x7F);
}

/* Gives the sound program what is now in the ports. */
static void step(void)
{
    wr8(sound_port_count, SoundPortStep(rd8(sound_port_count)));
}

/* The next count sent is the end mark, which also opens the block after this one. */
static void end_block(void)
{
    wr8(sound_port_count, BLOCK_END);
}

/* Goes on to the next byte of ROM data at $1310, into the next bank at the end of one. */
static void step_on(u16 *offset)
{
    (*offset)++;
    if (*offset == 0) {
        inc8(sound_data_pointer + 2);
    }
}

/* Puts the next byte of ROM data at $1310 in a port of the sound processor, or in memory. */
static void send_byte(u32 to, u16 *offset)
{
    wr8(to, rd8(rd24(sound_data_pointer) + *offset));
    step_on(offset);
}

/* Builds at $1480 the start and loop addresses of the song's 16 samples, 0 for those not used. */
static void build_directory(void)
{
    u16 i;

    wr16(sound_data_pointer, PTR(sound_song_directory));
    for (i = 0; i != SONG_SAMPLES_END; i += 2) {
        u16 number = rd16(sound_song_samples + i);
        u16 start = 0;
        u16 loop = 0;
        u16 slot = LOADED_END;

        if (number != 0) {
            for (slot = 0; slot != LOADED_END; slot += 2) {
                if (rd16(sound_loaded_samples + slot) == number) {
                    break;
                }
            }
        }
        if (slot != LOADED_END) {
            start = rd16(sound_loaded_addresses + slot);
            loop = (u16)(start + rd16(sound_sample_loops + (u16)((number - 1) * 2)));
        }
        wr16(AT(0, rd16(sound_data_pointer)), start);
        inc16(sound_data_pointer);
        inc16(sound_data_pointer);
        wr16(AT(0, rd16(sound_data_pointer)), loop);
        inc16(sound_data_pointer);
        inc16(sound_data_pointer);
    }
}

/* Sends a word of a table for each of the song's 16 samples, as a block of its own. */
static void send_sample_words(u16 address, u32 table)
{
    u16 i;

    wr16(APUIO2, address);
    open_block(TWO_BYTES);
    for (i = 0; i != SONG_SAMPLES_END; i += 2) {
        u16 number = rd16(sound_song_samples + i);
        wr16(APUIO2, rd16(table + (u16)((number - 1) * 2)));
        step();
    }
    end_block();
}

/* Points $1310 at the bank of a song's data and hands back its offset there. */
static u16 find_song(void)
{
    u16 song = rd16(sound_operand_1) & 0x00FF;
    u16 entry;
    u16 offset;

    wr16(sound_looked_up_number, song);
    entry = (u16)(song * 2 + song);
    wr8(sound_data_pointer, rd8(sound_song_pointers + entry));
    wr8(sound_data_pointer + 1, rd8(sound_song_pointers + 1 + entry));
    wr8(sound_data_pointer + 2, rd8(sound_song_pointers + 2 + entry));
    offset = rd16(sound_data_pointer);
    wr8(sound_data_pointer, 0);
    wr8(sound_data_pointer + 1, 0);
    return offset;
}

/*
 * @routine C5:0374 SoundSendSample
 * WHAT IT DOES: Sends one sample to the sound program and notes where it lies and where the next can go.
 * HOW: Opens a block at the address noted for the place in the list, reads the sample's length from the
 * word in front of it, notes the length and the address after it, and sends three bytes a step.
 * The length must be a multiple of 3, which it is: samples come in parts of 9 bytes. The data may run
 * on into the next bank. The block is left to be ended by whatever is sent next.
 * WAITS: for the sound program after every step, without a limit.
 * Entry: X the place in the list of loaded samples, times 2; Y the sample's offset in the bank at $1312.
 * Exit: nothing.
 */
void SoundSendSample(u16 x, u16 y)
{
    u16 slot = x;
    u16 offset = y;
    bool carry = false;
    u16 left;
    u8 length;

    wr8(APUIO2, rd8(DP(sound_loaded_addresses, slot)));
    wr8(APUIO3, rd8(DP(sound_loaded_addresses + 1, slot)));
    open_block(THREE_BYTES);

    length = rd8(rd24(sound_data_pointer) + offset);
    wr8(sound_length_scratch, length);
    wr8(DP(sound_loaded_lengths, slot), length);
    wr8(DP(sound_loaded_addresses + 2, slot), add8(length, rd8(DP(sound_loaded_addresses, slot)), &carry));
    step_on(&offset);
    length = rd8(rd24(sound_data_pointer) + offset);
    wr8(sound_length_scratch + 1, length);
    wr8(DP(sound_loaded_lengths + 1, slot), length);
    wr8(DP(sound_loaded_addresses + 3, slot), add8(length, rd8(DP(sound_loaded_addresses + 1, slot)), &carry));
    step_on(&offset);

    left = rd16(sound_length_scratch);
    do {
        send_byte(APUIO1, &offset);
        send_byte(APUIO2, &offset);
        send_byte(APUIO3, &offset);
        step();
        left = (u16)(left - 3);
    } while (left != 0);
    end_block();
}

/*
 * @routine C5:03EA SoundSendSong
 * WHAT IT DOES: The second half of starting a song: tells the sound program where the song's
 * instruments are and how they sound, sends the song's data, and lets it play.
 * HOW: Four blocks of two bytes a step: the sample directory to $1B80, tunings to $1A40, envelopes
 * to $1AC0 (instruments 32 up in each table) and the song to $1C00. In between, the
 * song that played is noted as the one before, unless there was none, and the new one as the
 * one playing. A song of $1000 bytes or more runs over the effects at $2C00; $13F3 counts that, so
 * that they are sent again before the next song. An instrument that is not used is number 0, and
 * its tuning and envelope are read from ROM far past the tables, at C6:3D98 and C6:3E16; it does
 * no harm. A song of even length is sent with two bytes too many. At the end a pause makes up for
 * what was left of the wait.
 * WAITS: for the sound program after every step, without a limit; at the end at most $400 looks.
 * Entry: the request in $1300 to $1303, the song's samples in $1400; s1 and s3 are the caller's Y and A.
 * Exit: nothing.
 */
void SoundSendSong(u16 s1, u16 s3)
{
    enum { DIRECTORY = 0x1B80, TUNINGS = 0x1A40, ENVELOPES = 0x1AC0, SONG = 0x1C00, ROOM_FOR_SONG = 0x1000 };
    enum { TRIES = 0x400 };
    u16 i;
    u16 offset;
    u16 left;
    u16 tries;

    build_directory();
    wr16(APUIO2, DIRECTORY);
    open_block(TWO_BYTES);
    for (i = 0; i != 0x40; i += 2) {
        wr8(APUIO2, rd8(sound_song_directory + i));
        wr8(APUIO3, rd8(sound_song_directory + 1 + i));
        step();
    }
    end_block();
    send_sample_words(TUNINGS, sound_sample_tunings);
    send_sample_words(ENVELOPES, sound_sample_envelopes);

    if ((rd8(sound_playing_song) & 0x80) == 0) {
        wr16(sound_before_command, rd16(sound_playing_command));
        wr16(sound_before_operands, rd16(sound_playing_operands));
    }
    wr16(sound_playing_command, rd16(sound_command));
    wr16(sound_playing_operands, rd16(sound_operand_2));

    wr16(APUIO2, SONG);
    open_block(TWO_BYTES);
    offset = find_song();
    send_byte(sound_length_scratch, &offset);
    send_byte(sound_length_scratch + 1, &offset);
    left = rd16(sound_length_scratch);
    if (left >= ROOM_FOR_SONG) {
        inc8(sound_effects_gone);
    }
    do {
        send_byte(APUIO2, &offset);
        send_byte(APUIO3, &offset);
        step();
        left = (u16)(left - 2);
    } while ((s16)left >= 0);

    /* The end mark in ports 0 and 1 both: no other block follows. */
    wr8(APUIO1, BLOCK_END);
    wr8(APUIO0, BLOCK_END);
    tries = TRIES;
    while (rd8(APUIO0) != BLOCK_END) {
        tries--;
        if (tries == 0) {
            tries = TRIES;
            break;
        }
    }
    do { /* only a pause */
        tries--;
    } while (tries != 0);
    SoundRequestDone(s1, s3);
}
