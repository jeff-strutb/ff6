/* Commands of animation scripts: the family behind command $80, from number $74 on. */
#include "ff6.h"

/*
 * The script's pointer is at $5B and stands on the byte that picked the command, so the
 * first operand is one byte on. A command moves the pointer over its operands; the player
 * takes the last step. The slot that runs the script is at $7AF6.
 */
enum {
    ENEMY_FIGURE = 0x80,
    MEMBER_RECORD = 0x20
};

static u8 script_byte(u16 i)
{
    return rd8(rd24(anim_script_at) + i);
}

/*
 * @routine C1:C9A2 BattleGfxAnimationSound2C
 * WHAT IT DOES: Command $8B: asks for sound command $2C.
 * HOW: Counts $6281 up; the routine that talks to the sound program looks there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimationSound2C(void)
{
    (void)inc8(sound_command_2c_asked);
}

/*
 * @routine C1:C9A6 BattleGfxAnimationEnemyLowest
 * WHAT IT DOES: Command $8A: puts the enemy that is struck behind the layers.
 * HOW: Sprite priority 0: clears bits 4 and 5 of its attribute byte at $80DC. Nothing
 * happens if a member is struck.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: nothing.
 */
void BattleGfxAnimationEnemyLowest(u16 a)
{
    u16 slot = rd16(animation_slot);
    u8 struck = rd8(slot_target + slot);
    u16 enemy;

    if ((struck & ENEMY_FIGURE) != 0) {
        enemy = W(HI(a), ((struck & 0x7F) - 4) << 1);
        clear8(enemy_layer + enemy, 0x30);
    }
}

/*
 * @routine C1:C9BE BattleGfxAnimationShake
 * WHAT IT DOES: Command $89: starts, changes or ends the shaking of the screen.
 * HOW: Its operand goes to $6285.
 * WAITS: no.
 * Entry: 1, the step to the operand. Exit: nothing.
 */
