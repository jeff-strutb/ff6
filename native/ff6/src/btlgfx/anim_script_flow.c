/* anim_script_flow.c: animation scripts: the commands by their numbers, and those that jump or wait. */
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"

/* A command does its work at once, or `waits` for frames. One without either does nothing. */
typedef struct ScriptCommand {
    void (*run)(void);
    Flow (*waits)(void);
} ScriptCommand;

/* The main family: bytes 0x80 to 0xFE. */
enum { COMMAND_MORE = 0x80, COMMAND_BATTLE = 0xC7 };
static const ScriptCommand MAIN_COMMANDS[] = {
    [0x00] = { NULL, NULL },               /* MORE_COMMANDS */
    [0x01] = { BattleGfxAnimPoseOwner, NULL },
    [0x02] = { BattleGfxAnimPoseTarget, NULL },
    [0x03] = { BattleGfxAnimStep, NULL },
    [0x04] = { BattleGfxAnimSetPictureTime, NULL },
    [0x05] = { BattleGfxAnimPlaceOnStart, NULL },
    [0x06] = { BattleGfxAnimStepOwner, NULL },
    [0x07] = { BattleGfxAnimStepTarget, NULL },
    [0x08] = { BattleGfxAnimHopForward, NULL },
    [0x09] = { BattleGfxAnimLoopStart, NULL },
    [0x0A] = { BattleGfxAnimLoopEnd, NULL },
    [0x0B] = { BattleGfxAnimPictureLoopStart, NULL },
    [0x0C] = { BattleGfxAnimPictureLoopEnd, NULL },
    [0x0D] = { BattleGfxAnimMeasureToPlace, NULL },     /* in the new summons' scripts only */
    [0x0E] = { BattleGfxAnimSetBehindByHand, NULL },
    [0x0F] = { BattleGfxAnimStepIfNearHand, NULL },
    [0x10] = { BattleGfxAnimSetPriority, NULL },
    [0x11] = { BattleGfxAnimStartAsOwner, NULL },
    [0x12] = { BattleGfxAnimFly, NULL },
    [0x13] = { BattleGfxAnimSetDistance, NULL },
    [0x14] = { BattleGfxAnimAimAtRandomSpot, NULL },
    [0x15] = { BattleGfxAnimMeasureFlight, NULL },
    [0x16] = { BattleGfxAnimFlyAndReturn, NULL },
    [0x17] = { BattleGfxAnimStartReturnFlight, NULL },
    [0x18] = { BattleGfxAnimCyclePictures, NULL },
    [0x19] = { BattleGfxAnimSetPictureBits, NULL },
    [0x1A] = { BattleGfxAnimFaceAsTarget, NULL },
    [0x1B] = { BattleGfxAnimSetBehindByTargetSide, NULL },
    [0x1C] = { BattleGfxAnimStepIfTargetUsual, NULL },
    [0x1D] = { BattleGfxAnimPictureByTargetSide, NULL },
    [0x1E] = { BattleGfxAnimTurnByTargetSide, NULL },
    [0x1F] = { BattleGfxAnimLoopStartByTargets, NULL },
    [0x20] = { BattleGfxAnimLeapForward, NULL },
    [0x21] = { BattleGfxAnimLeapBack, NULL },
    [0x22] = { BattleGfxAnimTurnPictures, NULL },
    [0x23] = { BattleGfxAnimTurnColoursUp, NULL },
    [0x24] = { BattleGfxAnimTurnColoursDown, NULL },
    [0x25] = { BattleGfxAnimSetRoundWindowAll, NULL },
    [0x26] = { BattleGfxAnimChangeRoundWindow, NULL },
    [0x27] = { BattleGfxAnimDrawRoundWindow, NULL },
    [0x28] = { BattleGfxAnimRoundWindowOnStart, NULL },
    [0x29] = { BattleGfxAnimMoveRoundWindow, NULL },
    [0x2A] = { BattleGfxAnimSetLayer3Darker, NULL },
    [0x2B] = { BattleGfxAnimSetLayer3Lighter, NULL },
    [0x2C] = { BattleGfxAnimSetWaves, NULL },
    [0x2D] = { BattleGfxAnimChooseScrollTable, NULL },
    [0x2E] = { BattleGfxAnimRunWaves, NULL },
    [0x2F] = { BattleGfxAnimSetBackgroundDarker, NULL },
    [0x30] = { BattleGfxAnimSetBackgroundLighter, NULL },
    [0x31] = { BattleGfxAnimSetSpritesDarker, NULL },
    [0x32] = { BattleGfxAnimSetSpritesLighter, NULL },
    [0x33] = { BattleGfxAnimStepLayer3Lighter, NULL },
    [0x34] = { BattleGfxAnimStepLayer3Darker, NULL },
    [0x35] = { BattleGfxAnimStepBackgroundLighter, NULL },
    [0x36] = { BattleGfxAnimStepBackgroundDarker, NULL },
    [0x37] = { BattleGfxAnimStepSpritesLighter, NULL },
    [0x38] = { BattleGfxAnimStepSpritesDarker, NULL },
    [0x39] = { BattleGfxAnimSetEnemiesDarker, NULL },
    [0x3A] = { BattleGfxAnimSetEnemiesLighter, NULL },
    [0x3B] = { BattleGfxAnimStepEnemiesLighter, NULL },
    [0x3C] = { BattleGfxAnimStepEnemiesDarker, NULL },
    [0x3D] = { BattleGfxAnimKeepMaps, NULL },
    [0x3E] = { BattleGfxAnimSetMosaic, NULL },
    [0x3F] = { BattleGfxAnimCall, NULL },
    [0x40] = { BattleGfxAnimReturn, NULL },
    [0x41] = { BattleGfxAnimFlyThrough, NULL },
    [0x42] = { BattleGfxAnimLetGoOn, NULL },
    [0x43] = { BattleGfxAnimRoundWindowOnGoal, NULL },
    [0x44] = { BattleGfxAnimAnchorLayer, NULL },
    [0x45] = { BattleGfxAnimJumpByBlow, NULL },
    [0x46] = { BattleGfxAnimHomeMember, NULL },
    [0x47] = { NULL, NULL },               /* BATTLE_COMMANDS */
    [0x48] = { BattleGfxAnimSetPoseRow, NULL },
    [0x49] = { BattleGfxAnimPlaySound, NULL },
    [0x4A] = { BattleGfxAnimSetFastSteps, NULL },
    [0x4B] = { BattleGfxAnimSetTrail, NULL },
    [0x4C] = { BattleGfxAnimSetLayer1Darker, NULL },
    [0x4D] = { BattleGfxAnimSetLayer1Lighter, NULL },
    [0x4E] = { BattleGfxAnimStepLayer1Lighter, NULL },
    [0x4F] = { BattleGfxAnimStepLayer1Darker, NULL },
    [0x50] = { BattleGfxAnimSetAllPriorities, NULL },
    [0x51] = { BattleGfxAnimHoldDrawingOrder, NULL },
    [0x52] = { BattleGfxAnimSetGoal, NULL },
    [0x53] = { BattleGfxAnimRoundWindowOnMember, NULL },
    [0x54] = { BattleGfxAnimSetColourArithmetic, NULL },
    [0x55] = { BattleGfxAnimTurnTarget, NULL },
    [0x56] = { BattleGfxAnimSetBackgroundDrift, NULL },
    [0x57] = { BattleGfxAnimSway, NULL },
    [0x58] = { BattleGfxAnimCircleMember, NULL },
    [0x59] = { BattleGfxAnimSetOwnerPriority, NULL },
    [0x5A] = { BattleGfxAnimSwingOnWave, NULL },
    [0x5B] = { BattleGfxAnimSkipUnlessInPlace, NULL },
    [0x5C] = { BattleGfxAnimTriangleDraw, NULL },
    [0x5D] = { BattleGfxAnimTriangleSet, NULL },
    [0x5E] = { BattleGfxAnimTriangleToOwner, NULL },
    [0x5F] = { BattleGfxAnimTriangleToTarget, NULL },
    [0x60] = { BattleGfxAnimTriangleChange, NULL },
    [0x61] = { BattleGfxAnimShowOwner, NULL },
    [0x62] = { BattleGfxAnimEnemyLeapsAhead, NULL },
    [0x63] = { BattleGfxAnimEnemyLeapsBack, NULL },
    [0x64] = { BattleGfxAnimSetLineByBattlers, NULL },
    [0x65] = { BattleGfxAnimMemberLeapsAhead, NULL },
    [0x66] = { BattleGfxAnimMemberLeapsBack, NULL },
    [0x67] = { BattleGfxAnimSetLineByPlaces, NULL },
    [0x68] = { BattleGfxAnimSwirl, NULL },
    [0x69] = { BattleGfxAnimShakePicture, NULL },
    [0x6A] = { BattleGfxAnimPickMapQuarter, NULL },
    [0x6B] = { BattleGfxAnimJumpBySlotCount, NULL },
    [0x6C] = { BattleGfxAnimSetSlotLayer, NULL },
    [0x6D] = { BattleGfxAnimHomePicture, NULL },
    [0x6E] = { BattleGfxAnimSetTargetPriority, NULL },
    [0x6F] = { BattleGfxAnimSwirlFlat, NULL },
    [0x70] = { BattleGfxAnimJumpByTarget, NULL },
    [0x71] = { BattleGfxAnimShowTarget, NULL },
    [0x72] = { BattleGfxAnimMeasureBackward, NULL },
    [0x73] = { BattleGfxAnimJumpByOwner, NULL },
    [0x74] = { BattleGfxAnimSetPicturesBehind, NULL },
    [0x75] = { BattleGfxAnimLoopWhileOthersRun, NULL },
    [0x76] = { BattleGfxAnimTriangleDrawSkewed, NULL },
    [0x77] = { NULL, NULL },               /* waited for a line of the picture; only goes over its parameter */
    [0x78] = { BattleGfxAnimJumpBySide, NULL },
    [0x79] = { BattleGfxAnimSetGlow, NULL },
    [0x7A] = { BattleGfxAnimJump, NULL },
    [0x7B] = { BattleGfxAnimSetPartyDarker, NULL },
    [0x7C] = { BattleGfxAnimSetPartyLighter, NULL },
    [0x7D] = { BattleGfxAnimStepPartyLighter, NULL },
    [0x7E] = { BattleGfxAnimStepPartyDarker, NULL },
};

