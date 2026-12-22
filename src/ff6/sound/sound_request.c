/* The game's requests to the sound program: four bytes at $7E:1300, and who looks after which. */
#include "ff6.h"

/*
 * @routine C5:0004 SoundDoorRequest
 * WHAT IT DOES: Door for all of the game's sound: carries out the request at $7E:1300.
 * HOW: A jump at a fixed place at the head of the bank.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request in $1300 to $1303. Exit: nothing.
 */
void SoundDoorRequest(void)
{
    SoundRequest();
}

/*
 * @routine C5:0131 SoundRequest
 * WHAT IT DOES: Carries out the sound request at $7E:1300, with every register kept for the caller.
 * HOW: Saves the registers, turns to its own direct page at $1300 and data bank 0, and goes on into
 * SoundTakeRequest. The registers are pulled again by SoundRequestDone, where every path ends.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request in $1300 to $1303. Exit: nothing.
 */
void SoundRequest(void)
{
    /* The saved Y and A, which go back as they were; nothing looks at them on the way. */
    SoundTakeRequest(0, 0);
}

/*
 * @routine C5:0146 SoundTakeRequest
 * WHAT IT DOES: Looks at the command of a sound request and hands it to the routine for its kind.
 * HOW: 0 to $0F and $40 to $7F do nothing. $10 to $17 go through the table at C5:06FE: $10, $11,
 * $14 and $15 play a song, the others do nothing. $18 to $2F (effects, system sounds) and $80 to $FF
 * (settings) are sent as they are. $30 to $3F are short for a song number at full volume.
 * WAITS: for the sound program, as the request needs.
 * Entry: the request in $1300 to $1303; s1 and s3 are the caller's Y and A, saved by SoundRequest.
 * Exit: nothing.
 */
void SoundTakeRequest(u16 s1, u16 s3)
{
    enum { SONGS = 0x10, PLAIN = 0x18, SONG_NUMBERS = 0x30, SONG_NUMBERS_END = 0x40, SETTINGS = 0x80 };
    u8 command = rd8(sound_command);

    if (command >= SETTINGS) {
        SoundSendCommand(s1, s3);
        return;
    }
    if (command < SONGS) {
        SoundRequestDone(s1, s3);
        return;
    }
    if (command < PLAIN) {
        u16 index = (u16)((command & 0x0F) * 2);
        /* Whichever it is, it ends in SoundRequestDone. */
        SoundSongRequestTable(index, s1, s3);
        return;
    }
    if (command < SONG_NUMBERS) {
        SoundSendCommand(s1, s3);
        return;
    }
    if (command >= SONG_NUMBERS_END) {
        SoundRequestDone(s1, s3);
        return;
    }
    SoundSongByNumber(command, s1, s3);
}

/*
 * @routine C5:0171 SoundRequestDone
 * WHAT IT DOES: The end of every sound request: marks it as done and gives the caller its registers back.
 * HOW: Clears the command, so that the same request is not carried out twice, and pulls what
 * SoundRequest or SoundStart pushed.
 * WAITS: no.
 * Entry: s1 and s3 are the caller's Y and A. Exit: nothing; every register is as the caller had it.
 */
void SoundRequestDone(u16 s1, u16 s3)
{
    (void)s1;
    (void)s3;
    wr8(sound_command, 0);
}

/*
 * @routine C5:05A6 SoundSendCommand
 * WHAT IT DOES: Sends a command that needs no data with it: an effect, a system sound, a fade, a setting.
 * HOW: Parameters go into ports 3, 2 and 1, then the command into port 0. Two kinds change the
 * S-CPU's records too. After $F0 (stop everything) and $F1 (stop the music) the song
 * that played becomes the song before, and none is playing. After $FC (echo delay) the limit
 * for samples moves with the start of the echo buffer, and the list of loaded samples is
 * emptied, so that the next song brings all of its own again.
 * WAITS: for the sound program's answer, at most $400 looks.
 * Entry: the command in $1300, its parameters in $1301 to $1303; s1 and s3 are the caller's Y and A.
 * Exit: nothing.
 */
void SoundSendCommand(u16 s1, u16 s3)
{
    enum { STOP_ALL = 0xF0, AFTER_STOP_MUSIC = 0xF2, SET_ECHO_DELAY = 0xFC };
    u16 tries;
    u8 command;

    wr8(APUIO3, rd8(sound_operand_3));
    wr8(APUIO2, rd8(sound_operand_2));
    wr8(APUIO1, rd8(sound_operand_1));
    command = rd8(sound_command);
    wr8(APUIO0, command);
    for (tries = 0x400; tries != 0; tries--) {
        if (rd8(APUIO0) == command) {
            break;
        }
    }

    if (command >= STOP_ALL && command < AFTER_STOP_MUSIC) {
        u8 song = rd8(sound_playing_song);
        if ((song & 0x80) == 0) {
            wr8(sound_song_before, song);
            wr8(sound_before_command, rd8(sound_playing_command));
            wr16(sound_before_operands, rd16(sound_playing_operands));
        }
        wr8(sound_playing_song, 0xFF);
    } else if (command == SET_ECHO_DELAY) {
        u8 delay = rd8(sound_operand_1) & 0x0F;
        u16 i;

        /* The echo buffer ends at $F500 and has 2 KB for each step of the delay. */
        wr8(sound_echo_delay, delay);
        wr8(sound_echo_start + 1, (u8)(0xF5 - delay * 8));
        for (i = 0; i != 0x40; i++) {
            wr8(DP(sound_loaded_samples, i), 0);
        }
    }
    SoundRequestDone(s1, s3);
}

/*
 * @routine C5:0608 SoundSongByNumber
 * WHAT IT DOES: Turns a command $30 to $3F into the request for song 0 to 15 and starts again with that.
 * HOW: The table at C5:06B9 has a whole request of four bytes for each: command $10, the song,
 * full volume, 0. It goes over the one at $1300, and SoundTakeRequest looks at it anew.
 * WAITS: for the sound program, as playing a song does.
 * Entry: A the command; s1 and s3 are the caller's Y and A. Exit: nothing.
 */
void SoundSongByNumber(u8 a, u16 s1, u16 s3)
{
    u16 request = (u16)((a & 0x0F) * 4);

    wr16(sound_operand_2, rd16(sound_song_requests + 2 + request));
    wr16(sound_command, rd16(sound_song_requests + request));
    SoundTakeRequest(s1, s3);
}
