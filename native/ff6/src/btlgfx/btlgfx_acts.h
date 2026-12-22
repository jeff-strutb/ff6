/*
 * btlgfx_acts.h: the display's orders, one after the other; who acts and whom
 * it is aimed at; what each battle command shows, strikes with a weapon, the
 * numbers that jump up over the figures, and how the two sides are arranged.
 *
 * A figure has one number everywhere, 0 to 9, NOBODY for none (btlgfx.h). What
 * the battle's rules hand over is in battle/battle_script.h.
 */
#ifndef FF6_BTLGFX_ACTS_H
#define FF6_BTLGFX_ACTS_H

#include "battle/battle_script.h"
#include "btlgfx/btlgfx.h"
#include "data/btlgfx_acts_tables.h"

/* ==== setting up ==== */

void BattleGfxActsStart(void);          /* all of this part's state as at a battle's start (display_requests.c) */

/* ==== the order being shown ==== */

extern DisplayOrder *shown_order;       /* $76: one of display_orders; whoever shows it may change it */
extern ActRecord *shown_act;            /* $78: one of act_records: who acts on whom in the present order */
void BattleGfxNextAction(void);         /* on to the next record */
/* BattleGfxRunDisplayScript is in battle.h. */

/* Before and after an animation inside a scene: colours and enemies' looks are kept, then put back. */
void BattleGfxSceneAnimationStart(void);
Flow BattleGfxSceneAnimationEnd(void);

/* ==== who and whom ==== */

extern BattlerSet targets_aimed;        /* $613D, $613E: whom the act is aimed at; a scene sets it for its own */
/* Three more sets, while an animation is started. In StartScreenEffect they are as they were for the slots, so an
   effect can ask who is apart. */
extern BattlerSet targets_struck;       /* $607E: whom it hits */
extern BattlerSet targets_apart;        /* $6080: shown with another animation: they throw it back */
extern BattlerSet targets_blocked;      /* $6082: members who ward it off with something seen (anim_player) */

extern u8 animation_actor;              /* $6140: who acts in the animation being started */
extern bool animation_on_actor;         /* $62C0: the animation is the actor's own, before the attack itself */
extern bool one_striker;                /* $62D0: the record is ActStrokes, and `throwers` names the one who strikes */
extern bool blow_list_on;               /* $62D1: it is ActStrokes: many strokes, or thrown back, in one animation */

u8 BattleGfxWhoActs(void);              /* also BattleGfxFindActorFar */
u8 BattleGfxWhoIsAimedAt(void);         /* the first enemy aimed at, or else the first member; member 0 for nobody */
u8 BattleGfxPickTarget(void);           /* the first target, whatever the kind of record; also BattleGfxPickTargetFar */
u8 BattleGfxPickBlowTarget(void);       /* the same for ActStrokes; sets animation_actor */
void BattleGfxSetActorPose(void);       /* the acting member over all layers again */

/* ==== playing an attack ==== */

/* Animations are named by their record in the list anim_player reads: the first 256 by the attack's number, those
   behind them by these. */
enum {
    RECORD_SWORDTECHS = 85, RECORD_BLITZES = 93,        /* and the number of the skill */
    RECORD_MEMBER_JUMPS = 280,
    RECORD_READY = 282,                 /* the glow round who gets ready */
    RECORD_ENEMY_JUMPS = 295,
    RECORD_TOOLS = 328,                 /* and the number of the tool */
    RECORD_STEAL_NOTHING = 405
};

/* Loads the animation and starts it on the act's targets without playing it on; also BattleGfxStartAttackDataFar. */
Flow BattleGfxStartAttackData(u16 record);
void BattleGfxResetAnimationState(void);
void BattleGfxSettleTargetThreads(void);        /* the slots of those it does not strike in the plain way */

extern bool effect_slots_settled;       /* $E9EE: a screen effect has set the slots itself: they stay so (effects) */
extern bool animation_last_slots_only;  /* $99: only the loose slots move */
extern bool extra_sounds_on;            /* $ECBB: animations play the sounds for Rage, Dance, special attacks */
extern u8 animation_own_sound;          /* $E9E7: the sound a script plays when it names none */
extern u8 dice_faces[3];                /* $EBFB: what the dice show, from 0; [0] is DIE_NOT_THROWN for two dice */
enum { DIE_NOT_THROWN = 0x0F };

extern bool strike_left_hand;           /* $7AF4: the strike is made with the left hand */
extern bool second_weapon_records;      /* $618A: weapon animations are taken from the second table: special attacks */

/* ==== waits ==== */

Flow BattleGfxWaitFrames(u16 frames);   /* so many BattleGfxFrameStep; also BattleGfxWaitFramesFar */

/* ==== the screen ==== */

/* What is done to all rows of the picture: `blend` but for its colour, which stays, and what the second screen has. */
void BattleGfxFillColourArithmetic(const LineBlend *blend, u8 sub_layers);

/* ==== how the two sides stand ==== */

/* Places the enemies of the formation for sides_stand and makes the lists below and the columns' sets. */
void BattleGfxArrangeSides(void);

/* Who stands where on the screen, from left to right: enemies in columns 0 and 2, members in 1 and 3. Enemies are 0 to
   5 here, members 0 to 3; NOBODY for an empty place. */
enum { COLUMN_ENEMIES, COLUMN_PARTY, COLUMN_ENEMIES_RIGHT, COLUMN_PARTY_RIGHT, TARGET_COLUMNS };
enum { COLUMN_PLACES = 6 };
extern u8 target_columns[TARGET_COLUMNS][COLUMN_PLACES];        /* $7A86 */

