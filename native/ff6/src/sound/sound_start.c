/* sound_start.c: the sound at power on. */
#include "sound/message.h"
#include "sound/sound.h"

/*
 * @routine C5:0034 SoundStart
 * @routine C5:0000 SoundDoorStart
 * WHAT IT DOES: Starts the sound anew: silent, and no song playing or remembered.
 */
void SoundStart(void)
{
    SoundForgetSongs();
    SoundSend((SoundMessage){ .kind = MESSAGE_START });
}
