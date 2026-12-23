/*
 * btlgfx_effects.h: the screen effects of the attacks, the sprites of weapons
 * and effects that belong to a figure, what animation scripts do to the
 * battlers themselves, and colours made lighter or darker.
 *
 * The animation slots, the script at work and the player are in
 * btlgfx_anim_player.h. battle_look (btlgfx.h) is defined here.
 */
#ifndef FF6_BTLGFX_EFFECTS_H
#define FF6_BTLGFX_EFFECTS_H

#include "btlgfx/btlgfx.h"

/* ==== state ==== */

/* All of this part's state, battle_look too, as at a battle's start (effect_slots.c). */
void BattleGfxEffectsStart(void);

/* How many of a figure's eight slots are drawn. A screen effect sets it, by the copies of the animation it makes. */
extern u8 effect_records_member;        /* $7B0F: for each member */
extern u8 effect_records_enemy;         /* $7B0E: for each enemy */
extern bool effect_records_in_turns;    /* $60AA: there are too many: in every other frame only two for each figure */

/* While blow_list_on (acts): whom each of the ten places in the list is aimed at; NOBODY for a place not used. The
   place's number is that of the figure whose eight slots play it. */
extern u8 blow_targets[BATTLERS];       /* $6142 */

extern bool loose_effect_behind;        /* $62B0: the first loose slot is drawn behind everybody */

/* The effect's round window: BattleGfxRoundWindow (anim_screen) draws it. */
typedef enum {
    WINDOW_CIRCLE, WINDOW_SWAYING, WINDOW_WAVES_LARGE, WINDOW_WITH_BEAM, WINDOW_TALL, WINDOW_WAVES_SMALL, WINDOW_FLAT,
    WINDOW_LOWER_FLAT, WINDOW_WAVES_MIDDLING
} WindowShape;
extern WindowShape effect_window_shape; /* $961B */

/* ==== the screen effects (effect_slots.c) ==== */

enum { SCREEN_EFFECTS = 127 };
Flow BattleGfxRunScreenEffect(u8 effect);       /* 0 to 126: what an attack's animation needs before it runs */
void BattleGfxEffectPummel(void);       /* effect $09, for the animation of a leaving enemy too (enemies) */
void BattleGfxShutWindows(void);        /* the effect's window on every line */

/* ==== the pieces of effects (effect_pieces.c) ====
 *
 * `slots` is how many of the eight are looked at: effect_records_member or effect_records_enemy, 1 for a loose one.
 * What is drawn first lies in front: Before is called ahead of the figure's own sprites, Behind after them.
 */
void BattleGfxDrawPiecesBefore(u8 figure, u8 slots);
void BattleGfxDrawPiecesBehind(u8 figure, u8 slots);
void BattleGfxDrawGroupBefore(u8 first_slot, u8 slots);         /* for the loose slots 82 to 84 */

/* ==== colours (color_shift.c) ==== */

/* Each part by so many steps, 0 to 31, and no further than 31 or 0. */
u16 BattleGfxLightenColour(u16 colour, u8 amount);
u16 BattleGfxDarkenColour(u16 colour, u8 amount);

/* The fade of COLOURS_TEXT_BLOCK and COLOURS_GREY_BLOCK: two of the menu's steps. Whoever asks for one first sets
   colour_fade_taken to FADE_NOT_BEGUN; the last frame goes on to the menu's next step. */
enum { FADE_NOT_BEGUN = -1 };
extern s8 colour_fade_taken;            /* $7B83: how much is taken off */
void BattleGfxFadeInColours(void);
void BattleGfxFadeOutColours(void);

/* ==== commands of the animation scripts ==== */

/* anim_battler_settings.c */
void BattleGfxAnimShowTarget(void);
void BattleGfxAnimShowOwner(void);
void BattleGfxAnimSetTargetPriority(void);
void BattleGfxAnimSetOwnerPriority(void);
void BattleGfxAnimTurnTarget(void);
void BattleGfxAnimSetAllPriorities(void);
void BattleGfxAnimSetTrail(void);
void BattleGfxAnimSetFastSteps(void);
void BattleGfxAnimSetPoseRow(void);

/* anim_battler_states.c */
void BattleGfxAnimShowTargetEnemy(void);
void BattleGfxAnimOwnerBehind(void);
void BattleGfxAnimTargetBehind(void);
void BattleGfxAnimToggleOwnerStates(void);
void BattleGfxAnimToggleRow(void);
void BattleGfxAnimWalkToRow(void);
void BattleGfxAnimMirrorBattlers(void);
void BattleGfxAnimClearPartyTurns(void);
void BattleGfxAnimRemoveTargetEnemy(void);
void BattleGfxAnimRestoreTargetColours(void);
void BattleGfxAnimRecolourTarget(void);
void BattleGfxAnimEnemyColoursDown(void);
void BattleGfxAnimEnemyColoursUp(void);
void BattleGfxAnimSetPartyPriority(void);
void BattleGfxAnimSetTargetVanished(void);
Flow BattleGfxAnimToggleImp(void);      /* the only one here that waits */
void BattleGfxAnimSortByLine(void);
void BattleGfxAnimKeepEnemyPlace(void);
void BattleGfxAnimKeepOwnerFacing(void);
void BattleGfxAnimRestoreOwnerFacing(void);
void BattleGfxAnimSetGlow(void);