/* All six enemies, 0 to 5, in the order in which the hand comes to them. Members go by their numbers. */
typedef enum { ENEMIES_FROM_LEFT, ENEMIES_FROM_RIGHT, ENEMIES_FROM_TOP, ENEMIES_FROM_BOTTOM, ENEMY_ORDERS } EnemyOrder;
extern u8 enemies_in_order[ENEMY_ORDERS][MONSTERS];     /* $7A9E: left edge, right edge, upper edge, lower edge */

/* ==== numbers ==== */

void BattleGfxDrawNumber(u8 figure);    /* the figure's numbers in this frame, and a step on */

/* Up to four numbers one after the other, each over a figure of its own or all over the same. */
typedef struct SingleNumber {
    bool shown, heals;                  /* $631A */
    u8 over;                            /* $631E: the figure */
    u8 step;                            /* $6322: of number_jump, up to NUMBER_JUMP_STEPS */
    u8 half_width;                      /* $6326: dots, four for each digit */
} SingleNumber;
enum { SINGLE_NUMBERS = 4 };
extern SingleNumber single_numbers[SINGLE_NUMBERS];
/* Party's BattleGfxDrawFigures takes back (.shown) those whose figure is gone, before it draws. */

/* A member's countdown, every fourth frame, one member after the other: into countdown_tiles (party). */
void BattleGfxShowCountdown(void);

/* A number's digits, the highest first, as tiles: zero_tile is that of the 0, and the others follow it. */
enum { NUMBER_PLACES = 4, LONG_NUMBER_PLACES = 8, NO_DIGIT = 0xFF };
void BattleGfxNumberDigits(u16 number, u8 zero_tile, u8 tiles[NUMBER_PLACES]);
void BattleGfxBlankLeadingZeros(u8 zero_tile, u8 tiles[NUMBER_PLACES]);         /* they become NO_DIGIT */
void BattleGfxLongNumberDigits(u32 number, u8 zero_tile, u8 tiles[LONG_NUMBER_PLACES]);

/* ==== the enemies' window ==== */

Flow BattleGfxRedrawEnemyWindow(void);
/* BattleGfxRequestUpdateEnemyWindow is in battle.h. */

/* ==== shared by the files of this part ==== */

extern bool action_not_counted;         /* $62A4: who acts does not count as having stepped out */
extern u8 number_row;                   /* $7B3D: how many of number_sets this run of orders has shown */
extern u8 single_number_next;           /* $632E: which of single_numbers is used next */
extern u8 countdown_turn;               /* $E9DB: counts frames: whose countdown is drawn next */
extern u8 item_queue_put;               /* $64DA: counts the changes put into the menus' queue */
extern EnemyLine enemy_window_drawn[ENEMY_LINES];       /* $EBFF: what the enemies' window was last drawn from */

/* The numbers that are shown together, one for each figure. */
typedef struct ShownNumber {
    bool shown, heals;                  /* $7B3F */
    u8 step;                            /* $7B49 */
    u8 half_width;                      /* $7B53 */
} ShownNumber;
extern ShownNumber shown_numbers[BATTLERS];
extern bool numbers_ready;              /* $7B3E: their tiles are there */

/* act_figures.c */
void BattleGfxKeepPlaces(void);
void BattleGfxPutPlacesBack(void);
void BattleGfxStepInTheWay(void);

/* actor_moves.c */
Flow BattleGfxStepBack(void);
Flow BattleGfxReadyActor(void);

/* attack_animation.c */
Flow BattleGfxScriptBlowList(void);
Flow BattleGfxBeginAttack(void);
Flow BattleGfxShowMagic(void);
Flow BattleGfxPlayAttack(void);
Flow BattleGfxStartAttack(void);

/* attack_targets.c */
void BattleGfxReadTargets(void);
void BattleGfxScriptClearActorPose(void);
void BattleGfxClearActorPose(void);
void BattleGfxMarkActorDone(void);

/* command_acts.c. The commands of command_scripts.c's list that are shown there; BattleGfxHasTarget waits, so it
   answers through a pointer to what lives across the wait. */
Flow BattleGfxMakeFiguresReady(void);
Flow BattleGfxMotionAndHold(u8 motion);
Flow BattleGfxHasTarget(bool *has);
Flow BattleGfxCommand20(void);
Flow BattleGfxCommand23(void);
Flow BattleGfxCommand24(void);
Flow BattleGfxCommand25(void);
Flow BattleGfxCommandPossess(void);
Flow BattleGfxCommandRunic(void);
Flow BattleGfxCommandDance(void);
Flow BattleGfxCommandRage(void);
Flow BattleGfxCommandShock(void);
Flow BattleGfxCommandControl(void);
Flow BattleGfxCommandHealth(void);
Flow BattleGfxCommandLeap(void);
Flow BattleGfxCommandSteal(void);
Flow BattleGfxCommandCapture(void);
Flow BattleGfxCommandRevert(void);
Flow BattleGfxCommandMorph(void);
Flow BattleGfxCommandGpRain(void);
Flow BattleGfxCommandTools(void);
Flow BattleGfxCommandItem(void);

/* command_scripts.c */
bool BattleGfxAnyTargets(void);
Flow BattleGfxScriptCommand(void);
Flow BattleGfxPlayAttackData(u16 record);
Flow BattleGfxPlayCommandOnTargets(u8 number);  /* of command_animations */
Flow BattleGfxPlayCommandOnActor(u8 number);

/* number_tiles.c */
Flow BattleGfxShowSingleNumber(void);
Flow BattleGfxShowNumbers(void);

/* weapon_strike.c, weapon_effects.c */
Flow BattleGfxStrike(void);
void BattleGfxSetUpWeaponEffect(void);

#endif
