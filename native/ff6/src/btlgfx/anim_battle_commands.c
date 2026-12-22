/* anim_battle_commands.c: script commands that touch the battle at large. */
#include "battle/battle_script.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "sound/sound.h"

/*
 * @routine C2:C0B0 BattleGfxScriptHoldStatusPictures
 * WHAT IT DOES: Script command: from here on the members' figures do not follow their states, and nobody is shown
 * running.
 */
void BattleGfxScriptHoldStatusPictures(void)
{
    battle_record.no_running = true;
}

/* The member who is that character, MEMBERS when he is not there. */
static u8 look_for_character(u8 character)
{
    u8 member = 0;

    while (member < MEMBERS && member_looks[member].character != character) {
        member++;
    }
    return member;
}

/*
 * @routine C2:C0B9 BattleGfxScriptShowCharacter
 * WHAT IT DOES: Script command: lets a character who was out of sight be seen. Nobody when he is not there.
 */
void BattleGfxScriptShowCharacter(void)
{
    u8 member = look_for_character(anim_script[1]);

    if (member < MEMBERS) {
        members_seen |= (u8)(1 << member);
    }
    anim_script++;
}

/*
 * @routine C2:C0D2 BattleGfxFindCharacter
 * WHAT IT DOES: Finds where in the party a character stands; the first place when he is not there.
 */
u8 BattleGfxFindCharacter(u8 character)
{
    u8 member = look_for_character(character);

    return member < MEMBERS ? member : 0;
}

/*
 * @routine C2:C0F8 BattleGfxScriptShakeScreen
 * WHAT IT DOES: Script command: starts the shaking of the screen, or ends it and brings the picture back to its place.
 */
void BattleGfxScriptShakeScreen(void)
{
    BattleGfxAnimationShake();
    if (screen_shake == SHAKE_NOT) {
        shake_across = 0;
        shake_down = 0;
    }
}

/*
 * @routine C2:C136 BattleGfxScriptChangeLook
 * WHAT IT DOES: Script command: gives a character in the party another look, which is shown at once.
 */
void BattleGfxScriptChangeLook(void)
{
    u8 member = look_for_character(anim_script[1]);

    if (member < MEMBERS) {
        member_looks[member].picture = anim_script[2];
        status_picture_turn = member;
        BattleGfxShowStatusPicture();
    }
    anim_script += 2;
}

/*
 * @routine C2:C171 BattleGfxScriptSoundOrder
 * WHAT IT DOES: Script command: sends a request to the sound program: a command and two operands.
 */
void BattleGfxScriptSoundOrder(void)
{
    SoundRequest(anim_script[1], anim_script[2], anim_script[3], 0);
    anim_script += 3;
}

/*
 * @routine C2:C194 BattleGfxScriptChangeBackground
 * WHAT IT DOES: Script command: fades to another battle background.
 */
Flow BattleGfxScriptChangeBackground(void)
{
    (void)FLOW_ENTER_PLAIN();
    if (BattleGfxChangeBackground(anim_script[1]) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    anim_script++;
    return flow_done();
}
