/*
 * anim_leaps.c: battlers that leap to their target and back in a high arc.
 *
 * A leap goes along the slot's line. Two script commands go with it: the first sets the line (anim_leap_setup.c), the
 * second takes the steps of one frame and sends the script back until none are left. Its parameters are the steps in a
 * frame and how far the script goes back; for a member the arc's height besides.
 */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

enum { ARC_HEIGHT = 32 };

/* How high the arc is when `gone` of `whole` steps are gone, or are left: half a turn of the sine, below 0 for up. Past
   the end it is as at the end. */
static s16 arc_height(u16 gone, u16 whole, u8 height)
{
    enum { WHOLE_WAY = 0xFFFF };
    u16 one_step = whole != 0 ? WHOLE_WAY / whole : WHOLE_WAY;
    u16 way = (u16)(one_step * (gone < whole ? gone : whole));

    return BattleGfxSineTimes((u8)(HALF_TURN + (way >> 9)), height);
}

/* The enemy who owns the slot. The scripts ask before whether it is one; for a member it is a figure that nobody sees.
   */
static EnemyFigure *leaping_enemy(void)
{
    static EnemyFigure unseen;

    if (figure_is_enemy(anim_slot->owner)) {
        return &enemy_figures[enemy_of(anim_slot->owner)];
    }
    unseen = (EnemyFigure){ 0 };
    return &unseen;
}

/* Takes this frame's steps off those left. Says whether the leap is over. */
static bool count_steps(void)
{
    anim_slot->line.steps_left = (s16)(anim_slot->line.steps_left - anim_script[0]);
    return anim_slot->line.steps_left < 0;
}

/*
 * @routine C1:DDEC BattleGfxAnimMoveLeapingEnemy
 * WHAT IT DOES: Moves a leaping enemy along his line, back or ahead, and gives back how high the arc is there. His
 * upper edge is left without it.
 */
static s16 move_enemy(EnemyFigure *enemy, bool back)
{
    s16 x = enemy->leap_across;
    s16 y = enemy->leap_down;

    if (back) {
        BattleGfxAnimLineBack(anim_slot, anim_script[0], &x, &y);
    } else {
        BattleGfxAnimLineAhead(anim_slot, anim_script[0], &x, &y);
    }
    enemy->leap_across = x;
    enemy->left_x = (s16)(anim_slot->shown.leap_start_x + x);
    enemy->leap_down = y;
    enemy->top_y = (s16)(anim_slot->shown.leap_start_y + y);
    return arc_height((u16)anim_slot->line.steps_left, anim_slot->line.steps, ARC_HEIGHT);
}

/*
 * @routine C1:DD55 BattleGfxAnimEnemyLeapsBack
 * WHAT IT DOES: Script command: takes the leaping enemy one frame back to where he stood. At the end he gets just the
 * place that was kept.
 */
void BattleGfxAnimEnemyLeapsBack(void)
{
    EnemyFigure *enemy = leaping_enemy();
    s16 arc = move_enemy(enemy, true);

    if (count_steps()) {
        enemy->left_x = anim_slot->shown.leap_start_x;
        enemy->top_y = anim_slot->shown.leap_start_y;
        anim_script++;
    } else {
        enemy->top_y = (s16)(enemy->top_y + arc);
        anim_script_back();
    }
}

/*
 * @routine C1:DDA0 BattleGfxAnimEnemyLeapsAhead
 * WHAT IT DOES: Script command: takes the leaping enemy one frame on toward his target. At the end he stands without
 * the arc, and the steps are counted anew for the way back.
 */
void BattleGfxAnimEnemyLeapsAhead(void)
{
    EnemyFigure *enemy = leaping_enemy();
    s16 arc = move_enemy(enemy, false);

    if (count_steps()) {
        anim_slot->line.steps_left = anim_slot->line.steps;
        anim_script++;
    } else {
        enemy->top_y = (s16)(enemy->top_y + arc);
        anim_script_back();
    }
}

/*
 * @routine C1:E0C9 BattleGfxAnimMoveLeapingMember
 * WHAT IT DOES: Moves a leaping party member along his line, back or ahead, and puts him on the arc.
 * HOW: His leap says how far he is from where he stood, his shift down how high the arc is there. The slot's own
 * picture goes with him, unless he is to move alone.
 */
static void move_member(MemberFigure *member, bool back)
{
    s16 x = member->leap_x;
    s16 y = member->leap_y;
    s16 arc;

    if (back) {
        BattleGfxAnimLineBack(anim_slot, anim_script[0], &x, &y);
    } else {
        BattleGfxAnimLineAhead(anim_slot, anim_script[0], &x, &y);
    }
    arc = arc_height((u16)anim_slot->line.steps_left, anim_slot->line.steps, anim_script[2]);
    member->leap_x = x;
    member->leap_y = y;
    member->shift_y = arc;
    if (!leap_moves_battler_only) {
        anim_slot->offset_x = x;
        anim_slot->offset_y = (s16)(y + arc);
    }
}

/*
 * @routine C1:E170 BattleGfxAnimMemberLeapsAhead
 * WHAT IT DOES: Script command: takes the leaping party member one frame on toward his target. At the end he stands
 * without the arc, and the steps are counted anew for the way back.
 */
void BattleGfxAnimMemberLeapsAhead(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();

    move_member(member, false);
    if (count_steps()) {
        if (!leap_moves_battler_only) {
            anim_slot->offset_y = member->leap_y;
        }
        anim_slot->line.steps_left = anim_slot->line.steps;
        member->shift_y = 0;
        anim_script += 2;
    } else {
        anim_script_back();
    }
}

/*
 * @routine C1:E1C6 BattleGfxAnimMemberLeapsBack
 * WHAT IT DOES: Script command: takes the leaping party member one frame back to where he stood. At the end his leap
 * and the arc are over, and the slot's offset down; the one across stays.
 */
void BattleGfxAnimMemberLeapsBack(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();

    move_member(member, true);
    if (count_steps()) {
        anim_slot->offset_y = 0;
        member->shift_y = 0;
        member->leap_x = 0;
        member->leap_y = 0;
        anim_script += 2;
    } else {
        anim_script_back();
    }
}

/*
 * @routine C1:E92C BattleGfxAnimMemberOnArc
 * WHAT IT DOES: Puts the slot's party member, and the slot's picture with him, at the place on his flight that he has
 * come to, and him on the arc over it. Gives back the arc's height there.
 */
s16 BattleGfxAnimMemberOnArc(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();

    BattleGfxAnimPlaceOnFlight();
    member->leap_x = anim_slot->offset_x;
    member->leap_y = anim_slot->offset_y;
    member->shift_y = arc_height(anim_slot->distance_gone, anim_slot->distance, ARC_HEIGHT);
    return member->shift_y;
}
