/* effect_slots.c: the attacks' screen effects: how one is started, and how they multiply and change the animation slots
   of who is struck. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "data/btlgfx_effects_tables.h"

u8 effect_records_member, effect_records_enemy;
bool effect_records_in_turns;
u8 blow_targets[BATTLERS];
bool loose_effect_behind;
WindowShape effect_window_shape;
BattleLook battle_look;

/* All of this part's state as at a battle's start. */
void BattleGfxEffectsStart(void)
{
    set_effect_records(1);
    effect_records_in_turns = false;
    for (unsigned place = 0; place < BATTLERS; place++) {
        blow_targets[place] = NOBODY;
    }
    loose_effect_behind = false;
    effect_window_shape = WINDOW_CIRCLE;
    battle_look = (BattleLook){ .layer_3_front = true };
    colour_fade_taken = FADE_NOT_BEGUN;
    forget_kept_facing();
}

/* An effect that sends pictures or has to wait is in `in_frames`, any other in `at_once`. */
typedef struct ScreenEffect {
    void (*at_once)(void);
    Flow (*in_frames)(void);
} ScreenEffect;

static const ScreenEffect screen_effects[SCREEN_EFFECTS] = {
    [0x00] = { .at_once = BattleGfxEffectBolt },
    [0x01] = { .at_once = BattleGfxEffectPlainStrike },
    [0x02] = { .at_once = BattleGfxEffectSixRecords },
    [0x03] = { .at_once = BattleGfxEffectSourMouth },
    [0x04] = { .at_once = BattleGfxEffectAroundActor },
    [0x05] = { .at_once = BattleGfxEffectBlink },
    [0x06] = { .in_frames = BattleGfxEffectStruckEnemyOnLayer1 },
    [0x07] = { .at_once = BattleGfxEffectPlainStrike },
    [0x08] = { .in_frames = BattleGfxEffectDarkenThroughLayer3 },
    [0x09] = { .at_once = BattleGfxEffectPummel },
    [0x0A] = { .at_once = BattleGfxEffectSpinEdge },
    [0x0B] = { .at_once = BattleGfxTwoEffectRecords },
    [0x0C] = { .at_once = BattleGfxEffectAuraBolt },
    [0x0D] = { .in_frames = BattleGfxEffectNone },
    [0x0E] = { .at_once = BattleGfxEffectMantra },
    [0x0F] = { .at_once = BattleGfxEffectSpiraler },
    [0x10] = { .at_once = BattleGfxTwoEffectRecords },
    [0x11] = { .at_once = BattleGfxEffectThreePairs },
    [0x12] = { .at_once = BattleGfxEffectThreeAroundActor },
    [0x13] = { .at_once = BattleGfxEffectStorm },
    [0x14] = { .at_once = BattleGfxEffectLife },
    [0x15] = { .at_once = BattleGfxEffectFlare },
    [0x16] = { .at_once = BattleGfxEffectRemedy },
    [0x17] = { .at_once = BattleGfxEffectLife3 },
    [0x18] = { .at_once = BattleGfxEffectDrain },
    [0x19] = { .at_once = BattleGfxEffectScan },
    [0x1A] = { .at_once = BattleGfxEffectRasp },
    [0x1B] = { .at_once = BattleGfxEffectIce },
    [0x1C] = { .at_once = BattleGfxEffectFire3 },
    [0x1D] = { .in_frames = BattleGfxEffectTargetOnLayer1 },
    [0x1E] = { .at_once = BattleGfxEffectTrailShape4 },
    [0x1F] = { .at_once = BattleGfxEffectImp },
    [0x20] = { .at_once = BattleGfxEffectTekBarrier },
    [0x21] = { .at_once = BattleGfxEffectTrailShape5 },
    [0x22] = { .at_once = BattleGfxEffectDispel },
    [0x23] = { .at_once = BattleGfxEffectMerton },
    [0x24] = { .in_frames = BattleGfxEffectRegen },
    [0x25] = { .at_once = BattleGfxEffectFire },
    [0x26] = { .at_once = BattleGfxEffectCondemned },
    [0x27] = { .in_frames = BattleGfxEffectDoom },
    [0x28] = { .at_once = BattleGfxEffectMeteor },
    [0x29] = { .at_once = BattleGfxEffectQuake },
    [0x2A] = { .at_once = BattleGfxEffectXZone },
    [0x2B] = { .at_once = BattleGfxEffectHalfMix },
    [0x2C] = { .at_once = BattleGfxEffectLayer3Window },
    [0x2D] = { .at_once = BattleGfxEffectMerton },
    [0x2E] = { .at_once = BattleGfxEffectTrailHeld },
    [0x2F] = { .in_frames = BattleGfxEffectFormationEnemy },
    [0x30] = { .at_once = BattleGfxEffectBreak },
    [0x31] = { .at_once = BattleGfxEffectPearl },
    [0x32] = { .at_once = BattleGfxEffectUltima },
    [0x33] = { .in_frames = BattleGfxEffectIfrit },
    [0x34] = { .in_frames = BattleGfxEffectShoat },
    [0x35] = { .in_frames = BattleGfxEffectTerrato },
    [0x36] = { .in_frames = BattleGfxEffectBismark },
    [0x37] = { .in_frames = BattleGfxEffectZoneSeek },
    [0x38] = { .in_frames = BattleGfxEffectRamuh },
    [0x39] = { .in_frames = BattleGfxEffectShiva },
    [0x3A] = { .in_frames = BattleGfxEffectSiren },
    [0x3B] = { .in_frames = BattleGfxEffectAlexander },
    [0x3C] = { .in_frames = BattleGfxEffectCarbunkl },
    [0x3D] = { .in_frames = BattleGfxEffectKirin },
    [0x3E] = { .in_frames = BattleGfxEffectUnicorn },
    [0x3F] = { .in_frames = BattleGfxEffectPhoenix },
    [0x40] = { .in_frames = BattleGfxEffectSeraphim },
    [0x41] = { .in_frames = BattleGfxEffectStarlet },
    [0x42] = { .in_frames = BattleGfxEffectBahamut },
    [0x43] = { .in_frames = BattleGfxEffectMaduin },
    [0x44] = { .in_frames = BattleGfxEffectPalidor },
    [0x45] = { .in_frames = BattleGfxEffectOdin },
    [0x46] = { .in_frames = BattleGfxEffectFenrir },
    [0x47] = { .at_once = BattleGfxEffectMute },
    [0x48] = { .at_once = BattleGfxEffectHarvester },
    [0x49] = { .at_once = BattleGfxEffectAntlion },
    [0x4A] = { .at_once = BattleGfxEffectElfFire },
    [0x4B] = { .at_once = BattleGfxEffectSpecter },
    [0x4C] = { .at_once = BattleGfxEffectLandSlide },
    [0x4D] = { .at_once = BattleGfxEffectCaveIn },
    [0x4E] = { .at_once = BattleGfxEffectTekBeam },
    [0x4F] = { .at_once = BattleGfxEffectKitty },
    [0x50] = { .at_once = BattleGfxEffectSnare },
    [0x51] = { .at_once = BattleGfxEffectBoltEdge },
    [0x52] = { .at_once = BattleGfxEffectBioBlast },
    [0x53] = { .at_once = BattleGfxEffectGravBomb },
    [0x54] = { .at_once = BattleGfxEffectConfuser },
    [0x55] = { .in_frames = BattleGfxEffectXfer },
    [0x56] = { .at_once = BattleGfxEffectBolt3 },
    [0x57] = { .at_once = BattleGfxEffectSleep },
    [0x58] = { .in_frames = BattleGfxEffectClear },
    [0x59] = { .at_once = BattleGfxEffectAtMembersFacing },
    [0x5A] = { .at_once = BattleGfxEffectSlimer },
    [0x5B] = { .at_once = BattleGfxEffectDeltaHit },
    [0x5C] = { .at_once = BattleGfxEffectMissile },
    [0x5D] = { .at_once = BattleGfxEffectTrain },
    [0x5E] = { .at_once = BattleGfxEffectChocobop },
    [0x5F] = { .at_once = BattleGfxEffectQuasar },
    [0x60] = { .at_once = BattleGfxEffectGoner },
    [0x61] = { .at_once = BattleGfxEffectFlareStar },
    [0x62] = { .in_frames = BattleGfxEffectActingEnemyOnLayer1 },
    [0x63] = { .in_frames = BattleGfxEffectSouthernCross },
    [0x64] = { .in_frames = BattleGfxEffectOvercast },
    [0x65] = { .at_once = BattleGfxEffectForceField },
    [0x66] = { .in_frames = BattleGfxEffectMirager },
    [0x67] = { .at_once = BattleGfxEffectDemi },
    [0x68] = { .in_frames = BattleGfxEffectStray },
    [0x69] = { .in_frames = BattleGfxEffectGolem },
    [0x6A] = { .in_frames = BattleGfxEffectRagnarok },
    [0x6B] = { .in_frames = BattleGfxEffectRaiden },
    [0x6C] = { .in_frames = BattleGfxEffectTritoch },
    [0x6D] = { .in_frames = BattleGfxEffectPhantom },
    [0x6E] = { .in_frames = BattleGfxEffectTigerBreak },
    [0x6F] = { .in_frames = BattleGfxEffectSlow },
    [0x70] = { .in_frames = BattleGfxEffectTargetLoses },
    [0x71] = { .at_once = BattleGfxEffectTrailFiveSlow },
    [0x72] = { .at_once = BattleGfxEffectHyperDrive },
    [0x73] = { .in_frames = BattleGfxEffectSoulOut },
    [0x74] = { .in_frames = BattleGfxEffectCrusader },
    [0x75] = { .in_frames = BattleGfxEffectHBomb },
    [0x76] = { .at_once = BattleGfxEffectWaveCannon },
    [0x77] = { .in_frames = BattleGfxEffectActorOnLayer1 },
    [0x78] = { .at_once = BattleGfxEffectTrailThree },
    [0x79] = { .in_frames = BattleGfxEffectChosenEsper },
    [0x7A] = { .at_once = BattleGfxEffectXZoneTrail },
    [0x7B] = { .in_frames = BattleGfxEffectTargetHiddenOnLayer1 },
    [0x7C] = { .in_frames = BattleGfxEffectTargetOnLayer1Text },
    [0x7D] = { .at_once = BattleGfxEffectTrailTwoBlend },
    [0x7E] = { .at_once = BattleGfxEffectFromMember13 }
};

