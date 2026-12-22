/* animation_commands.c: animation script commands behind 0x80: sounds, enemies, colours, and what moves a figure. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_enemies.h"
#include "sound/sound.h"

u8 moved_enemy;
s16 moved_enemy_y;

/*
 * @routine C1:C9A2 BattleGfxAnimationSound2C
 * WHAT IT DOES: Script command: asks for sound command 0x2C.
 */
void BattleGfxAnimationSound2C(void)
{
    sound_asks.command_2c = true;
}

/*
 * @routine C1:C9A6 BattleGfxAnimationEnemyLowest
 * WHAT IT DOES: Script command: puts the enemy that is struck behind all layers. A member stays as he is.
 */
void BattleGfxAnimationEnemyLowest(void)
{
    if (figure_is_enemy(anim_slot->target)) {
        enemy_figures[enemy_of(anim_slot->target)].priority = 0;
    }
}

/*
 * @routine C1:C9BE BattleGfxAnimationShake
 * WHAT IT DOES: Script command: starts, changes or ends the shaking of the screen.
 */
void BattleGfxAnimationShake(void)
{
    enum { SIDEWAYS = 0x80 };
    u8 way = anim_script[1];

    screen_shake = way == 0 ? SHAKE_NOT : way == SIDEWAYS ? SHAKE_ACROSS : SHAKE_BOTH;
    anim_script++;
}

/*
 * @routine C1:C9C6 BattleGfxAnimationToMember
 * WHAT IT DOES: Script command: puts the animation where the member who is struck is drawn now.
 */
void BattleGfxAnimationToMember(void)
{
    const MemberFigure *member = BattleGfxSlotTargetMember();

    anim_slot->x = (s16)(member->x + member->leap_x + member->shift_x + 8);
    anim_slot->y = (s16)(member->y + member->leap_y);
}

/*
 * @routine C1:CA14 BattleGfxAnimationPlaySound
 * WHAT IT DOES: Plays the sound a command names, or for 0 the animation's own.
 */
static void play_sound(u8 pan)
{
    u8 sound = anim_script[1];

    BattleGfxAskSound(sound == 0 ? animation_own_sound : sound, pan);
    anim_script++;
}

/*
 * @routine C1:C9F4 BattleGfxAnimationSoundIfAsked
 * WHAT IT DOES: Script command: plays a sound from where the figure that strikes stands, but only for Rage, Dance and
 * special attacks.
 */
void BattleGfxAnimationSoundIfAsked(void)
{
    if (extra_sounds_on) {
        BattleGfxAnimationSound();
    } else {
        anim_script++;
    }
}

/*
 * @routine C1:CA06 BattleGfxAnimationSoundMiddle
 * WHAT IT DOES: Script command: plays a sound in the middle.
 */
void BattleGfxAnimationSoundMiddle(void)
{
    play_sound(SOUND_MIDDLE);
}

/*
 * @routine C1:CA0C BattleGfxAnimationSound
 * WHAT IT DOES: Script command: plays a sound from where the figure that strikes stands.
 */
void BattleGfxAnimationSound(void)
{
    play_sound((u8)anim_slot->start_x);
}

/*
 * @routine C1:CA21 BattleGfxAnimationLoadColours
 * WHAT IT DOES: Script command: gives the background one of its two sets of colours.
 */
void BattleGfxAnimationLoadColours(void)
{
    anim_script++;
    BattleGfxLoadBackgroundColours(*anim_script);
}

/*
 * @routine C1:CA26 BattleGfxAnimationEnemyBack
 * WHAT IT DOES: Script command: puts the enemy that was moved off the screen back in his place.
 */
void BattleGfxAnimationEnemyBack(void)
{
    enemy_figures[moved_enemy].top_y = moved_enemy_y;
}

/*
 * @routine C1:CA3A BattleGfxAnimationMoveEnemies
 * WHAT IT DOES: Script command: moves all enemies to the side, by a parameter that is below 0 for the left.
 */
void BattleGfxAnimationMoveEnemies(void)
{
    s8 step = (s8)anim_script[1];

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].left_x = (s16)(enemy_figures[enemy].left_x + step);
    }
    anim_script++;
}

/*
 * @routine C1:CA5E BattleGfxAnimationDarkenStart
 * WHAT IT DOES: Script command: the amounts that BattleGfxAnimationDarken works with begin at 0 again.
 */
void BattleGfxAnimationDarkenStart(void)
{
    colour_amounts[AMOUNTS_ENEMIES] = same_amounts(0);
}

/*
 * @routine C1:CA62 BattleGfxAnimationDarken
 * @routine C1:CA82 BattleGfxDarkenPalette
 * WHAT IT DOES: Script command: makes the same colours of the enemies' three palettes a step darker, or brighter again.
 * HOW: The parameters are the change, how many colours, and twice the first one's number in its palette.
 */
void BattleGfxAnimationDarken(void)
{
    enum { PALETTES = 3 };

    anim_script++;
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_ENEMIES]);
    for (u8 palette = 0; palette < PALETTES; palette++) {
        BattleGfxAnimDarkenColours((u16)(COLOURS_ENEMIES + palette * 16 + anim_script[2] / 2), anim_script[1],
                                   colour_amounts[AMOUNTS_ENEMIES]);
    }
    anim_script += 2;
}

/*
 * @routine C1:CA9A BattleGfxAnimationHideEnemies
 * WHAT IT DOES: Script command: takes all enemies off the screen.
 */
void BattleGfxAnimationHideEnemies(void)
{
    enemies_shown = 0;
}

/*
 * @routine C1:CA9E BattleGfxAnimationTurnMemberOver
 * WHAT IT DOES: Script command: turns the member who is struck upside down, or up again. An enemy stays as he is.
 */
void BattleGfxAnimationTurnMemberOver(void)
{
    if (anim_slot->target < MEMBERS) {
        member_figures[anim_slot->target].upside_down = !member_figures[anim_slot->target].upside_down;
    }
}

/*
 * @routine C1:CAE2 BattleGfxAnimationSwingDown
 * WHAT IT DOES: Script command: moves the animation up and down along a wave, with a picture that fits the part of the
 * wave it is on.
 */
void BattleGfxAnimationSwingDown(void)
{
    u8 angle = anim_slot->shown.wave_angle & 0x7F;

    anim_slot->picture_added = angle < 0x10 ? 1 : angle < 0x20 ? 2 : 0;
    anim_slot->offset_y = (s16)(anim_slot->offset_y + BattleGfxAnimSwingValue());
    BattleGfxAnimSwingAdvance();
}
