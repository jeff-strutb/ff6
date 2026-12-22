/* Playing a song: what it needs of samples, what the sound processor has, and making room for the rest. */
#include "ff6.h"

/* Offsets in the lists of words: 32 places for loaded samples, 16 samples to a song. */
enum { LOADED_END = 32 * 2, SONG_END = 16 * 2 };

/* Moves a 16-bit pointer in work RAM on by one word. */
static void next_word(u32 pointer)
{
    inc16(pointer);
    inc16(pointer);
}

/* Points $1310 at the bank of a sample (numbers start at 1) and hands back its offset there. */
static u16 find_sample(u16 number)
{
    u16 before = (u16)(number - 1);
    u16 entry;
    u16 offset;

    wr16(sound_looked_up_number, before);
    entry = (u16)(before * 2 + before);
    wr8(sound_data_pointer, rd8(sound_sample_pointers + entry));
    wr8(sound_data_pointer + 1, rd8(sound_sample_pointers + 1 + entry));
    wr8(sound_data_pointer + 2, rd8(sound_sample_pointers + 2 + entry));
    offset = rd16(sound_data_pointer);
    wr8(sound_data_pointer, 0);
    wr8(sound_data_pointer + 1, 0);
    return offset;
}

/* Is a sample (or an empty place, for 0) among the loaded ones? Looks from the top down. */
static bool is_loaded(u16 number)
{
    u16 slot;

    for (slot = LOADED_END; slot != 0; slot -= 2) {
        if (rd16(sound_port_count + slot) == number) {
            return true;
        }
    }
    return false;
}

/* Copies the song's 16 sample numbers to $1400, and those not yet loaded to $1420. */
static void list_samples(void)
{
    u16 i;
    u16 entry;

    /* Words written at every byte, so the last byte of the list at $1400 is cleared too. */
    for (i = SONG_END; i != 0; i--) {
        wr16(sound_song_samples + 30 + i, 0);
    }
    wr16(sound_data_pointer, PTR(sound_song_samples));
    wr16(sound_data_pointer + 2, PTR(sound_missing_samples));
    entry = (u16)((rd16(sound_command) & 0xFF00) >> 3); /* the song's number times 32 */
    wr16(sound_length_scratch, (u16)(entry + SONG_END));
    do {
        u16 number = rd16(sound_song_sample_lists + entry);
        wr16(AT(0, rd16(sound_data_pointer)), number);
        next_word(sound_data_pointer);
        if (!is_loaded(number)) {
            wr16(AT(0, rd16(sound_data_pointer + 2)), number);
            next_word(sound_data_pointer + 2);
        }
        entry += 2;
    } while (entry != rd16(sound_length_scratch));
}

/* Adds up in $131C the lengths of the samples that have still to come. */
static void add_missing_lengths(void)
{
    u16 i;

    wr16(sound_length_scratch, 0);
    for (i = 0; i != SONG_END; i += 2) {
        u16 number = rd16(sound_missing_samples + i);
        u16 offset;
        u8 low;
        u8 high;

        if (number == 0) {
            break;
        }
        offset = find_sample(number);
        low = rd8(rd24(sound_data_pointer) + offset);
        offset++;
        if (offset == 0) {
            inc8(sound_data_pointer + 2);
        }
        high = rd8(rd24(sound_data_pointer) + offset);
        wr16(sound_length_scratch, (u16)(W(high, low) + rd16(sound_length_scratch)));
    }
}

/* The offset just after the last loaded sample; 0 if there is none. */
static u16 after_last_loaded(void)
{
    u16 slot;

    for (slot = LOADED_END; slot != 0; slot -= 2) {
        if (rd16(DP(sound_port_count, slot)) != 0) {
            break;
        }
    }
    return slot;
}

/* Do the missing samples fit between the last loaded one and the echo buffer? */
static bool missing_samples_fit(void)
{
    bool carry = false;
    u16 slot = after_last_loaded();
    u16 end;

    if (slot == 0) {
        return true;
    }
    end = rd16(DP(sound_loaded_addresses, slot));
    end = add16(end, rd16(sound_length_scratch), &carry);
    return !carry && end < rd16(sound_echo_start);
}

/* Takes off the list every loaded sample that the song does not use. */
static void forget_unused_samples(void)
{
    u16 slot;
    u16 i;

    for (slot = 0; slot != LOADED_END; slot += 2) {
        u16 number = rd16(DP(sound_loaded_samples, slot));
        if (number == 0) {
            break;
        }
        for (i = 0; i != SONG_END; i += 2) {
            if (rd16(sound_song_samples + i) == number) {
                break;
            }
        }
        if (i == SONG_END) {
            wr16(DP(sound_loaded_samples, slot), 0);
        }
    }
}

/* Gives the sound program the word now in ports 2 and 3. */
static void step(void)
{
    wr8(sound_port_count, SoundPortStep(rd8(sound_port_count)));
}

/* Has the sound program move the sample at `from` down to the empty place `to`. */
static void move_sample(u16 to, u16 from, u16 number)
{
    u16 target;
    u16 length;

    wr16(DP(sound_loaded_samples, to), number);
    wr16(DP(sound_loaded_samples, from), 0);
    wr16(APUIO2, rd16(DP(sound_loaded_addresses, from)));
    step();
    target = rd16(sound_loaded_addresses + to);
    wr16(APUIO2, target);
    wr16(sound_loaded_addresses + 2 + to, (u16)(target + rd16(DP(sound_loaded_lengths, from))));
    step();
    length = rd16(DP(sound_loaded_lengths, from));
    wr16(APUIO2, length);
    wr16(sound_loaded_lengths + to, length);
    step();
}