/*
 * @routine C2:E8D0 BattleGfxRunScreenEffect
 * WHAT IT DOES: Does what an attack's screen effect needs before its animation runs: it chooses the colour arithmetic
 * and the windows, multiplies the animation slots, loads pictures, or puts the figure that is struck on a layer.
 */
Flow BattleGfxRunScreenEffect(u8 effect)
{
    enum { START, WAIT, RUN };
    struct { u8 frames; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->frames = summon_frames_before();
        step->at = WAIT;
        // fall through
    case WAIT:
        if (k->frames != 0 && BattleGfxWaitFrames(k->frames) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = RUN;
        // fall through
    case RUN:
        if (screen_effects[effect].in_frames == NULL) {
            screen_effects[effect].at_once();
        } else if (screen_effects[effect].in_frames() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:E9D7 BattleGfxEffectFromMember13
 * WHAT IT DOES: Effect $7E: makes every animation start at the party member who is character 13 and fly to where it
 * would have started.
 * HOW: In the first slot of each figure the owner and the start of the flight become its target and goal, and that
 * member the new owner. Layer 1's animation is held back, and the slots stay as they are afterwards. Without such a
 * member nothing else is done.
 */
void BattleGfxEffectFromMember13(void)
{
    enum { CHARACTER_13 = 13, HALF_PICTURE = 8 };
    u8 member = 0;

    layer_1_picture.held = true;
    while (member_looks[member].character != CHARACTER_13) {
        member++;
        if (member == MEMBERS) {
            return;
        }
    }
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        AnimSlot *slot = anim_slots_of(figure);

        slot->target = slot->owner;
        slot->owner = member;
        slot->end_x = slot->start_x;
        slot->end_y = slot->start_y;
        slot->start_x = member_figures[member].middle_x - HALF_PICTURE;
        slot->start_y = member_figures[member].middle_y - HALF_PICTURE;
    }
    effect_slots_settled = true;
}

/*
 * @routine C2:F098 BattleGfxStartAtTarget
 * WHAT IT DOES: Makes the animations on the four members start at who is struck. Two slots are drawn for each figure.
 */
void BattleGfxStartAtTarget(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        AnimSlot *slot = anim_slots_of(member);

        slot->owner = slot->target;
        slot->start_x = slot->end_x;
        slot->start_y = slot->end_y;
    }
    BattleGfxTwoEffectRecords();
}

/* The two slots behind the extra animation of the whole screen, that get copies of it. */
enum { LOOSE_COPIES = 2 };

/*
 * @routine C2:F1CA BattleGfxCopyLooseSlot
 * WHAT IT DOES: Makes two copies of the extra animation that is for the whole screen. The three are numbered 0, 1 and
 * 2.
 */
void BattleGfxCopyLooseSlot(void)
{
    AnimSlot *extra = &anim_slots[SLOT_EXTRA];

    extra->copy_number = 0;
    for (u8 copy = 1; copy <= LOOSE_COPIES; copy++) {
        extra[copy] = *extra;
        extra[copy].copy_number = copy;
    }
}

/* The three of them start one after the other. */
void effect_wait_in_turn(void)
{
    enum { APART = 8 };

    for (u8 copy = 0; copy <= LOOSE_COPIES; copy++) {
        anim_slots[SLOT_EXTRA + copy].countdown = APART * (copy + 1);
    }
}

/*
 * @routine C2:F4B3 BattleGfxActorSecondSlot
 * WHAT IT DOES: Finds the second animation slot of who acts.
 */
u8 BattleGfxActorSecondSlot(void)
{
    return BattleGfxWhoActs() * SLOTS_EACH + 1;
}

/*
 * @routine C2:F4CA BattleGfxEffectThreeAroundActor
 * WHAT IT DOES: Effect $12: spaces three pictures at who acts evenly round a circle.
 * HOW: His second to fourth slot start together, their angles a third of a turn apart. The sprites are added to layers
 * 1 and 2, and four slots are drawn for a member.
 */
void BattleGfxEffectThreeAroundActor(void)
{
    enum { PICTURES = 3, THIRD_OF_TURN = 0x55 };
    AnimSlot *slots = &anim_slots[BattleGfxActorSecondSlot()];

    for (unsigned i = 0; i < PICTURES; i++) {
        slots[i].countdown = 1;
        slots[i].orbit_angle = (u8)(i * THIRD_OF_TURN);
    }
    effect_blend(SHOW_1 | SHOW_2, SHOW_SPRITES);
    effect_records_member = PICTURES + 1;
}

/*
 * @routine C2:F4F8 BattleGfxCopyTargetSlots
 * WHAT IT DOES: Gives each figure that is struck more copies of its animation, 1 to 7, each starting some frames after
 * the one before.
 * HOW: The first slot of the figure is copied into the ones after it, numbered from 1 on. A figure that throws the
 * attack back has an animation of its own and gets no copies.
 */
void BattleGfxCopyTargetSlots(u8 copies, u8 delay)
{
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        AnimSlot *first = anim_slots_of(figure);

        if ((targets_apart & battler_bit(figure)) != 0 || (targets_aimed & battler_bit(figure)) == 0) {
            continue;
        }
        for (u8 copy = 1; copy <= copies; copy++) {
            first[copy] = *first;
            first[copy].copy_number = copy;
            first[copy].countdown = first[copy - 1].countdown + delay;
        }
    }
}

/*
 * @routine C2:F6ED BattleGfxSetEffectRecords
 * WHAT IT DOES: Sets how many slots are drawn for each figure, member or enemy.
 */
void set_effect_records(u8 count)
{
    effect_records_member = count;
    effect_records_enemy = count;
}

/*
 * @routine C2:F810 BattleGfxTwoEffectRecords
 * WHAT IT DOES: Effects $0B and $10, the plainest of all and used by most of the attacks: two slots are drawn for each
 * figure.
 */
void BattleGfxTwoEffectRecords(void)
{
    set_effect_records(2);
}

/*
 * @routine C2:F6E1 BattleGfxTrailOne
 * @routine C2:EF5B BattleGfxTrailTwo
 * @routine C2:EEFE BattleGfxTrailFive
 * @routine C2:F590 BattleGfxTrailFiveByEight
 * @routine C2:F011 BattleGfxTrailThreeBlend2
 * WHAT IT DOES: Shows the animation so many times more on each figure that is struck, some frames after one another.
 */
void effect_trail(u8 delay, u8 copies)
{
    BattleGfxCopyTargetSlots(copies, delay);
    set_effect_records(copies + 1);
}

/*
 * @routine C2:F676 BattleGfxTrailShare
 * @routine C2:F674 BattleGfxTrailShareByEight
 * WHAT IT DOES: Shows the animation more often the fewer figures are struck, so that the sprites are enough for all.
 * The window gets its flat shape.
 */
void BattleGfxTrailShare(u8 delay)
{
    const TrailShare *share;
    unsigned struck = 0;

    for (u8 figure = 0; figure < BATTLERS; figure++) {
        if ((targets_aimed & battler_bit(figure)) != 0) {
            struck++;
        }
    }
    share = &trail_shares[struck < TRAIL_ROWS ? struck : TRAIL_ROWS - 1];
    effect_window_shape = WINDOW_FLAT;
    BattleGfxCopyTargetSlots(share->copies, delay);
    set_effect_records(share->slots);
}