/* Those behind 0x80, by the byte after it. */
static const ScriptCommand MORE_COMMANDS[] = {
    [0x00] = { BattleGfxAnimAimAtOwnerPlace, NULL },
    [0x01] = { BattleGfxAnimEndLeap, NULL },
    [0x02] = { BattleGfxAnimKeepOwnerFacing, NULL },
    [0x03] = { BattleGfxAnimRestoreOwnerFacing, NULL },
    [0x04] = { BattleGfxAnimRandomOrbit, NULL },
    [0x05] = { BattleGfxAnimStartWeaponInHand, NULL },
    [0x06] = { BattleGfxAnimStartSwirl, NULL },
    [0x07] = { BattleGfxAnimSetSwirlMiddle, NULL },
    [0x08] = { BattleGfxAnimOffsetFromFlight, NULL },
    [0x09] = { BattleGfxAnimSortByLine, NULL },
    [0x0A] = { BattleGfxAnimSlantedOrbit, NULL },
    [0x0B] = { BattleGfxAnimSpiral, NULL },
    [0x0C] = { BattleGfxAnimFollowFirstSlot, NULL },
    [0x0D] = { BattleGfxAnimLeapToEnd, NULL },
    [0x0E] = { BattleGfxAnimKeepEnemyPlace, NULL },
    [0x0F] = { BattleGfxAnimScatterForward, NULL },
    [0x10] = { BattleGfxAnimPlaceOnGoal, NULL },
    [0x11] = { BattleGfxAnimSpiralAtRandom, NULL },
    [0x12] = { BattleGfxAnimSpiralAtZero, NULL },
    [0x13] = { NULL, BattleGfxAnimToggleImp },
    [0x14] = { BattleGfxAnimSetTargetVanished, NULL },
    [0x15] = { BattleGfxAnimWindowOnSlot, NULL },
    [0x16] = { BattleGfxAnimClearAngles, NULL },
    [0x17] = { BattleGfxAnimTargetBehind, NULL },
    [0x18] = { BattleGfxAnimLoadPictureColours, NULL },
    [0x19] = { BattleGfxAnimStandOnOwner, NULL },
    [0x1A] = { BattleGfxAnimShowTargetEnemy, NULL },
    [0x1B] = { BattleGfxAnimMoveBattlerOnly, NULL },
    [0x1C] = { BattleGfxAnimDarken, NULL },
    [0x1D] = { BattleGfxAnimCircleWide, NULL },
    [0x1E] = { BattleGfxAnimSinkLayerB, NULL },
    [0x1F] = { BattleGfxAnimRoundLayerB, NULL },
    [0x20] = { BattleGfxAnimBendLayerB, NULL },
    [0x21] = { BattleGfxAnimSetCircleDepth, NULL },
    [0x22] = { BattleGfxAnimBendLayerA, NULL },
    [0x23] = { BattleGfxAnimSinkLayerA, NULL },
    [0x24] = { BattleGfxAnimClearScrollB, NULL },
    [0x25] = { BattleGfxAnimClearScrollA, NULL },
    [0x26] = { BattleGfxAnimHideParty, NULL },
    [0x27] = { BattleGfxAnimStopFigureTransfers, NULL },
    [0x28] = { BattleGfxAnimSetPartyPriority, NULL },
    [0x29] = { BattleGfxAnimHideCursors, NULL },
    [0x2A] = { BattleGfxAnimLoadSpritePalette, NULL },
    [0x2B] = { BattleGfxAnimLoadLayerAPalette, NULL },
    [0x2C] = { BattleGfxAnimLoadLayerBPalette, NULL },
    [0x2D] = { BattleGfxAnimJumpByFormation, NULL },
    [0x2E] = { BattleGfxAnimSetPlace, NULL },
    [0x2F] = { BattleGfxAnimScatterAround, NULL },
    [0x30] = { BattleGfxAnimLoadHalfPalette, NULL },
    [0x31] = { BattleGfxAnimWaveDownLarge, NULL },
    [0x32] = { BattleGfxAnimJumpByFacing, NULL },
    [0x33] = { BattleGfxAnimRainbowWaves, NULL },
    [0x34] = { BattleGfxAnimCopyThreePalettes, NULL },
    [0x35] = { BattleGfxAnimEnemyColoursUp, NULL },
    [0x36] = { BattleGfxAnimEnemyColoursDown, NULL },
    [0x37] = { BattleGfxAnimClearLineColours, NULL },
    [0x38] = { BattleGfxAnimLayer3InFront, NULL },
    [0x39] = { BattleGfxAnimBlueWaves, NULL },
    [0x3A] = { BattleGfxAnimSetDarkness, NULL },
    [0x3B] = { BattleGfxAnimRecolourTarget, NULL },
    [0x3C] = { BattleGfxAnimRestoreTargetColours, NULL },
    [0x3D] = { BattleGfxAnimAimBesideTarget, NULL },
    [0x3E] = { BattleGfxAnimSetLayersShown, NULL },
    [0x3F] = { BattleGfxAnimWaitForColumn, NULL },
    [0x40] = { BattleGfxAnimSetMode, NULL },
    [0x41] = { BattleGfxAnimScalePlane, NULL },
    [0x42] = { BattleGfxAnimSetPlaneEdges, NULL },
    [0x43] = { BattleGfxAnimSmearUp, NULL },
    [0x44] = { BattleGfxAnimFollowSlotBefore, NULL },
    [0x45] = { BattleGfxAnimWindowLayers1And2, NULL },
    [0x46] = { BattleGfxAnimSetLayerMap, NULL },
    [0x47] = { BattleGfxAnimSetColourMath, NULL },
    [0x48] = { BattleGfxAnimRemoveTargetEnemy, NULL },
    [0x49] = { BattleGfxAnimRandomPalette, NULL },
    [0x4A] = { BattleGfxAnimClearPartyTurns, NULL },
    [0x4B] = { BattleGfxAnimTwoColourWaves, NULL },
    [0x4C] = { BattleGfxAnimMarkPlace, NULL },
    [0x4D] = { BattleGfxAnimFlyFromMark, NULL },
    [0x4E] = { BattleGfxAnimPlainPictures, NULL },
    [0x4F] = { BattleGfxAnimPlaceOnOwner, NULL },
    [0x50] = { BattleGfxAnimStreamLayerB, NULL },
    [0x51] = { BattleGfxAnimMirrorBattlers, NULL },
    [0x52] = { BattleGfxAnimCircleSmall, NULL },
    [0x53] = { BattleGfxAnimWalkToRow, NULL },
    [0x54] = { BattleGfxAnimToggleRow, NULL },
    [0x55] = { BattleGfxAnimSmearDown, NULL },
    [0x56] = { BattleGfxAnimStreamLayerA, NULL },
    [0x57] = { BattleGfxAnimWindowLayers3And4, NULL },
    [0x58] = { BattleGfxAnimSetRoundWindow, NULL },
    [0x59] = { BattleGfxAnimOpenShutter, NULL },
    [0x5A] = { BattleGfxAnimFallStep, NULL },
    [0x5B] = { BattleGfxAnimFallStart, NULL },
    [0x5C] = { BattleGfxAnimFallClear, NULL },
    [0x5D] = { BattleGfxAnimBob, NULL },
    [0x5E] = { BattleGfxAnimSpinPlane, NULL },
    [0x5F] = { BattleGfxAnimBlueFromEdges, NULL },
    [0x60] = { BattleGfxAnimToggleOwnerStates, NULL },
    [0x61] = { BattleGfxAnimSwingDown, NULL },
    [0x62] = { BattleGfxAnimSwingAcross, NULL },
    [0x63] = { BattleGfxAnimWaveDownSmall, NULL },
    [0x64] = { BattleGfxAnimSmallTiles, NULL },
    [0x65] = { BattleGfxAnimRandomPaletteOften, NULL },
    [0x66] = { BattleGfxAnimClearOffset, NULL },
    [0x67] = { BattleGfxAnimLoadPictureColoursB, NULL },
    [0x68] = { NULL, BattleGfxAnimTakeLayerAPalette },
    [0x69] = { BattleGfxAnimOwnerBehind, NULL },
    [0x6A] = { BattleGfxAnimAlignBottoms, NULL },
    [0x6B] = { BattleGfxAnimAlignTops, NULL },
    [0x6C] = { BattleGfxAnimBlankMaps, NULL },
    [0x6D] = { BattleGfxAnimForbidMenus, NULL },
    [0x6E] = { NULL, NULL },               /* no script has it */
    [0x6F] = { BattleGfxAnimAskHdma5, NULL },
    [0x70] = { BattleGfxAnimLevelLayerB, NULL },
    [0x71] = { BattleGfxAnimRestoreThreePalettes, NULL },
    [0x72] = { BattleGfxSkipIfAsDrawn, NULL },
    [0x73] = { BattleGfxAnimShowDie, NULL },
    [0x74] = { BattleGfxSkipUnlessHome, NULL },
    [0x75] = { BattleGfxAnimationSwingDown, NULL },
    [0x76] = { BattleGfxBendLinesUpward, NULL },
    [0x77] = { BattleGfxCarryMember, NULL },
    [0x78] = { BattleGfxPutMemberDown, NULL },
    [0x79] = { BattleGfxPartyStepsDown, NULL },
    [0x7A] = { BattleGfxPartyStepsUp, NULL },
    [0x7B] = { BattleGfxTurnParty, NULL },
    [0x7C] = { BattleGfxSwapEnds, NULL },
    [0x7D] = { BattleGfxSkipIfEC10, NULL },
    [0x7E] = { BattleGfxAnimationTurnMemberOver, NULL },
    [0x7F] = { BattleGfxAnimationHideEnemies, NULL },
    [0x80] = { BattleGfxAnimationDarken, NULL },
    [0x81] = { BattleGfxAnimationDarkenStart, NULL },
    [0x82] = { BattleGfxAnimationMoveEnemies, NULL },
    [0x83] = { BattleGfxMoveEnemyAway, NULL },
    [0x84] = { BattleGfxAnimationEnemyBack, NULL },
    [0x85] = { BattleGfxAnimationLoadColours, NULL },
    [0x86] = { BattleGfxAnimationSound, NULL },
    [0x87] = { BattleGfxAnimationSoundIfAsked, NULL },
    [0x88] = { BattleGfxAnimationToMember, NULL },
    [0x89] = { BattleGfxAnimationShake, NULL },
    [0x8A] = { BattleGfxAnimationEnemyLowest, NULL },
    [0x8B] = { BattleGfxAnimationSound2C, NULL },
    [0x8C] = { BattleGfxAnimationSoundMiddle, NULL },
    /* from here on in the new summons' scripts only (summon_pictures.c) */
    [0x8D] = { BattleGfxAnimSkipByte, NULL },
    [0x8E] = { BattleGfxAnimRandomAngle, NULL },
    [0x8F] = { NULL, NULL },               /* no script has it */
    [0x90] = { NULL, BattleGfxAnimNextTiles },
    [0x91] = { BattleGfxAnimShutWindow, NULL },
    [0x92] = { BattleGfxAnimSkipByte, NULL },
    [0x93] = { NULL, BattleGfxAnimSecondBack },
    [0x94] = { BattleGfxAnimBallOfDarkness, NULL },
    [0x95] = { NULL, NULL },               /* does nothing */
    [0x9B] = { BattleGfxAnimJumpByFrame, NULL },
    [0xA4] = { BattleGfxAnimJumpByBlowTo, NULL },       /* 0xA0 and the number of the last place */
    [0xA6] = { BattleGfxAnimJumpByBlowTo, NULL },
    [0xA7] = { BattleGfxAnimJumpByBlowTo, NULL },
    [0xA8] = { BattleGfxAnimJumpByBlowTo, NULL },
};