/* anim_battler_steps.c */
void BattleGfxAnimStepTarget(void);
void BattleGfxAnimStepOwner(void);
void BattleGfxAnimHopForward(void);

/* ==== shared by the files of this part ==== */

/* An animation may have no owner or no target: NOBODY is neither member nor enemy. */
static inline bool figure_is_member(u8 figure) { return figure < MEMBERS; }

/* effect_colour_math.c. Sets of SHOW_ bits: the layers that are changed, and those that are added to them. */
void effect_blend(u8 changed, u8 added);
void effect_blend_half(u8 changed, u8 added);
void effect_darken(u8 changed, u8 by);  /* the layers `by` are taken away from the others */
void layers_in_window(u8 layers, WindowShape shape);    /* the window shut on all lines; they show only through it */
void BattleGfxOpenWindowLines(u8 lines);        /* almost the whole width of the first lines */

/* anim_battler_states.c */
void forget_kept_facing(void);          /* at a battle's start */

/* effect_slots.c */
void set_effect_records(u8 count);      /* for members and enemies alike */
void effect_trail(u8 delay, u8 copies); /* the animation on all who are struck so often more, `delay` frames apart */
void BattleGfxCopyTargetSlots(u8 copies, u8 delay);
void BattleGfxTrailShare(u8 delay);
void BattleGfxStartAtTarget(void);
void BattleGfxCopyLooseSlot(void);
u8 BattleGfxActorSecondSlot(void);
void effect_wait_in_turn(void);         /* the last three loose slots start after 8, 16 and 24 frames */

/* The screen effects; effect_slots.c has the list of them by number. A Flow is one that has to wait. */
void BattleGfxEffectFromMember13(void);
void BattleGfxEffectThreeAroundActor(void);
void BattleGfxTwoEffectRecords(void);

/* effect_figures.c */
Flow BattleGfxEffectTargetOnLayer1(void);
Flow BattleGfxEffectActorOnLayer1(void);
Flow BattleGfxEffectDoom(void);
Flow BattleGfxEffectStruckEnemyOnLayer1(void);
Flow BattleGfxEffectActingEnemyOnLayer1(void);
Flow BattleGfxEffectTargetOnLayer1Text(void);
Flow BattleGfxEffectTargetHiddenOnLayer1(void);
Flow BattleGfxEffectMirager(void);
Flow BattleGfxEffectTargetLoses(void);
Flow BattleGfxEffectSlow(void);
Flow BattleGfxEffectRegen(void);
Flow BattleGfxEffectSoulOut(void);
Flow BattleGfxEffectClear(void);
Flow BattleGfxEffectXfer(void);
Flow BattleGfxEffectDarkenThroughLayer3(void);
void BattleGfxEffectAroundActor(void);
void BattleGfxEffectSpiraler(void);
void BattleGfxEffectStorm(void);
void BattleGfxEffectMantra(void);
void BattleGfxEffectSlimer(void);
void BattleGfxEffectImp(void);
void BattleGfxEffectQuake(void);
void BattleGfxEffectHarvester(void);

/* summon_pictures.c: what the new espers and spells of the bonus content need besides (data/bonus_tables.h) */
enum { COLOURS_BALL = 64 };             /* palette 4: the colours of Diabolos's ball, shown as the sprites' */
Flow BattleGfxEffectNone(void);         /* effect $0D: nothing for all but the new summons */
bool diabolos_plays(void);
Flow summon_send_sprites(void);         /* the tiles of the loaded animation, its own or by its list */
Flow summon_send_layer_1(void);
Flow summon_send_layer_3(void);
void summon_list_frames(void);          /* after the frames were made of the lists */
void summon_make_layer_3(void);
void summon_layer_3_colours(void);
u8 summon_frames_before(void);          /* how long the screen effect waits first */
bool summon_frame_over(void);           /* after each frame: whether another passes before the animation goes on */
void summon_draw_ball(void);            /* first of all figures */
void summon_show_colours(u16 *shown);
void summon_pictures_start(void);
void BattleGfxAnimSkipByte(void);
void BattleGfxAnimRandomAngle(void);
Flow BattleGfxAnimNextTiles(void);
void BattleGfxAnimShutWindow(void);
void BattleGfxAnimJumpByBlowOf8(void);
void BattleGfxAnimRainPicture(void);
void BattleGfxAnimJumpByBlowOf7(void);
Flow BattleGfxAnimSecondBack(void);
void BattleGfxAnimJumpByBlowOf5(void);
void BattleGfxAnimBallOfDarkness(void);
void BattleGfxAnimJumpByFrame(void);
void BattleGfxAnimMeasureToPlace(void);

