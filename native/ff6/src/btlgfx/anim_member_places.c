/* anim_member_places.c: script commands that place party members and turn them; what this part has at a battle's start.
   */
#include "btlgfx/btlgfx_anim_slots.h"
#include "data/btlgfx_anim_slots_tables.h"

u8 anim_mark_x, anim_mark_y;
TriangleCorner triangle_corners[3];
s16 swirl_middle_x, swirl_middle_y;
bool leap_moves_battler_only;
bool jump_blows_to_come;
u8 shown_picture_height;
FigurePlace kept_places[MEMBERS + 1];
FigurePlace carried_places[MEMBERS + 1];

/* Stands in for a member where a command for members runs for an enemy: nobody sees it. */
static MemberFigure unseen_member;

/* What this part keeps, as at a battle's start. */
void BattleGfxAnimSlotsStart(void)
{
    anim_mark_x = 0;
    anim_mark_y = 0;
    for (u8 n = 0; n < COUNT(triangle_corners); n++) {
        triangle_corners[n] = (TriangleCorner){ 0, 0 };
    }
    triangle_size = 0;
    triangle_angle = 0;
    swirl_middle_x = 0;
    swirl_middle_y = 0;
    leap_moves_battler_only = false;
    jump_blows_to_come = false;
    shown_picture_height = 0;
    for (u8 n = 0; n < COUNT(kept_places); n++) {
        kept_places[n] = (FigurePlace){ 0, 0 };
        carried_places[n] = (FigurePlace){ 0, 0 };
    }
    unseen_member = (MemberFigure){ 0 };
    anim_turn_starts(0);
}

/* Where a member is seen: his place with both shifts. */
static s16 seen_across(const MemberFigure *member) { return (s16)(member->x + member->leap_x + member->shift_x); }
static s16 seen_down(const MemberFigure *member) { return (s16)(member->y + member->leap_y + member->shift_y); }

/* Puts a member at a place and takes his shifts away. */
static void put_member(MemberFigure *member, s16 x, s16 y)
{
    member->x = x;
    member->leap_x = 0;
    member->shift_x = 0;
    member->y = y;
    member->leap_y = 0;
    member->shift_y = 0;
}

/*
 * @routine C2:C2AD BattleGfxMemberRecord
 * WHAT IT DOES: A figure's place among the party members, and MEMBERS for an enemy, who has none there.
 */
u8 BattleGfxMemberRecord(u8 figure)
{
    return figure < MEMBERS ? figure : MEMBERS;
}

static MemberFigure *member_of(u8 figure)
{
    u8 member = BattleGfxMemberRecord(figure);

    return member < MEMBERS ? &member_figures[member] : &unseen_member;
}

/*
 * @routine C2:C2A7 BattleGfxSlotActingMember
 * WHAT IT DOES: The party member who owns the slot at work.
 */
MemberFigure *BattleGfxSlotActingMember(void)
{
    return member_of(anim_slot->owner);
}

/*
 * @routine C2:C29F BattleGfxSlotTargetMember
 * WHAT IT DOES: The party member the slot at work is aimed at.
 */
MemberFigure *BattleGfxSlotTargetMember(void)
{
    return member_of(anim_slot->target);
}

/* Asks for the poses that suit the way the slot goes. */
static void pose_by_way(const WayPoses *poses)
{
    u8 way = BattleGfxAnimFlightDirection();

    BattleGfxSlotActingMember()->asked_pose_row = poses[anim_slot->facing != 0].rows[way >> 5];
}

/*
 * @routine C2:C1B3 BattleGfxScriptPoseByWayB
 * WHAT IT DOES: Script command: gives the member who acts one of pose rows 0x18 to 0x1B, the one that suits the way he
 * is about to go.
 * HOW: By the direction from the slot's start to its goal, in eighths of a turn, and by which way he faces.
 */
void BattleGfxScriptPoseByWayB(void)
{
    pose_by_way(way_poses_b);
}

/*
 * @routine C2:C247 BattleGfxScriptPoseByWay
 * WHAT IT DOES: Script command: the same with pose rows 2 to 5.
 */