/* Those behind 0xC7, by the byte after it: what touches the battle at large. */
static const ScriptCommand BATTLE_COMMANDS[] = {
    [0x00] = { BattleGfxScriptFaceWay, NULL },
    [0x01] = { BattleGfxScriptStayHere, NULL },
    [0x02] = { BattleGfxScriptKeepPlace, NULL },
    [0x03] = { BattleGfxScriptBackToKeptPlace, NULL },
    [0x04] = { BattleGfxScriptGoalAtKeptPlace, NULL },
    [0x05] = { BattleGfxScriptGoalAtCharacter, NULL },
    [0x06] = { BattleGfxScriptPutMemberAt, NULL },
    [0x07] = { BattleGfxScriptPoseByWay, NULL },
    [0x08] = { BattleGfxScriptShiftGoal, NULL },
    [0x09] = { BattleGfxScriptPoseByWayB, NULL },
    [0x0A] = { NULL, BattleGfxScriptChangeBackground },
    [0x0B] = { BattleGfxScriptSoundOrder, NULL },
    [0x0C] = { BattleGfxScriptChangeLook, NULL },
    [0x0D] = { BattleGfxScriptTurnedEnemyColours, NULL },
    [0x0E] = { BattleGfxScriptShakeScreen, NULL },
    [0x0F] = { NULL, NULL },               /* cleared a flag that nobody looks at */
    [0x10] = { BattleGfxScriptShowCharacter, NULL },
    [0x11] = { BattleGfxScriptHoldStatusPictures, NULL },
};

