/*
 * btlgfx_anim_slots.h: what the commands of animation scripts do to figures and
 * to the pictures of an animation slot: flights, circles, leaps in an arc,
 * homing, steps, looks, poses, and the triangle that moves and turns.
 *
 * The slots themselves, the script at work and the player that calls these
 * commands are in btlgfx_anim_player.h. No command here waits: one that takes
 * several frames sends the script back, and the player comes round again.
 */
#ifndef FF6_BTLGFX_ANIM_SLOTS_H
#define FF6_BTLGFX_ANIM_SLOTS_H

#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_anim_player.h"

/* ==== state ==== */

void BattleGfxAnimSlotsStart(void);     /* all of this part's state as at a battle's start (anim_member_places.c) */

/* A place a script has marked; the middle of the triangle too. */
extern u8 anim_mark_x, anim_mark_y;     /* $6154, $6155 */

/* The corners of the triangle, counted from a middle at TRIANGLE_MIDDLE. BattleGfxTriangleWindow (anim_screen) draws
   it. */
enum { TRIANGLE_MIDDLE = 0x80 };
typedef struct TriangleCorner { u8 x, y; } TriangleCorner;
extern TriangleCorner triangle_corners[3];      /* $615B */

/* The offset about which the swirl of picture and lines turns. */
extern s16 swirl_middle_x, swirl_middle_y;      /* $5F9E, $5F8E */

/* A leap moves the battler and not the slot's picture. Only the player sets it back, at the start of each play. */
extern bool leap_moves_battler_only;    /* $EBFA */
extern bool jump_blows_to_come;         /* $EC10: more blows of the same jump follow (acts) */
extern u8 shown_picture_height;         /* $616C: of the enemy's picture put together last, in tiles (enemies) */

/* ==== for the other parts ==== */

/* The party member who owns the slot at work, and the one it is aimed at. For an enemy it is a figure that nobody sees,
   never NULL: what is done to it does not show. */
MemberFigure *BattleGfxSlotActingMember(void);
MemberFigure *BattleGfxSlotTargetMember(void);

/* A step as the scripts write it: the way in the top three bits, the distance less one in the low five. */
typedef enum {
    SLOT_STEP_DOWN_LEFT, SLOT_STEP_DOWN, SLOT_STEP_DOWN_RIGHT, SLOT_STEP_LEFT, SLOT_STEP_RIGHT,
    SLOT_STEP_UP_LEFT, SLOT_STEP_UP, SLOT_STEP_UP_RIGHT
} StepWay;
typedef struct StepDots { s8 x, y; } StepDots;
static inline StepWay step_way(u8 step) { return (StepWay)(step >> 5); }
static inline u8 step_distance(u8 step) { return (u8)((step & 0x1F) + 1); }
StepDots step_dots(StepWay way, bool turned);   /* one dot that way; turned: left and right change about */
void BattleGfxAnimTakeStep(StepWay way, u8 distance);   /* the slot's place, turned when it faces the other way */

s16 BattleGfxAnimSwingValue(void);      /* how far a swing is from the middle: parameters 1 and 3 */
void BattleGfxAnimSwingAdvance(void);   /* its angle goes on by parameter 2; the script goes over all three */

/* ==== commands of the main family ==== */

/* anim_homing.c */
void BattleGfxAnimHomePicture(void);
void BattleGfxAnimHomeMember(void);

/* anim_leap_setup.c */
void BattleGfxAnimSetLineByPlaces(void);
void BattleGfxAnimSetLineByBattlers(void);

/* anim_leaps.c */
void BattleGfxAnimEnemyLeapsBack(void);
void BattleGfxAnimEnemyLeapsAhead(void);
void BattleGfxAnimMemberLeapsAhead(void);
void BattleGfxAnimMemberLeapsBack(void);

/* anim_slot_flights.c */
void BattleGfxAnimSetGoal(void);
void BattleGfxAnimAimAtRandomSpot(void);
void BattleGfxAnimMeasureBackward(void);
void BattleGfxAnimMeasureFlight(void);
void BattleGfxAnimSetDistance(void);
void BattleGfxAnimLeapForward(void);
void BattleGfxAnimLeapBack(void);
void BattleGfxAnimFly(void);
void BattleGfxAnimFlyAndReturn(void);
void BattleGfxAnimStartReturnFlight(void);

/* anim_slot_looks.c */
void BattleGfxAnimSetPriority(void);
void BattleGfxAnimSetBehindByHand(void);
void BattleGfxAnimTurnByTargetSide(void);
void BattleGfxAnimTurnPictures(void);
void BattleGfxAnimPictureByTargetSide(void);
void BattleGfxAnimSetPicturesBehind(void);
void BattleGfxAnimSetBehindByTargetSide(void);
void BattleGfxAnimPoseTarget(void);
void BattleGfxAnimPoseOwner(void);
void BattleGfxAnimSetPictureTime(void);
void BattleGfxAnimSetPictureBits(void);
void BattleGfxAnimFaceAsTarget(void);

/* anim_slot_motion.c */
void BattleGfxAnimShakePicture(void);
void BattleGfxAnimSwirlFlat(void);
void BattleGfxAnimSwirl(void);
void BattleGfxAnimCircleMember(void);
void BattleGfxAnimSway(void);
void BattleGfxAnimFlyThrough(void);

/* anim_slot_steps.c */
void BattleGfxAnimStepIfNearHand(void);
void BattleGfxAnimStepIfTargetUsual(void);
void BattleGfxAnimStep(void);
void BattleGfxAnimPlaceOnStart(void);
void BattleGfxAnimStartAsOwner(void);