void BattleGfxAnimationShake(u16 y)
{
    wr8(screen_shake, script_byte(y));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:C9C6 BattleGfxAnimationToMember
 * WHAT IT DOES: Command $88: puts the animation where the member who is struck is drawn
 * now.
 * HOW: Across: his place and the two shifts at $61C5 and $61D4, and 8 dots for the middle.
 * Down: his place and the shift at $61C7.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxAnimationToMember(u16 a)
{
    u16 slot = rd16(animation_slot);
    u16 record = W(HI(a), rd8(slot_target + slot) << 5);
    u16 across = rd16(member_x + record);
    u16 down;

    across = (u16)(across + rd16(member_leap_x + record));
    across = (u16)(across + rd16(member_shift_x_b + record));
    wr16(slot_x + slot, (u16)(across + 8));
    down = rd16(member_y + record);
    down = (u16)(down + rd16(member_leap_y + record));
    wr16(slot_y + slot, down);
    return 0;
}

/*
 * @routine C1:C9F4 BattleGfxAnimationSoundIfAsked
 * WHAT IT DOES: Command $87: plays a sound like command $86, but only while $ECBB is not
 * 0, as it is for Rage, Dance and strikes with bit 0 of the act record's flags.
 * HOW: The place between left and right comes from $6F80, which is how far down the
 * striker's end is, not how far across: it looks like a slip for $6F7E.
 * WAITS: no.
 * Entry: 1, the step to the operand. Exit: nothing.
 */
void BattleGfxAnimationSoundIfAsked(u16 y)
{
    u16 slot;

    if (rd8(extra_sounds_on) == 0) {
        BattleGfxAnimSkipOne();
        return;
    }
    slot = rd16(animation_slot);
    wr8(display_scratch_1, rd8(slot_start_y + slot));
    BattleGfxAnimationPlaySound(y);
}

/*
 * @routine C1:CA06 BattleGfxAnimationSoundMiddle
 * WHAT IT DOES: Command $8C: plays a sound in the middle.
 * HOW: Place $80 between left and right.
 * WAITS: no.
 * Entry: 1, the step to the operand. Exit: nothing.
 */
void BattleGfxAnimationSoundMiddle(u16 y)
{
    wr8(display_scratch_1, 0x80);
    BattleGfxAnimationPlaySound(y);
}

/*
 * @routine C1:CA0C BattleGfxAnimationSound
 * WHAT IT DOES: Command $86: plays a sound from where the figure that strikes stands.
 * HOW: The place between left and right is the slot's $6F7E.
 * WAITS: no.
 * Entry: 1, the step to the operand. Exit: nothing.
 */
void BattleGfxAnimationSound(u16 y)
{
    u16 slot = rd16(animation_slot);

    wr8(display_scratch_1, rd8(slot_start_x + slot));
    BattleGfxAnimationPlaySound(y);
}

/*
 * @routine C1:CA14 BattleGfxAnimationPlaySound
 * WHAT IT DOES: Plays the sound a command names, or the animation's own.
 * HOW: The operand is the sound; 0 stands for the one at $E9E7.
 * WAITS: no.
 * Entry: the step to the operand, and the place between left and right at $10. Exit:
 * nothing.
 */
void BattleGfxAnimationPlaySound(u16 y)
{
    u8 sound = script_byte(y);

    if (sound == 0) {
        sound = rd8(animation_own_sound);
    }
    BattleGfxAskSound(sound);
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CA21 BattleGfxAnimationLoadColours
 * WHAT IT DOES: Command $85: door to the command that loads three sprite palettes from one
 * of two sets.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationLoadColours(u16 a)
{
    return BattleGfxLoadBackgroundColours(a);
}

/*
 * @routine C1:CA26 BattleGfxAnimationEnemyBack
 * WHAT IT DOES: Command $84: puts the enemy that command $83 had moved off the screen back
 * in its place.
 * HOW: Its upper edge was kept at $ECB4 and its number times 2 at $ECB6.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimationEnemyBack(void)
{
    u16 enemy = rd16(moved_enemy);

    wr16(enemy_top_y + enemy, rd16(moved_enemy_y));
    return 0;
}

/*
 * @routine C1:CA35 BattleGfxAnimationEnemyAway
 * WHAT IT DOES: Command $83: door to the command that moves the enemy that is struck off
 * the screen.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationEnemyAway(void)
{
    return BattleGfxMoveEnemyAway();
}

/*
 * @routine C1:CA3A BattleGfxAnimationMoveEnemies
 * WHAT IT DOES: Command $82: moves all enemies to the side.
 * HOW: The operand, signed, is added to the left edge of all six.
 * WAITS: no.
 * Entry: 1, the step to the operand. Exit: 0.
 */
u16 BattleGfxAnimationMoveEnemies(u16 y)
{
    u8 step;
    u16 enemy;
    u16 left;

    wr8(display_scratch_1 + 1, 0);
    step = script_byte(y);
    wr8(display_scratch_1, step);
    if ((step & 0x80) != 0) {
        (void)dec8(display_scratch_1 + 1);
    }
    for (enemy = 0; enemy != 6 * 2; enemy += 2) {
        left = rd16(enemy_left_x + enemy);
        wr16(enemy_left_x + enemy, (u16)(left + rd16(display_scratch_1)));
    }
    (void)inc16(anim_script_at);
    return 0;
}

/*
 * @routine C1:CA5E BattleGfxAnimationDarkenStart
 * WHAT IT DOES: Command $81: sets the first of the three amounts command $80 works with
 * back to 0.
 * HOW: Clears $88CB, the red one; the two after it are left as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimationDarkenStart(void)
{
    wr8(sprite_colours_darker, 0);
}

/*
 * @routine C1:CA62 BattleGfxAnimationDarken
 * WHAT IT DOES: Command $80: darkens or brightens the same colours of three sprite
 * palettes, one step.
 * HOW: The first operand is the change: bits 7, 6 and 5 pick red, green and blue, bit 4
 * set brightens, and the low four bits say by how much. The amounts are kept at $88CB.
 * Then the three palettes, 32 bytes apart, are worked out from the clean copy. The second
 * and third operands are the number of colours and where they start.
 * WAITS: no.
 * Entry: nothing. Exit: A as the colour routine leaves it, 0.
 */
u16 BattleGfxAnimationDarken(void)
{
    u16 a;

    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    BattleGfxAnimStepColourAmounts(PTR(sprite_colours_darker));
    (void)BattleGfxDarkenPalette(0x00);
    (void)BattleGfxDarkenPalette(0x20);
    a = BattleGfxDarkenPalette(0x40);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 2));
    return a;
}

/*
 * @routine C1:CA82 BattleGfxDarkenPalette
 * WHAT IT DOES: Works out some colours of one sprite palette, darkened by the amounts at
 * $14, $16 and $18.
 * HOW: The script has the number of colours one byte on and where they start two bytes on;
 * the sprite palettes begin 256 bytes into the colours.
 * WAITS: no.
 * Entry: how far into the sprite palettes the palette is. Exit: 0.
 */
u16 BattleGfxDarkenPalette(u8 palette)
{
    u8 start;

    wr8(display_scratch_1, palette);
    wr8(display_scratch_2, script_byte(1));
    start = script_byte(2);
    wr8(display_scratch_1, (u8)(start + rd8(display_scratch_1)));
    wr8(display_scratch_1 + 1, 1);
    return BattleGfxAnimDarkenColours();
}

