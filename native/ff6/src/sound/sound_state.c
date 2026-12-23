/* sound_state.c: the sound program's state on its way to the game and back (sound_state.h). Nothing here is of either's
   state (CMakeLists.txt). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sound/message.h"
#include "sound/sound_state.h"
#include "system/state.h"

_Atomic SoundAnswer sound_answer;

enum { NEVER_HELD = 0x10000 };          /* no message has this number */
static u8 *held;                        /* written by the sound program as it pauses, read while the pause lasts */
static _Atomic u32 held_for = NEVER_HELD;       /* the number of the message it was for */
static u8 *to_take_up;                  /* written by the game */
static _Atomic bool waits;              /* until the sound program has taken it up */

void sound_state_start(void)
{
    held = malloc(state_group_size(STATE_OF_SOUND));
    to_take_up = malloc(state_group_size(STATE_OF_SOUND));
    if (held == NULL || to_take_up == NULL) {
        fprintf(stderr, "sound state: no memory\n");
        abort();
    }
}

void sound_state_hold(u16 number)
{
    atomic_store(&held_for, NEVER_HELD);
    state_group_read(STATE_OF_SOUND, held);
    atomic_store(&held_for, number);
}

void sound_state_take_up(void)
{
    state_group_write(STATE_OF_SOUND, to_take_up);
    atomic_store(&waits, false);
}

/* ---- the game's side ---- */

/* In a file the answer that goes with it is before it. */
enum { ANSWER_BYTES = sizeof(SoundAnswer) };

size_t sound_state_size(void)
{
    return ANSWER_BYTES + state_group_size(STATE_OF_SOUND);
}

bool sound_state_copy(u8 *state)
{
    SoundAnswer answer = SoundAnswerNow();

    if (atomic_load(&held_for) != SoundMessagesSent()) {
        return false;
    }
    memcpy(state, &answer, ANSWER_BYTES);
    memcpy(state + ANSWER_BYTES, held, state_group_size(STATE_OF_SOUND));
    return state_group_pack(STATE_OF_SOUND, state + ANSWER_BYTES);
}

bool sound_state_unpack(u8 *state)
{
    return state_group_unpack(STATE_OF_SOUND, state + ANSWER_BYTES);
}

void sound_state_take(const u8 *state)
{
    SoundAnswer answer;

    if (state == NULL || atomic_load(&waits)) {
        SoundPlayAnew();
        return;
    }
    memcpy(&answer, state, ANSWER_BYTES);
    memcpy(to_take_up, state + ANSWER_BYTES, state_group_size(STATE_OF_SOUND));
    atomic_store(&waits, true);
    SoundSend((SoundMessage){ .kind = MESSAGE_TAKE_UP });
    SoundExpect(answer);
}
