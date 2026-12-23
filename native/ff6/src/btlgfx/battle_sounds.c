/* battle_sounds.c: the battle's small sounds, one in a frame. */
#include "btlgfx/btlgfx_party.h"
#include "sound/sound.h"

enum {
    SMALL_SOUND_CHOSEN = 0x20, SMALL_SOUND_HAND = 0x21, SMALL_SOUND_REFUSED = 0x22,
    SMALL_SOUND_MENU = 0x28,            /* and the member's number of member_menu_sound */
    SMALL_SOUND_2C = 0x2C, SOUND_COMMAND_89 = 0x89
};

SoundAsks sound_asks;
static bool effect_asked;               /* $E9EC */
static u8 effect_number, effect_side;   /* $E9E8 */

/*
 * @routine C1:17EF BattleGfxAskSound
 * @routine C1:17EB BattleGfxAskSoundFar
 * WHAT IT DOES: Asks for a sound effect, which the frame's work plays. A second wish in the same frame takes the first
 * one's place.
 */
void BattleGfxAskSound(u8 effect, u8 pan)
{
    effect_number = effect;
    effect_side = pan;
    effect_asked = true;
}

/* The sound effect asked for last, also when it has been played. */
u8 BattleGfxLastSound(void)
{
    return effect_number;
}

/*
 * @routine C1:1800 BattleGfxSendSound
 * @routine C1:17BD BattleGfxSoundRefuse
 * @routine C1:17C6 BattleGfxSoundMove
 * @routine C1:17CF BattleGfxSoundChoose
 * @routine C1:17D8 BattleGfxSoundMenuOpens
 * WHAT IT DOES: Plays one of the sounds asked for, the most important first.
 */
void BattleGfxSendSound(void)
{
    if (effect_asked) {
        effect_asked = false;
        SoundSendDirect(SOUND_EFFECT, effect_number, effect_side, 0);
    } else if (sound_asks.command_2c) {
        sound_asks.command_2c = false;
        SoundSendDirect(SMALL_SOUND_2C, 0, 0, 0);
    } else if (sound_asks.menu_opens) {
        sound_asks.menu_opens = false;
        SoundSendDirect(SMALL_SOUND_MENU + member_menu_sound[open_menu_member % MEMBERS], 0, 0, 0);
    } else if (sound_asks.hand_moves) {
        sound_asks.hand_moves = false;
        SoundSendDirect(SMALL_SOUND_HAND, 0, 0, 0);
    } else if (sound_asks.refused) {
        sound_asks.refused = false;
        SoundSendDirect(SMALL_SOUND_REFUSED, 0, 0, 0);
    } else if (sound_asks.chosen) {
        sound_asks.chosen = false;
        SoundSendDirect(SMALL_SOUND_CHOSEN, 0, 0, 0);
    } else if (sound_asks.command_89) {
        sound_asks.command_89 = false;
        SoundSendDirect(SOUND_COMMAND_89, 0, 0, 0);
    }
}

/* No effect waits any more; for each formation. */
void battle_sounds_forget_effect(void)
{
    effect_asked = false;
}

void battle_sounds_start(void)
{
    sound_asks = (SoundAsks){ 0 };
    effect_asked = false;
    effect_number = 0;
    effect_side = 0;
}