/* effect_pictures.c */
void picture_colours_to_layer(void);    /* those of the picture drawn last, for one drawn on layer 1 */
void picture_colours_to_sprites(void);  /* and for one shown as sprites */
void BattleGfxClearForPlane(void);
Flow BattleGfxEffectHBomb(void);
Flow BattleGfxEffectOvercast(void);
Flow BattleGfxEffectSouthernCross(void);
void BattleGfxEffectQuasar(void);

/* effects_of_spells.c */
void BattleGfxEffectBolt(void);
void BattleGfxEffectIce(void);
void BattleGfxEffectFire(void);
void BattleGfxEffectFire3(void);
void BattleGfxEffectBolt3(void);
void BattleGfxEffectDrain(void);
void BattleGfxEffectBreak(void);
void BattleGfxEffectPearl(void);
void BattleGfxEffectFlare(void);
void BattleGfxEffectDemi(void);
void BattleGfxEffectXZone(void);
void BattleGfxEffectXZoneTrail(void);
void BattleGfxEffectMeteor(void);
void BattleGfxEffectUltima(void);
void BattleGfxEffectMerton(void);
void BattleGfxEffectScan(void);
void BattleGfxEffectRasp(void);
void BattleGfxEffectMute(void);
void BattleGfxEffectSleep(void);
void BattleGfxEffectDispel(void);
void BattleGfxEffectLife(void);
void BattleGfxEffectLife3(void);
void BattleGfxEffectRemedy(void);

/* effects_of_espers.c */
Flow BattleGfxEffectChosenEsper(void);
Flow BattleGfxEffectCrusader(void);
Flow BattleGfxEffectPhantom(void);
Flow BattleGfxEffectTritoch(void);
Flow BattleGfxEffectRaiden(void);
Flow BattleGfxEffectRagnarok(void);
Flow BattleGfxEffectGolem(void);
Flow BattleGfxEffectStray(void);
Flow BattleGfxEffectFenrir(void);
Flow BattleGfxEffectOdin(void);
Flow BattleGfxEffectPalidor(void);
Flow BattleGfxEffectMaduin(void);
Flow BattleGfxEffectBahamut(void);
Flow BattleGfxEffectStarlet(void);
Flow BattleGfxEffectSeraphim(void);
Flow BattleGfxEffectPhoenix(void);
Flow BattleGfxEffectUnicorn(void);
Flow BattleGfxEffectKirin(void);
Flow BattleGfxEffectCarbunkl(void);
Flow BattleGfxEffectAlexander(void);
Flow BattleGfxEffectSiren(void);
Flow BattleGfxEffectShiva(void);
Flow BattleGfxEffectRamuh(void);
Flow BattleGfxEffectZoneSeek(void);
Flow BattleGfxEffectBismark(void);
Flow BattleGfxEffectTerrato(void);
Flow BattleGfxEffectShoat(void);
Flow BattleGfxEffectIfrit(void);

/* effects_of_skills.c */
void BattleGfxEffectPlainStrike(void);
void BattleGfxEffectSixRecords(void);
void BattleGfxEffectSourMouth(void);
void BattleGfxEffectBlink(void);
void BattleGfxEffectSpinEdge(void);
void BattleGfxEffectAuraBolt(void);
void BattleGfxEffectThreePairs(void);
Flow BattleGfxEffectTigerBreak(void);
Flow BattleGfxEffectFormationEnemy(void);
void BattleGfxEffectTrailShape4(void);
void BattleGfxEffectTrailShape5(void);
void BattleGfxEffectTrailHeld(void);
void BattleGfxEffectHalfMix(void);
void BattleGfxEffectLayer3Window(void);
void BattleGfxEffectTrailThree(void);
void BattleGfxEffectTrailTwoBlend(void);
void BattleGfxEffectTrailFiveSlow(void);
void BattleGfxEffectKitty(void);
void BattleGfxEffectBoltEdge(void);
void BattleGfxEffectTekBeam(void);
void BattleGfxEffectTekBarrier(void);
void BattleGfxEffectBioBlast(void);
void BattleGfxEffectCondemned(void);

/* effects_of_enemies.c */
void BattleGfxEffectWaveCannon(void);
void BattleGfxEffectHyperDrive(void);
void BattleGfxEffectForceField(void);
void BattleGfxEffectFlareStar(void);
void BattleGfxEffectGoner(void);
void BattleGfxEffectChocobop(void);
void BattleGfxEffectTrain(void);
void BattleGfxEffectMissile(void);
void BattleGfxEffectAtMembersFacing(void);
void BattleGfxEffectDeltaHit(void);
void BattleGfxEffectConfuser(void);
void BattleGfxEffectGravBomb(void);
void BattleGfxEffectSnare(void);
void BattleGfxEffectAntlion(void);
void BattleGfxEffectCaveIn(void);
void BattleGfxEffectLandSlide(void);
void BattleGfxEffectSpecter(void);
void BattleGfxEffectElfFire(void);

#endif
