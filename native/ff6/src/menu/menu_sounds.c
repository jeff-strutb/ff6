/* menu_sounds.c: the menu's sounds. */
#include "menu/menu_core.h"
#include "sound/sound.h"

/* The small sounds that are made without a place of their own among the effects. */
enum { SMALL_CHOSEN = 0x20, SMALL_HAND = 0x21, SMALL_WRONG = 0x22, SMALL_EQUIP = 0x23, SMALL_24 = 0x24 };

static bool hand_sounded;               /* in this frame */

void menu_sound_forget(void)
{
    hand_sounded = false;
}

static void small_sound(u8 sound)
{
    SoundSendDirect(sound, 0, 0, 0);
}

/*
 * @routine C3:0EA3 MenuSoundHand
 * @routine C3:0EB1 MenuSoundNone
 * WHAT IT DOES: The sound of the hand moving, unless it was made in this frame already.
 */
void MenuSoundHand(void)
{
    if (!hand_sounded) {
        MenuSoundHandAlways();
    }
}

/*
 * @routine C3:0EA9 MenuSoundHandAlways
 * WHAT IT DOES: The sound of the hand moving, whatever sounded last.
 */
void MenuSoundHandAlways(void)
{
    hand_sounded = true;
    small_sound(SMALL_HAND);
}

/*
 * @routine C3:0EB2 MenuSoundChosen
 * WHAT IT DOES: The sound of a choice being taken.
 */
void MenuSoundChosen(void)
{
    small_sound(SMALL_CHOSEN);
}

/*
 * @routine C3:0EB9 MenuSoundEquip
 * WHAT IT DOES: The sound of something put on, bought or saved.
 */
void MenuSoundEquip(void)
{
    small_sound(SMALL_EQUIP);
}

/*
 * @routine C3:0EC0 MenuSoundWrong
 * WHAT IT DOES: The sound of a choice that cannot be taken.
 */
void MenuSoundWrong(void)
{
    small_sound(SMALL_WRONG);
}

/*
 * @routine C3:0EC7 MenuSound24
 * WHAT IT DOES: A sound that one step of the menu alone has.
 */
void MenuSound24(void)
{
    small_sound(SMALL_24);
}

/*
 * @routine C3:0ED0 MenuEffect
 * WHAT IT DOES: Plays a sound effect in the middle.
 */
void MenuEffect(u8 effect)
{
    SoundRequest(SOUND_EFFECT, effect, SOUND_MIDDLE, 0);
}

/*
 * @routine C3:0ECE MenuEffectBF
 * WHAT IT DOES: The sound effect of the shop.
 */
void MenuEffectBF(void)
{
    MenuEffect(0xBF);
}

/*
 * @routine C3:0EE5 MenuEffectC5
 * WHAT IT DOES: The sound effect of things used on the party in the menu.
 */
void MenuEffectC5(void)
{
    MenuEffect(0xC5);
}
