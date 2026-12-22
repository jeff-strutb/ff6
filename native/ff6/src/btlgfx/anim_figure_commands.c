/* anim_figure_commands.c: script commands that ask about the figures of a blow, move them, or turn them. */
#include "battle/battle_rules.h"
#include "btlgfx/btlgfx_anim_slots.h"

/* The commands here begin with the script on the byte that picked them: the first parameter is the next one. */

/* Goes over a stretch of the script, or not; the parameter is how many bytes long it is. */
static void skip_if(bool skips)
{
    anim_script++;
    if (skips) {
        anim_script += anim_script[0];
    }
}

/*
 * @routine C2:AFF8 BattleGfxSkipIfAsDrawn
 * @routine C1:CB45 BattleGfxAnimSkipUnlessFlagged
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the attack misses the slot's target.
 */
void BattleGfxSkipIfAsDrawn(void)
{
    skip_if(!anim_slot->missed);
}

/*
 * @routine C2:B017 BattleGfxSkipUnlessHome
 * @routine C1:CAB5 BattleGfxAnimationSkipUnlessHome
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the one who is struck is a party member in his
 * place.
 */
void BattleGfxSkipUnlessHome(void)
{
    skip_if(anim_slot->target >= MEMBERS || member_figures[anim_slot->target].stepped_out);
}

/*
 * @routine C2:B03E BattleGfxSkipIfEC10
 * @routine C1:CABA BattleGfxAnimationSkipIfEC10
 * WHAT IT DOES: Script command: goes over a stretch of the script if more blows of the same jump follow.
 */
void BattleGfxSkipIfEC10(void)
{
    skip_if(jump_blows_to_come);
}

/*
 * @routine C2:AF61 BattleGfxMoveEnemyAway
 * @routine C1:CA35 BattleGfxAnimationEnemyAway
 * WHAT IT DOES: Script command: moves the enemy that is struck 256 rows up, off the screen, and keeps where it was for
 * the command that brings it back.
 * HOW: What is added to the enemies' lower edges is 0 for all but this one, who gets -8. For a party member that is
 * all.
 */
void BattleGfxMoveEnemyAway(void)
{
    EnemyFigure *enemy;

    for (u8 n = 0; n < MONSTERS; n++) {
        enemy_figures[n].foot_offset = 0;
    }
    if (!figure_is_enemy(anim_slot->target)) {
        return;
    }
    moved_enemy = enemy_of(anim_slot->target);
    enemy = &enemy_figures[moved_enemy];
    enemy->foot_offset = -8;
    moved_enemy_y = enemy->top_y;
    enemy->top_y = (s16)(enemy->top_y - 256);
}

/*
 * @routine C2:B281 BattleGfxSwapEnds
 * @routine C1:CACE BattleGfxAnimationSwapEnds
 * WHAT IT DOES: Script command: makes the one who strikes and the one who is struck change parts, with their places.
 */
void BattleGfxSwapEnds(void)
{
    AnimSlot *slot = anim_slot;
    u8 owner = slot->owner;
    FigurePlace start = { slot->start_x, slot->start_y };

    slot->owner = slot->target;
    slot->target = owner;
    slot->start_x = slot->end_x;
    slot->start_y = slot->end_y;
    slot->end_x = start.x;
    slot->end_y = start.y;
}

/*
 * @routine C2:B2B4 BattleGfxTurnParty
 * @routine C1:CAC9 BattleGfxAnimationPartyAbout
 * WHAT IT DOES: Script command: turns every party member about, and drops the poses asked for.
 */
void BattleGfxTurnParty(void)
{
    for (u8 n = 0; n < MEMBERS; n++) {
        MemberFigure *member = &member_figures[n];

        member->asked_pose_row = ROW_NOT_ASKED;
        member->mirrored = !member->mirrored;
        member->facing_right = !member->facing_right;
    }
}

/* Moves all members across the ground; those who have neither fallen nor turned to stone go through a row of poses. */
static void walk_party(s16 step, u8 poses)
{
    for (u8 n = 0; n < MEMBERS; n++) {
        MemberFigure *member = &member_figures[n];

        member->ground_x = (s16)(member->ground_x + step);
        if ((member->states & (STATE_WOUND | STATE_PETRIFY)) == 0) {
            member->asked_pose_row = poses;
        }
    }
}

/*
 * @routine C2:B2D5 BattleGfxPartyStepsDown
 * @routine C1:CABF BattleGfxAnimationPartyUp
 * WHAT IT DOES: Script command: takes every party member 4 dots to the left along the ground.
 */
void BattleGfxPartyStepsDown(void)
{
    walk_party(-4, 4);
}

/*
 * @routine C2:B303 BattleGfxPartyStepsUp
 * @routine C1:CAC4 BattleGfxAnimationPartyDown
 * WHAT IT DOES: Script command: takes every party member 4 dots to the right along the ground.
 */
void BattleGfxPartyStepsUp(void)
{
    walk_party(4, 3);
}

/*
 * @routine C2:B331 BattleGfxCarryMember
 * @routine C1:CAD8 BattleGfxAnimationMemberCarried
 * WHAT IT DOES: Script command: puts the member who is struck where the slot's flight starts, 48 rows higher, and keeps
 * his place.
 */
void BattleGfxCarryMember(void)
{
    MemberFigure *member = BattleGfxSlotTargetMember();

    carried_places[BattleGfxMemberRecord(anim_slot->target)] = (FigurePlace){ member->x, member->y };
    member->x = anim_slot->start_x;
    member->y = (s16)(anim_slot->start_y - 48);
}

/*
 * @routine C2:B361 BattleGfxPutMemberDown
 * @routine C1:CADD BattleGfxAnimationMemberPutDown
 * WHAT IT DOES: Script command: puts a member who was carried back in his place, without any shifts.
 */
void BattleGfxPutMemberDown(void)
{
    MemberFigure *member = BattleGfxSlotTargetMember();
    FigurePlace kept = carried_places[BattleGfxMemberRecord(anim_slot->target)];

    member->x = kept.x;
    member->leap_x = 0;
    member->shift_x = 0;
    member->y = kept.y;
    member->leap_y = 0;
    member->shift_y = 0;
}

/*
 * @routine C2:B38C BattleGfxBendLinesUpward
 * @routine C1:CAD3 BattleGfxAnimationBendLayer
 * WHAT IT DOES: Script command: slants the first layer's lines, more and more for each line up from where the slot's
 * flight starts, over 64 lines.
 * HOW: The parameter, signed, is added to the slant in 256ths of a dot a line, which the slot keeps. Summed up from
 * line to line, the whole dots go over to the scroll; for a slot that faces the other way they are taken off. A whole
 * dot to the left counts as 255 to the right, which is the same on a layer 256 dots wide.
 */
void BattleGfxBendLinesUpward(void)
{
    enum { LINES = 64 };
    s16 line = anim_slot->start_y;
    u16 part = 0;
    s16 scroll = 0;

    anim_script++;
    anim_slot->slant = (s16)(anim_slot->slant + (s8)anim_script[0]);
    for (u8 left = LINES; left != 0; left--, line--) {
        u8 whole;

        part = (u16)(part + anim_slot->slant);
        whole = (u8)(part >> 8);
        part &= 0xFF;
        scroll = (s16)(anim_slot->facing != 0 ? scroll - whole : scroll + whole);
        if (line >= 0 && line < SCREEN_LINES) {
            layer_1_lines[line].x = scroll;
        }
    }
}