/* Closes the gaps between the samples that stay, here and in the sound processor's memory. */
static void close_gaps(void)
{
    u16 gap;
    u16 slot;

    for (gap = 0; gap != LOADED_END; gap += 2) {
        if (rd16(DP(sound_loaded_samples, gap)) == 0) {
            break;
        }
    }
    wr16(sound_length_scratch, gap);
    if (after_last_loaded() == rd16(sound_length_scratch)) {
        return;
    }
    for (gap = 0; gap != LOADED_END; gap += 2) {
        u16 number = 0;

        if (rd16(sound_loaded_samples + gap) != 0) {
            continue;
        }
        for (slot = (u16)(gap + 2); slot != LOADED_END; slot += 2) {
            number = rd16(DP(sound_loaded_samples, slot));
            if (number != 0) {
                break;
            }
        }
        if (slot == LOADED_END) {
            break;
        }
        move_sample(gap, slot, number);
    }
    wr8(sound_port_count, 0xF0);
}

/* Sends the missing samples to the places after the loaded ones. */
static void send_missing_samples(void)
{
    u16 slot;
    u16 i;

    for (slot = 0; slot != LOADED_END; slot += 2) {
        if (rd8(DP(sound_loaded_samples, slot)) == 0) {
            break;
        }
    }
    if (slot == LOADED_END) {
        /* No place is empty: forget them all and start from the first. */
        for (; slot != 0; slot--) {
            wr8(DP(sound_loaded_samples_base, slot), 0);
        }
    }
    for (i = 0; i != SONG_END; i += 2) {
        u16 number = rd16(sound_missing_samples + i);
        if (number == 0) {
            break;
        }
        wr16(DP(sound_loaded_samples, slot), number);
        SoundSendSample(slot, find_sample(number));
        slot += 2;
    }
}

/*
 * @routine C5:0180 SoundPlaySong
 * WHAT IT DOES: Starts a song. Works out which samples it needs that the sound processor does not
 * have yet, makes room for them, sends them, and goes on to send the song itself.
 * HOW: Nothing happens if the song is playing already or its number is too high. If the
 * song before was so long that it ran over the effects at $2C00, they are sent again first, except
 * from song $53 to $54, which are both that long. The command is then sent and the
 * sound program waits for data. The song's 16 sample numbers (C5:3F95, 0 for none) are held against the 32
 * samples loaded at most, listed at $1320 with their lengths at $1360 and addresses at $13A0. If the missing
 * ones would reach into the echo buffer, samples the song does not use are dropped
 * from the list and the sound program moves the rest together (block kind 7: source, target, length).
 * Whether they fit after that is not looked at again, nor whether the list of 32 runs over.
 * WAITS: for the sound program after every step, without a limit.
 * Entry: command, song and volume in $1300 to $1302; s1 and s3 are the caller's Y and A.
 * Exit: nothing.
 */
void SoundPlaySong(u16 s1, u16 s3)
{
    enum { LONG_SONG = 0x53, LONG_SONG_AFTER = 0x54, MOVE_BLOCK = 7 };
    u8 song = rd8(sound_operand_1);
    u8 command;

    if (song == rd8(sound_playing_song)) {
        SoundRequestDone(s1, s3);
        return;
    }
    if (song >= rd8(sound_song_count)) {
        SoundRequestDone(s1, s3);
        return;
    }
    SoundKeepSongAside();

    if (rd8(sound_operand_1) != LONG_SONG_AFTER || rd8(sound_playing_song) != LONG_SONG) {
        if (rd8(sound_effects_gone) != 0) {
            SoundSendEffects();
        }
    }

    wr8(APUIO2, rd8(sound_operand_2));
    wr8(APUIO1, rd8(sound_operand_1));
    command = rd8(sound_command);
    wr8(APUIO0, command);
    while (rd8(APUIO0) != command) {
    }
    wr8(sound_port_count, (command + 1) & 0x7F);

    list_samples();
    if (rd16(sound_missing_samples) != 0) {
        add_missing_lengths();
        if (!missing_samples_fit()) {
            wr8(APUIO1, MOVE_BLOCK);
            forget_unused_samples();
            close_gaps();
        }
        send_missing_samples();
    }
    SoundSendSong(s1, s3);
}

/*
 * @routine C5:061F SoundKeepSongAside
 * WHAT IT DOES: Decides whether the song now playing is to be kept aside while the new one plays.
 * HOW: Four songs always do that to the one before them: $24, $38, $14 and $33, in the list at C5:06F9,
 * which ends with $FF. For them command $10 or $11 becomes $14 or $15. A command from $14 up has
 * the bit already and gets it once more.
 * WAITS: no.
 * Entry: command and song in $1300 and $1301. Exit: nothing; $1300 may have changed.
 */
void SoundKeepSongAside(void)
{
    enum { KEEP_ASIDE = 0x04, FIRST_THAT_KEEPS = 0x14 };

    if (rd8(sound_command) < FIRST_THAT_KEEPS) {
        u16 i;

        for (i = 0;; i++) {
            u8 song = rd8(sound_songs_that_interrupt + i);
            if ((song & 0x80) != 0) {
                return;
            }
            if (song == rd8(sound_operand_1)) {
                break;
            }
        }
    }
    set8(sound_command, KEEP_ASIDE);
}