static const ScriptCommand *command_in(const ScriptCommand *commands, size_t count, u8 number)
{
    static const ScriptCommand NOTHING = { NULL, NULL };

    return number < count ? &commands[number] : &NOTHING;
}

/* The command whose first byte is `first`, by the byte after it when it is one of the further ones. */
static const ScriptCommand *find_command(u8 first, u8 second)
{
    switch (first) {
    case COMMAND_MORE:
        return command_in(MORE_COMMANDS, COUNT(MORE_COMMANDS), second);
    case COMMAND_BATTLE:
        return command_in(BATTLE_COMMANDS, COUNT(BATTLE_COMMANDS), second);
    default:
        return command_in(MAIN_COMMANDS, COUNT(MAIN_COMMANDS), first & 0x7F);
    }
}

/*
 * @routine C1:D9D4 BattleGfxAnimRunCommand
 * @routine C1:C875 BattleGfxAnimationMore
 * @routine C1:C870 BattleGfxAnimationMoreFar
 * @routine C2:C081 BattleGfxScriptExtraCommand
 * WHAT IT DOES: Carries out one script command, with the script on its first byte.
 */
Flow BattleGfxAnimRunCommand(u8 command)
{
    enum { START, WAITS };
    struct { u8 second; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        anim_script++;
        k->second = *anim_script;
        if (find_command(command, k->second)->run != NULL) {
            find_command(command, k->second)->run();
        }
        if (find_command(command, k->second)->waits == NULL) {
            break;
        }
        step->at = WAITS;
        // fall through
    case WAITS:
        if (find_command(command, k->second)->waits() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* A script's jump, as a command does it: the player's own step still comes. */
void anim_script_jump(const u8 *place)
{
    anim_script = anim_scripts + (place[0] | place[1] << 8) - 1;
}

/* Goes on where entry number `entry` of a list of places says. */
static void jump_by_list(const u8 *list, u8 entry)
{
    anim_script_jump(list + entry * 2);
}

/*
 * @routine C1:D0DD BattleGfxAnimWaitForColumn
 * WHAT IT DOES: Script command: holds the script until the picture of the first loose slot stands over the column this
 * slot started from, or its mirror image.
 * HOW: Columns are 8 dots wide. The other slot's place counts from 8 dots further left, but not with the party between
 * the enemies. While it is not there the script goes back to the picture before this command.
 */
void BattleGfxAnimWaitForColumn(void)
{
    u8 start = (u8)anim_slot->start_x;
    u8 left_by = sides_stand == STAND_PARTY_BETWEEN ? 0 : 8;
    s16 x = anim_slots[LOOSE_SLOTS].x;
    u8 seen = (u8)((u8)(x - left_by) >> 3);

    if ((x & 0x100) != 0 || (seen != start >> 3 && seen != (u8)-start >> 3)) {
        anim_script -= 3;
    }
}

/*
 * @routine C1:D33B BattleGfxAnimJumpByFacing
 * WHAT IT DOES: Script command: jumps to one of two places, by which way the animation faces.
 */
void BattleGfxAnimJumpByFacing(void)
{
    jump_by_list(anim_script + 1, anim_slot->facing != 0);
}

/*
 * @routine C1:D402 BattleGfxAnimFormationKind
 * WHAT IT DOES: How the sides stand for the slot's owner. With the enemies between the party's halves, the third and
 * fourth member have it as when taken from behind, everybody else as when the party is between.
 */
static SidesStand formation_kind(void)
{
    if (sides_stand != STAND_MONSTERS_BETWEEN) {
        return sides_stand;
    }
    return anim_slot->owner == 2 || anim_slot->owner == 3 ? STAND_FROM_BEHIND : STAND_PARTY_BETWEEN;
}

/*
 * @routine C1:D420 BattleGfxAnimJumpByFormation
 * WHAT IT DOES: Script command: jumps to one of three places, by how the sides stand for the slot's owner.
 */
void BattleGfxAnimJumpByFormation(void)
{
    jump_by_list(anim_script + 1, (u8)formation_kind());
}

/*
 * @routine C1:DB20 BattleGfxAnimJump
 * WHAT IT DOES: Script command: goes on elsewhere.
 */
void BattleGfxAnimJump(void)
{
    anim_script_jump(anim_script);
}

/*
 * @routine C1:DB2E BattleGfxAnimJumpBySide
 * WHAT IT DOES: Script command: jumps to one of two places: the second is for a member in armour.
 */
void BattleGfxAnimJumpBySide(void)
{
    jump_by_list(anim_script, member_in_armour(anim_slot->owner < MEMBERS ? anim_slot->owner : anim_slot->target));
}

/*
 * @routine C1:DB85 BattleGfxAnimJumpByBattler
 * WHAT IT DOES: Goes on where the script's list says for one figure: four places for the members, one for all enemies.
 */
static void jump_by_figure(u8 figure)
{
    jump_by_list(anim_script, figure < MEMBERS ? figure : MEMBERS);
}

/*
 * @routine C1:DB77 BattleGfxAnimJumpByOwner
 * WHAT IT DOES: Script command: jumps by who the slot belongs to.
 */
void BattleGfxAnimJumpByOwner(void)
{
    jump_by_figure(anim_slot->owner);
}

/*
 * @routine C1:DB7F BattleGfxAnimJumpByTarget
 * WHAT IT DOES: Script command: jumps by whom the slot is aimed at.
 */
void BattleGfxAnimJumpByTarget(void)
{
    jump_by_figure(anim_slot->target);
}
