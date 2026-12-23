/* sound_request.c: the game's requests for sound, and what it is told of the song that plays. */
#include "nshvc/nshvc.h"
#include "data/sound_tables.h"
#include "sound/message.h"

/* The commands besides those of sound.h. */
enum {
    COMMAND_SONG_SECOND_PART = 0x11, COMMAND_SONG_SECOND_PART_KEEP = 0x15,
    COMMAND_SMALL_SOUNDS = 0x20, COMMAND_SHORT_END = 0x40, COMMAND_SETTINGS = 0x80,
    COMMAND_VOLUME = 0x80, COMMAND_SONG_VOLUME = 0x81, COMMAND_EFFECT_VOLUME = 0x82, COMMAND_EFFECT_SIDE = 0x83,
    COMMAND_TEMPO = 0x84, COMMAND_PITCH = 0x85, COMMAND_JUMP = 0x89,
    COMMAND_STOP_EFFECTS = 0xF2, COMMAND_MONO = 0xF3, COMMAND_MUTE = 0xF4, COMMAND_FAST = 0xF6
};

static u16 messages_sent;
static SoundAnswer expected;            /* what the last message will make of the answer */

/* The sound's own answer once it has carried out all that was asked, and until then what is to be expected. */
SoundAnswer SoundAnswerNow(void)
{
    SoundAnswer answer = atomic_load(&sound_answer);

    return answer.taken == messages_sent ? answer : expected;
}

u16 SoundMessagesSent(void)
{
    return messages_sent;
}

void SoundExpect(SoundAnswer answer)
{
    expected = answer;
}

/* What a message changes of the answer. */
static void expect(SoundAnswer *answer, const SoundMessage *message)
{
    switch ((SoundMessageKind)message->kind) {
    case MESSAGE_START:
        *answer = (SoundAnswer){ 0 };
        break;
    case MESSAGE_SONG:
        *answer = (SoundAnswer){ 0 };
        for (unsigned v = 0; v < SONG_TRACKS; v++) {
            if (sound_songs[message->sound].tracks[message->second_part ? 1 : 0][v] != NO_TRACK) {
                answer->voices |= (u8)(1u << v);
            }
        }
        break;
    case MESSAGE_VOLUME:
        if (message->song) {
            answer->fading_out = message->value == 0;
            answer->fade_left = message->ticks;
        }
        break;
    case MESSAGE_JUMP:
        answer->jumps_armed = answer->voices;
        break;
    case MESSAGE_STOP:
        if (message->song) {
            answer->voices = 0;
            answer->jumps_armed = 0;
            answer->fading_out = false;
        }
        break;
    default:
        break;
    }
}

void SoundSend(SoundMessage message)
{
    expected = SoundAnswerNow();
    expect(&expected, &message);
    messages_sent++;
    message.number = messages_sent;
    nshvc_music_send(&message, sizeof message);
}

/*
 * @routine C5:05A6 SoundSendCommand
 * WHAT IT DOES: Sends a command that needs nothing of the game's own records: an effect, a small sound, a fade, a
 * setting. Numbers without a meaning do nothing.
 */
static void SoundSendCommand(u8 command, u8 operand_1, u8 operand_2)
{
    enum { SMALL_SOUND_BITS = 0x0F };
    SoundMessage message = { .sound = operand_1, .ticks = operand_1, .on = operand_1 != 0, .value = operand_2 };

    if (command >= COMMAND_SMALL_SOUNDS && command < SOUND_SONG_SHORT) {
        message.kind = MESSAGE_SYSTEM_SOUND;
        message.sound = command & SMALL_SOUND_BITS;
        SoundSend(message);
        return;
    }
    switch (command) {
    case SOUND_EFFECT:
        message.kind = MESSAGE_EFFECT;
        break;
    case COMMAND_VOLUME:
    case COMMAND_SONG_VOLUME:
    case COMMAND_EFFECT_VOLUME:
        message.kind = MESSAGE_VOLUME;
        message.song = command != COMMAND_EFFECT_VOLUME;
        message.effects = command != COMMAND_SONG_VOLUME;
        break;
    case COMMAND_EFFECT_SIDE:
        message.kind = MESSAGE_EFFECT_SIDE;
        break;
    case COMMAND_TEMPO:
        message.kind = MESSAGE_TEMPO;
        message.value = (s8)operand_2;
        break;
    case COMMAND_PITCH:
        message.kind = MESSAGE_PITCH;
        message.value = (s8)operand_2;
        break;
    case COMMAND_JUMP:
        message.kind = MESSAGE_JUMP;
        break;
    case SOUND_STOP_ALL:
    case SOUND_STOP_SONG:
    case COMMAND_STOP_EFFECTS:
        message.kind = MESSAGE_STOP;
        message.song = command != COMMAND_STOP_EFFECTS;
        message.effects = command != SOUND_STOP_SONG;
        break;
    case COMMAND_MONO:
        message.kind = MESSAGE_MONO;
        break;
    case COMMAND_MUTE:
        message.kind = MESSAGE_MUTE;
        message.value = operand_1;
        break;
    case SOUND_PAUSE:
        message.kind = MESSAGE_PAUSE;
        break;
    case COMMAND_FAST:
        message.kind = MESSAGE_FAST;
        break;
    default:
        return;
    }
    SoundSend(message);
}

/*
 * @routine C5:0004 SoundDoorRequest
 * @routine C5:0131 SoundRequest
 * @routine C5:0146 SoundTakeRequest
 * @routine C5:0608 SoundSongByNumber
 * WHAT IT DOES: Carries out a request for sound.
 * HOW: The commands from 0x30 on stand for whole requests of a table, for songs 0 to 15 at full volume. When the song
 * or everything is stopped, the song that played becomes the song before.
 */
void SoundRequest(u8 command, u8 operand_1, u8 operand_2, u8 operand_3)
{
    (void)operand_3;                    /* part of every request the game holds, without a meaning */

    switch (command) {
    case SOUND_SONG:
    case COMMAND_SONG_SECOND_PART:
    case SOUND_SONG_FROM_MARK:
    case COMMAND_SONG_SECOND_PART_KEEP:
        SoundPlaySong(operand_1, operand_2,
                      command == COMMAND_SONG_SECOND_PART || command == COMMAND_SONG_SECOND_PART_KEEP,
                      command >= SOUND_SONG_FROM_MARK);
        return;
    case SOUND_STOP_ALL:
    case SOUND_STOP_SONG:
        SoundSendCommand(command, operand_1, operand_2);
        SoundSongStopped();
        return;
    default:
        break;
    }
    if (command >= SOUND_SONG_SHORT && command < COMMAND_SHORT_END) {
        const SoundRequestData *request = &short_song_requests[command - SOUND_SONG_SHORT];

        SoundRequest(request->command, request->operands[0], request->operands[1], request->operands[2]);
    } else if (command >= COMMAND_SETTINGS || (command >= SOUND_EFFECT && command < SOUND_SONG_SHORT)) {
        SoundSendCommand(command, operand_1, operand_2);
    }
}

void SoundSendDirect(u8 command, u8 operand_1, u8 operand_2, u8 operand_3)
{
    (void)operand_3;
    SoundSendCommand(command, operand_1, operand_2);
}

u8 SoundSongMark(void)
{
    return SoundAnswerNow().mark;
}

u8 SoundJumpArmed(void)
{
    return SoundAnswerNow().jumps_armed;
}

u8 SoundSongVoices(void)
{
    SoundAnswer answer = SoundAnswerNow();

    return answer.fading_out ? answer.fade_left : answer.voices;
}
