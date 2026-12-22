/* The menu's sounds. */
#include "ff6.h"

/* Numbers of the system sounds, sent to the sound program's first port. */
enum {
    SOUND_CHOSEN = 0x20,
    SOUND_HAND = 0x21,
    SOUND_WRONG = 0x22,
    SOUND_EQUIP = 0x23,
    SOUND_24 = 0x24
};

/*
 * @routine C3:0EA3 MenuSoundHand
 * WHAT IT DOES: The sound of the hand moving, unless it is the sound that was asked for last.
 * HOW: $AE keeps that number, so that one frame's moves sound once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundHand(void)
{
    if (rd8(menu_sound_this_frame) == SOUND_HAND) {
        MenuSoundNone();
    } else {
        MenuSoundHandAlways();
    }
}

/*
 * @routine C3:0EA9 MenuSoundHandAlways
 * WHAT IT DOES: The sound of the hand moving, whatever sounded last.
 * HOW: The number goes to $AE and to the sound program's port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundHandAlways(void)
{
    wr8(menu_sound_this_frame, SOUND_HAND);
    wr8(APUIO0, SOUND_HAND);
    MenuSoundNone();
}

/*
 * @routine C3:0EB1 MenuSoundNone
 * WHAT IT DOES: Nothing: the end of the two routines above.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundNone(void)
{
}

/*
 * @routine C3:0EB2 MenuSoundChosen
 * WHAT IT DOES: The sound of a choice being taken.
 * HOW: Number $20 to the sound program's port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundChosen(void)
{
    wr8(APUIO0, SOUND_CHOSEN);
}

/*
 * @routine C3:0EB9 MenuSoundEquip
 * WHAT IT DOES: System sound $23, used by two steps of the menu only.
 * HOW: Number $23 to the sound program's port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundEquip(void)
{
    wr8(APUIO0, SOUND_EQUIP);
}

/*
 * @routine C3:0EC0 MenuSoundWrong
 * WHAT IT DOES: The sound of a choice that cannot be taken.
 * HOW: Number $22 to the sound program's port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSoundWrong(void)
{
    wr8(APUIO0, SOUND_WRONG);
}

/*
 * @routine C3:0EC7 MenuSound24
 * WHAT IT DOES: System sound $24, used by one step of the menu only.
 * HOW: Number $24 to the sound program's port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSound24(void)
{
    wr8(APUIO0, SOUND_24);
}

/*
 * @routine C3:0ECE MenuEffectBF
 * WHAT IT DOES: Sound effect $BF, which the shop asks for.
 * HOW: Sets the number and goes on.
 * WAITS: as the sound program's entry does.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectBF(void)
{
    MenuEffect(0xBF);
}

/*
 * @routine C3:0ED0 MenuEffect
 * WHAT IT DOES: Plays a sound effect in the middle.
 * HOW: Order $18 with the number and the balance $80, by the sound program's far entry.
 * WAITS: as the sound program's entry does.
 * Entry: A is the effect. Exit: nothing.
 */
void MenuEffect(u8 a)
{
    enum { ORDER_EFFECT = 0x18, MIDDLE = 0x80 };

    wr8(sound_operand_1, a);
    wr8(sound_command, ORDER_EFFECT);
    wr8(sound_operand_2, MIDDLE);
    SoundDoorRequest();
}

/*
 * @routine C3:0EE5 MenuEffectC5
 * WHAT IT DOES: Sound effect $C5, for things used on the party in the menu.
 * HOW: Sets the number and goes on.
 * WAITS: as the sound program's entry does.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectC5(void)
{
    MenuEffect(0xC5);
}