void BattleGfxScriptPoseByWay(void)
{
    pose_by_way(way_poses);
}

/*
 * @routine C2:C1D6 BattleGfxScriptShiftGoal
 * WHAT IT DOES: Script command: moves the slot's goal by a way across and a way down, both signed. For a slot that
 * faces the other way the way across is turned round.
 */
void BattleGfxScriptShiftGoal(void)
{
    s8 across = (s8)anim_script[1];
    s8 down = (s8)anim_script[2];

    anim_slot->end_x = (s16)(anim_slot->end_x + (anim_slot->facing != 0 ? -across : across));
    anim_slot->end_y = (s16)(anim_slot->end_y + down);
    anim_script += 2;
}

/*
 * @routine C2:C26A BattleGfxScriptPutMemberAt
 * WHAT IT DOES: Script command: puts the member who acts at a place on the screen, given across and down; his shifts
 * are taken away.
 */
void BattleGfxScriptPutMemberAt(void)
{
    put_member(BattleGfxSlotActingMember(), anim_script[1], anim_script[2]);
    anim_script += 2;
}

/*
 * @routine C2:C2B7 BattleGfxScriptGoalAtCharacter
 * WHAT IT DOES: Script command: makes the place where a character stands just now the slot's goal. When he is not in
 * the party it is the first member's.
 */
void BattleGfxScriptGoalAtCharacter(void)
{
    const MemberFigure *member = &member_figures[BattleGfxFindCharacter(anim_script[1])];

    anim_slot->end_x = seen_across(member);
    anim_slot->end_y = seen_down(member);
    anim_script++;
}

/*
 * @routine C2:C303 BattleGfxScriptGoalAtKeptPlace
 * WHAT IT DOES: Script command: makes the place set aside for the member who acts the slot's goal.
 */
void BattleGfxScriptGoalAtKeptPlace(void)
{
    FigurePlace kept = kept_places[BattleGfxMemberRecord(anim_slot->owner)];

    anim_slot->end_x = kept.x;
    anim_slot->end_y = kept.y;
}

/*
 * @routine C2:C31E BattleGfxScriptKeepPlace
 * WHAT IT DOES: Script command: sets the place of the member who acts aside, without his shifts.
 */
void BattleGfxScriptKeepPlace(void)
{
    const MemberFigure *member = BattleGfxSlotActingMember();

    kept_places[BattleGfxMemberRecord(anim_slot->owner)] = (FigurePlace){ member->x, member->y };
}

/*
 * @routine C2:C339 BattleGfxScriptBackToKeptPlace
 * WHAT IT DOES: Script command: puts the member who acts back at the place set aside and takes his shifts away.
 */
void BattleGfxScriptBackToKeptPlace(void)
{
    FigurePlace kept = kept_places[BattleGfxMemberRecord(anim_slot->owner)];

    put_member(BattleGfxSlotActingMember(), kept.x, kept.y);
}

/*
 * @routine C2:C362 BattleGfxScriptStayHere
 * WHAT IT DOES: Script command: makes the place where the member who acts is seen just now his place for good, and the
 * slot's start.
 */
void BattleGfxScriptStayHere(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();

    put_member(member, seen_across(member), seen_down(member));
    anim_slot->start_x = member->x;
    anim_slot->start_y = member->y;
}

/*
 * @routine C2:C39B BattleGfxScriptFaceWay
 * @routine C2:C3D5 BattleGfxMirrorMember
 * WHAT IT DOES: Script command: has the member who acts look to the left, for a parameter of 0, or to the right.
 * HOW: When he looks that way already nothing is done. Else his figure is mirrored, and the slot's ways across are
 * turned about by it, though its pictures are not mirrored.
 */
void BattleGfxScriptFaceWay(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();
    bool right;

    anim_script++;
    right = anim_script[0] != 0;
    if (right == member->facing_right) {
        return;
    }
    member->facing_right = right;
    anim_slot->facing = right ? FACING_TURNED : 0;
    member->mirrored = !member->mirrored;
}