/*
 * @routine C1:CA9A BattleGfxAnimationHideEnemies
 * WHAT IT DOES: Command $7F: takes all enemies off the screen.
 * HOW: Clears $61AB, which has a bit for each enemy that is shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimationHideEnemies(void)
{
    wr8(enemies_shown, 0);
}

/*
 * @routine C1:CA9E BattleGfxAnimationTurnMemberOver
 * WHAT IT DOES: Command $7E: turns the member who is struck upside down, or up again.
 * HOW: Flips bit 7 of his byte at $61BE. Nothing happens if an enemy is struck.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: nothing.
 */
void BattleGfxAnimationTurnMemberOver(u16 a)
{
    u16 slot = rd16(animation_slot);
    u8 struck = rd8(slot_target + slot);
    u16 record;

    if ((struck & ENEMY_FIGURE) == 0) {
        record = W(HI(a), struck << 5);
        wr8(member_flips + record, rd8(member_flips + record) ^ 0x80);
    }
}

/*
 * @routine C1:CAB5 BattleGfxAnimationSkipUnlessHome
 * WHAT IT DOES: Command $74: door to the command that skips as many bytes as its operand
 * says, unless a member is struck whose mark at $61AE is 0.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationSkipUnlessHome(u16 a)
{
    return BattleGfxSkipUnlessHome(a);
}

/*
 * @routine C1:CABA BattleGfxAnimationSkipIfEC10
 * WHAT IT DOES: Command $7D: door to the command that skips as many bytes as its operand
 * says while $EC10 is not 0.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationSkipIfEC10(u16 a)
{
    return BattleGfxSkipIfEC10(a);
}

/*
 * @routine C1:CABF BattleGfxAnimationPartyUp
 * WHAT IT DOES: Command $79: door to the command that takes 4 from every member's shift at
 * $61C9 and gives those who can move pose 4.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationPartyUp(void)
{
    return BattleGfxPartyStepsDown();
}

/*
 * @routine C1:CAC4 BattleGfxAnimationPartyDown
 * WHAT IT DOES: Command $7A: door to the command that adds 4 to every member's shift at
 * $61C9 and gives those who can move pose 3.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationPartyDown(void)
{
    return BattleGfxPartyStepsUp();
}

/*
 * @routine C1:CAC9 BattleGfxAnimationPartyAbout
 * WHAT IT DOES: Command $7B: door to the command that turns the whole party about.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationPartyAbout(void)
{
    return BattleGfxTurnParty();
}

/*
 * @routine C1:CACE BattleGfxAnimationSwapEnds
 * WHAT IT DOES: Command $7C: door to the command that swaps the figure that strikes and
 * the one that is struck, and their places.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationSwapEnds(void)
{
    return BattleGfxSwapEnds();
}

/*
 * @routine C1:CAD3 BattleGfxAnimationBendLayer
 * WHAT IT DOES: Command $76: door to the command that shifts the lines of the first
 * animation layer more and more, up from where the blow begins.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationBendLayer(void)
{
    return BattleGfxBendLinesUpward();
}

/*
 * @routine C1:CAD8 BattleGfxAnimationMemberCarried
 * WHAT IT DOES: Command $77: door to the command that keeps a member's place and puts him
 * 48 dots above where the blow begins.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationMemberCarried(u16 a)
{
    return BattleGfxCarryMember(a);
}

/*
 * @routine C1:CADD BattleGfxAnimationMemberPutDown
 * WHAT IT DOES: Command $78: door to the command that puts the member of command $77 back
 * in his kept place.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: A as the command leaves it.
 */
u16 BattleGfxAnimationMemberPutDown(u16 a)
{
    return BattleGfxPutMemberDown(a);
}

/*
 * @routine C1:CAE2 BattleGfxAnimationSwingDown
 * WHAT IT DOES: Command $75: moves the animation up and down along a wave, with a picture
 * that fits the part of the wave it is on.
 * HOW: The slot's angle at $64E8, read within a half turn, picks what is added to the
 * script's pictures: 1 in its first eighth, 2 in the next, 0 after that. Then the wave of
 * that angle, by the operands' width and shift, is added to the step down, and the angle
 * moves on by the second operand.
 * WAITS: no.
 * Entry: the high byte of A, always 0; 1, the step to the first operand. Exit: the new
 * angle.
 */
u16 BattleGfxAnimationSwingDown(u16 a, u16 y)
{
    u16 slot = rd16(animation_slot);
    u8 angle = rd8(slot_wave_angle + slot) | 0x80;
    u16 added;
    u16 down;

    if (angle < 0x90) {
        added = W(HI(a), 1);
    } else if (angle < 0xA0) {
        added = W(HI(a), 2);
    } else {
        added = 0;
    }
    wr8(slot_picture_added + slot, LO(added));
    slot = BattleGfxAnimSwingValue(added, y);
    down = rd16(slot_offset_y + slot);
    wr16(slot_offset_y + slot, (u16)(down + rd16(display_scratch_10)));
    BattleGfxAnimSwingAdvance(slot);
    return rd8(slot_wave_angle + slot);
}