/* anim_triangle.c */
void BattleGfxAnimTriangleChange(void);
void BattleGfxAnimTriangleToTarget(void);
void BattleGfxAnimTriangleToOwner(void);
void BattleGfxAnimTriangleSet(void);
void BattleGfxAnimTriangleDraw(void);
void BattleGfxAnimTriangleDrawSkewed(void);

/* ==== commands behind $80 ==== */

/* anim_figure_commands.c. The original has a door before each of them, some under another name: see
   areas/btlgfx_anim_slots.md */
void BattleGfxSkipIfAsDrawn(void);
void BattleGfxSkipUnlessHome(void);
void BattleGfxSkipIfEC10(void);
void BattleGfxMoveEnemyAway(void);
void BattleGfxSwapEnds(void);
void BattleGfxTurnParty(void);
void BattleGfxPartyStepsDown(void);
void BattleGfxPartyStepsUp(void);
void BattleGfxCarryMember(void);
void BattleGfxPutMemberDown(void);
void BattleGfxBendLinesUpward(void);

/* anim_slot_paths.c */
void BattleGfxAnimShowDie(void);
void BattleGfxAnimCircleWide(void);
void BattleGfxAnimCircleSmall(void);
void BattleGfxAnimAlignBottoms(void);
void BattleGfxAnimAlignTops(void);
void BattleGfxAnimClearOffset(void);
void BattleGfxAnimSwingAcross(void);
void BattleGfxAnimSwingDown(void);
void BattleGfxAnimBob(void);
void BattleGfxAnimPlaceOnOwner(void);
void BattleGfxAnimPlainPictures(void);
void BattleGfxAnimFlyFromMark(void);
void BattleGfxAnimMarkPlace(void);
void BattleGfxAnimFollowSlotBefore(void);
void BattleGfxAnimAimBesideTarget(void);
void BattleGfxAnimWaveDownSmall(void);
void BattleGfxAnimWaveDownLarge(void);
void BattleGfxAnimScatterAround(void);
void BattleGfxAnimSetPlace(void);
void BattleGfxAnimSetCircleDepth(void);
void BattleGfxAnimStandOnOwner(void);
void BattleGfxAnimClearAngles(void);
void BattleGfxAnimWindowOnSlot(void);
void BattleGfxAnimSpiralAtRandom(void);
void BattleGfxAnimSpiralAtZero(void);
void BattleGfxAnimPlaceOnGoal(void);
void BattleGfxAnimFollowFirstSlot(void);
void BattleGfxAnimScatterForward(void);
void BattleGfxAnimLeapToEnd(void);
void BattleGfxAnimSpiral(void);
void BattleGfxAnimSlantedOrbit(void);
void BattleGfxAnimOffsetFromFlight(void);
void BattleGfxAnimSetSwirlMiddle(void);
void BattleGfxAnimStartSwirl(void);
void BattleGfxAnimStartWeaponInHand(void);
void BattleGfxAnimRandomOrbit(void);
void BattleGfxAnimEndLeap(void);
void BattleGfxAnimAimAtOwnerPlace(void);

/* ==== commands behind $C7: anim_member_places.c ==== */

void BattleGfxScriptFaceWay(void);
void BattleGfxScriptStayHere(void);
void BattleGfxScriptKeepPlace(void);
void BattleGfxScriptBackToKeptPlace(void);
void BattleGfxScriptGoalAtKeptPlace(void);
void BattleGfxScriptGoalAtCharacter(void);
void BattleGfxScriptPutMemberAt(void);
void BattleGfxScriptPoseByWay(void);
void BattleGfxScriptShiftGoal(void);
void BattleGfxScriptPoseByWayB(void);

/* ==== shared by the files of this part ==== */

/* The second parameter of a main command that takes several frames: how far the script goes back for the next one. */
static inline void anim_script_back(void) { anim_script -= anim_script[1]; }

/* A coordinate as the measuring takes it: 0 to 255, for one off the screen the edge it is beyond. */
static inline u8 seen_place(s16 place) { return place < 0 ? 0 : place > 0xFF ? 0xFF : (u8)place; }

enum { QUARTER_TURN = 0x40, HALF_TURN = 0x80 };         /* 256 to a turn */

/* anim_member_places.c */
u8 BattleGfxMemberRecord(u8 figure);    /* a figure's place among the members, MEMBERS for one who has none there */
extern FigurePlace kept_places[MEMBERS + 1];    /* $6236: set aside by the scripts */
extern FigurePlace carried_places[MEMBERS + 1]; /* $6256, $625E: where one an animation carries off stood */

/* anim_homing.c */
void anim_turn_starts(u8 speed);        /* how far a homing flight may turn in a frame, to begin with */
u8 BattleGfxAnimMeasureMemberToTarget(u16 *distance);     /* the way from the owner to the goal */

/* anim_leaps.c */
s16 BattleGfxAnimMemberOnArc(void);     /* the owner's place by the slot's flight; gives back the arc's height there */

/* anim_slot_flights.c */
u8 BattleGfxAnimFlightDirection(void);  /* from the slot's start to its goal */
void BattleGfxAnimKeepFlight(u8 start_x, u8 start_y, u8 goal_x, u8 goal_y);
void BattleGfxAnimPlaceOnFlight(void);

/* anim_triangle.c */
extern u8 triangle_size, triangle_angle;        /* $6156, $6157: from its middle to a corner; how far it is turned */

#endif
