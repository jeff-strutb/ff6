/*
 * event_run.c: running the event script: what holds it up, the table of its
 * commands, and the first group of them, which give an object a script of its own.
 */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "field/field_walkers.h"
#include "field/field_watch.h"
#include "field/kefka_events.h"
#include "field/story_choice.h"

u32 event_place;
u8 event_depth;
EventLevel event_levels[EVENT_LEVELS];
u8 event_waits_for;
u16 event_pause;

static u8 awaited_object;               /* $E2 */

/* The commands by number. Below FIRST_PARTY_COMMAND the number is an object's, and the four from there on are the
   party's places. A number that is in neither table has no command and does what EventStay does. */
enum { FIRST_PARTY_COMMAND = 0x31, FIRST_TABLE_COMMAND = 0x35, COMMANDS = 256 };

static EventCommand *const event_commands[COMMANDS] = {
    [0x35] = EventWaitForObject,
    [0x36] = EventObjectSolid,
    [0x37] = EventObjectSetSprite,
    [0x38] = EventHoldCamera,
    [0x39] = EventReleaseCamera,
    [0x3A] = EventGivePlayerControl,
    [0x3B] = EventTakePlayerControl,
    [0x3C] = EventSetPartyPlaces,
    [0x3D] = EventObjectCreate,
    [0x3E] = EventObjectDelete,
    [0x3F] = EventAssignToParty,
    [0x40] = EventSetUpCharacter,
    [0x41] = EventObjectShow,
    [0x42] = EventObjectHide,
    [0x43] = EventObjectSetPalette,
    [0x44] = EventObjectSetVehicle,
    [0x45] = EventRefreshPartyObjects,
    [0x46] = EventSetActiveParty,
    [0x47] = EventPartyFrontMemberLeads,
    [0x48] = EventShowText,
    [0x49] = EventHoldForTextEnd,
    [0x4A] = EventHoldForTextKey,
    [0x4B] = EventShowTextAndHold,
    [0x4C] = EventBattleReturnToCameraGoal,
    [0x4D] = EventBattle,
    [0x4E] = EventBattleAsSet,
    [0x4F] = EventReloadSavedGame,
    [0x50] = EventTintBackgrounds,
    [0x51] = EventTintBackgroundRange,
    [0x52] = EventTintSprites,
    [0x53] = EventTintSpriteRange,
    [0x54] = EventStopColourMath,
    [0x55] = EventFlashScreen,
    [0x56] = EventAddColour,
    [0x57] = EventSubtractColour,
    [0x58] = EventShakeScreen,
    [0x59] = EventFadeInAtSpeed,
    [0x5A] = EventFadeOutAtSpeed,
    [0x5B] = EventStopFade,
    [0x5C] = EventHoldForFade,
    [0x5D] = EventScrollLayer,
    [0x5E] = EventScrollLayer,
    [0x5F] = EventScrollLayer,
    [0x60] = EventLoadPalette,
    [0x61] = EventColoursToOneShade,
    [0x62] = EventMosaic,
    [0x63] = EventSpotlight,
    [0x64] = EventMovingTilesFrame,
    [0x65] = EventMovingTilesSpeed,
    [0x69] = EventShrineBattle,
    [0x68] = EventPutInHand,
    [0x6A] = EventChangeMapWithFade,
    [0x6B] = EventChangeMap,
    [0x6C] = EventSetParentMap,
    [0x6D] = EventAllMagicPoints,
    [0x6E] = EventStoryChoice,
    [0x6F] = EventDressAsLead,
    [0x70] = EventScrollLayer,
    [0x71] = EventScrollLayer,
    [0x72] = EventScrollLayer,
    [0x73] = EventChangeTilesNow,
    [0x74] = EventChangeTiles,
    [0x75] = EventShowTileChanges,
    [0x76] = EventChapterWon,
    [0x77] = EventRaiseToAverageLevel,
    [0x78] = EventObjectPassThrough,
    [0x79] = EventSetPartyMap,
    [0x7A] = EventObjectSetScript,
    [0x7B] = EventRestoreParty,
    [0x7C] = EventObjectTouchOn,
    [0x7D] = EventObjectTouchOff,
    [0x7E] = EventPlaceParty,
    [0x7F] = EventSetCharacterName,
    [0x80] = EventGiveItem,
    [0x81] = EventTakeItem,
    [0x82] = EventRestorePartyOne,
    [0x83] = EventGiveNewItem,
    [0x84] = EventGiveMoney,
    [0x85] = EventTakeMoney,
    [0x86] = EventGiveEsper,
    [0x87] = EventTakeEsper,
    [0x88] = EventClearStatus,
    [0x89] = EventSetStatus,
    [0x8A] = EventToggleStatus,
    [0x8B] = EventChangeHitPoints,
    [0x8C] = EventChangeMagicPoints,
    [0x8D] = EventTakeOffEquipment,
    [0x8E] = EventTreasureBattle,
    [0x8F] = EventTeachAllSwordSkills,
    [0x90] = EventTeachLastBlitz,
    [0x91] = EventWaitSetTime,
    [0x92] = EventWaitSetTime,
    [0x93] = EventWaitSetTime,
    [0x94] = EventWaitSetTime,
    [0x95] = EventWaitSetTime,
    [0x96] = EventFadeIn,
    [0x97] = EventFadeOut,
    [0x9C] = EventEquipCharacter,
    [0x9E] = EventChaptersWon,
    [0x9F] = EventSavedGameAgain,
    [0xA0] = EventStartTimer,
    [0xA1] = EventStopTimer,
    [0xA2] = EventHideSpareSprites,
    [0xA3] = EventTeachSpell,
    [0xA4] = EventSetLevel,
    [0xA5] = EventDefeatScript,
    [0xA6] = EventLightOff,
    [0xA7] = EventLightOn,
    [0xAC] = EventStartLoadedGame,
    [0xAF] = EventColosseumBattle,
    [0xB0] = EventLoopBegin,
    [0xB1] = EventLoopEnd,
    [0xB2] = EventCall,
    [0xB3] = EventCallTimes,
    [0xB4] = EventWaitFrames,
    [0xB5] = EventWaitQuarters,
    [0xB6] = EventJumpByAnswer,
    [0xB7] = EventJumpIfBattleFlagClear,
    [0xB8] = EventBattleFlagSet,
    [0xB9] = EventBattleFlagClear,
    [0xBC] = EventLoopEndIfFlag,
    [0xBD] = EventJumpByChance,
    [0xBE] = EventCallByCase,
    [0xC0] = EventJumpIfAny,
    [0xC1] = EventJumpIfAny,
    [0xC2] = EventJumpIfAny,
    [0xC3] = EventJumpIfAny,
    [0xC4] = EventJumpIfAny,
    [0xC5] = EventJumpIfAny,
    [0xC6] = EventJumpIfAny,
    [0xC7] = EventJumpIfAny,
    [0xC8] = EventJumpIfAll,
    [0xC9] = EventJumpIfAll,
    [0xCA] = EventJumpIfAll,
    [0xCB] = EventJumpIfAll,
    [0xCC] = EventJumpIfAll,
    [0xCD] = EventJumpIfAll,
    [0xCE] = EventJumpIfAll,
    [0xCF] = EventJumpIfAll,
    [0xD0] = EventFlagSet,
    [0xD1] = EventFlagClear,
    [0xD2] = EventFlagSet,
    [0xD3] = EventFlagClear,
    [0xD4] = EventFlagSet,
    [0xD5] = EventFlagClear,
    [0xD6] = EventFlagSet,
    [0xD7] = EventFlagClear,
    [0xD8] = EventFlagSet,
    [0xD9] = EventFlagClear,
    [0xDA] = EventFlagSet,
    [0xDB] = EventFlagClear,
    [0xDC] = EventFlagSet,
    [0xDD] = EventFlagClear,
    [0xDE] = EventAskWhoIsHere,
    [0xDF] = EventAskWhoExists,
    [0xE0] = EventAskFirstRoster,
    [0xE1] = EventAskSecondRoster,
    [0xE2] = EventAskWhoLeads,
    [0xE3] = EventAskWhoIsInParties,
    [0xE4] = EventAskWhichParty,
    [0xE5] = EventBonusFlagSet,
    [0xE6] = EventBonusFlagClear,
    [0xE7] = EventChoosePicture,
    [0xE8] = EventNumberSet,
    [0xE9] = EventNumberAdd,
    [0xEA] = EventNumberSubtract,
    [0xEB] = EventNumberCompare,
    [0xEC] = EventWatch,
    [0xED] = EventWatchEnd,
    [0xEE] = EventMenuScript,
    [0xEF] = EventPlaySongAtVolume,
    [0xF0] = EventPlaySong,
    [0xF1] = EventFadeInSong,
    [0xF2] = EventFadeOutSong,
    [0xF3] = EventFadeInLastSong,
    [0xF4] = EventPlaySound,
    [0xF5] = EventPlaySoundMoving,
    [0xF6] = EventSoundRequest,
    [0xF7] = EventSongNextPart,
    [0xF8] = EventWaitForSoundEnd,
    [0xF9] = EventWaitForSongPlace,
    [0xFA] = EventWaitForSongEnd,
    [0xFB] = EventRestFrame,
    [0xFC] = EventObjectRounds,
    [0xFD] = EventRestFrame,
    [0xFE] = EventReturn,
    [0xFF] = EventOfKefka
};

static EventWaitingCommand *const event_waiting_commands[COMMANDS] = {
    [0x66] = EventToTitle,
    [0x67] = EventSaveScreen,
    [0x98] = EventNameCharacter,
    [0x99] = EventChooseParties,
    [0x9A] = EventColosseumMenu,
    [0x9B] = EventOpenShop,
    [0x9D] = EventLastBattleOrder,
    [0xA8] = EventCutsceneThird,
    [0xA9] = EventCutsceneFirst,
    [0xAA] = EventCutsceneSecond,
    [0xAB] = EventLoadMenu,
    [0xAD] = EventCutsceneFourth,
    [0xAE] = EventWorldSceneFirst,
    [0xBA] = EventEndingScene,
    [0xBB] = EventTheEnd,
    [0xBF] = EventWorldSceneSecond
};

/*
 * @routine C0:989D EventReset
 * WHAT IT DOES: Leaves no event running, and nothing waited for.
 */
void EventReset(void)
{
    event_pause = 0;
    event_depth = 0;
    event_levels[0].return_to = NO_SCRIPT;
    event_place = NO_SCRIPT;
    event_waits_for = 0;
}

/* Whether a coordinate of the camera is at most one tile from where it is to go. Places on a map go round. */
static bool near_target(u8 place, u8 target)
{
    u8 away = (u8)(target - place);

    return away <= 1 || away == 0xFF;
}

/* Whether what a command asked to wait for is still going on. */
static bool awaited_goes_on(void)
{
    if (event_waits_for & EVENT_WAITS_FOR_OBJECT) {
        if (objects[awaited_object].movement.mover != MOVED_BY_NOTHING) {
            return true;
        }
        event_waits_for &= (u8)~EVENT_WAITS_FOR_OBJECT;
    } else if (event_waits_for & EVENT_WAITS_FOR_FADE) {
        if (!field_fading()) {
            event_waits_for &= (u8)~EVENT_WAITS_FOR_FADE;
        }
        return true;
    } else if (event_waits_for & EVENT_WAITS_FOR_CAMERA) {
        const MapPlace *camera = &map_layers[LAYER_1].middle;

        if (!near_target(camera->x, pan_target_x) || !near_target(camera->y, pan_target_y)) {
            return true;
        }
        event_waits_for &= (u8)~EVENT_WAITS_FOR_CAMERA;
        for (unsigned layer = 0; layer < COUNT(pan_speed); layer++) {
            pan_speed[layer] = (LayerSpeed){ 0, 0 };
        }
    }
    return false;
}

/* Whether something keeps the script from its next command in this frame. */
static bool event_held_up(void)
{
    if (event_pause != 0) {
        event_pause--;
        return true;
    }
    if (object_order_stale) {
        return true;
    }
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (map_layers[layer].redraw != REDRAW_DONE && map_layers[layer].redraw != REDRAW_HELD) {
            return true;
        }
    }
    EventNoteLeaderAndButton();
    return awaited_goes_on();
}

/* Carries out a command that needs no other program. */
static EventTurn carry_out(u8 number, const u8 *operand)
{
    if (number < FIRST_PARTY_COMMAND) {
        return EventObjectCommand(operand);
    }
    if (number < FIRST_TABLE_COMMAND) {
        return EventStartPartyMemberScript(operand);
    }
    if (event_commands[number] == NULL) {
        return EventStay(operand);
    }
    return event_commands[number](operand);
}

/*
 * @routine C0:9A6D EventRun
 * WHAT IT DOES: Runs the event script, one command after the other, until something holds it up or a command ends the
 * event's turn.
 * HOW: Before each command it is held up by, in turn: the script's own rest; the list of objects waiting to be made
 * anew; a layer being redrawn; and what a command asked to wait for: an object's own script, the screen's fade, or the
 * camera not yet within one tile of its goal. When the fade is over the script goes on only a frame later; after the
 * other two it goes on at once, the camera being stopped.
 */
static Flow EventRun(void)
{
    enum { NEXT_COMMAND, OTHER_PROGRAM };
    struct { EventTurn turn; } *k;
    FlowStep *step = FLOW_ENTER(k);
    EventTurn turn;

    do {
        u8 number;
        const u8 *operand;

        if (step->at == NEXT_COMMAND && event_held_up()) {
            break;
        }
        number = event_script[event_place];
        operand = &event_script[event_place + 1];
        if (event_waiting_commands[number] != NULL) {
            step->at = OTHER_PROGRAM;
            if (event_waiting_commands[number](operand, &k->turn) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = NEXT_COMMAND;
            turn = k->turn;
        } else {
            turn = carry_out(number, operand);
        }
    } while (turn == EVENT_GOES_ON);
    return flow_done();
}

/*
 * @routine C0:9A5A EventFrame
 * WHAT IT DOES: The event script's turn in a frame of the field.
 * HOW: Every fourth frame, or every one while the map is one that was loaded already, and never while a map change
 * waits, the list of objects to deal with is made anew. Then the script runs on.
 */
Flow EventFrame(void)
{
    enum { START, RUNS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        object_frame_count++;
        if (!map_wanted && (field_same_map || object_frame_count % 4 == 0)) {
            ObjectBuildOrder();
        }
        step->at = RUNS;
    }
    if (EventRun() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C0:9B5C EventNextCommand
 * WHAT IT DOES: The end of most commands: passes the command, and the next one follows in the same frame.
 */
EventTurn EventNextCommand(u32 length)
{
    event_place += length;
    return EVENT_GOES_ON;
}

/*
 * @routine C0:9B70 EventPassCommand
 * WHAT IT DOES: The end of commands that let a frame go by: passes the command and leaves the next one for the next
 * frame.
 */
EventTurn EventPassCommand(u32 length)
{
    event_place += length;
    return EVENT_TURN_OVER;
}

void event_wait_for_object(u8 object)
{
    awaited_object = object;
    event_waits_for = EVENT_WAITS_FOR_OBJECT;
}

/*
 * @routine C0:9BA5 EventObjectCommand
 * WHAT IT DOES: The commands 0x00 to 0x30: gives the object of that number the script that follows.
 */
EventTurn EventObjectCommand(const u8 *operand)
{
    return EventGiveObjectScript(event_script[event_place], operand);
}

/*
 * @routine C0:9BB4 EventGiveObjectScript
 * WHAT IT DOES: Sets an object going on the script inside the event, and passes that script in the event itself.
 * HOW: The byte after the command is the script's length, and its top bit says that the event is to wait for the
 * object. For an empty place of the party the script goes to the spare object, and the event waits for the party's
 * first instead, but only if he has a script of his own to finish.
 */
EventTurn EventGiveObjectScript(u8 object, const u8 *operand)
{
    enum { COMMAND_AND_LENGTH = 2, WAIT_FOR_IT = 0x80, LENGTH = 0x7F };
    Object *mover = &objects[object];

    mover->movement.mover = MOVED_BY_SCRIPT;
    mover->steps_left = 0;
    mover->script = event_place + COMMAND_AND_LENGTH;
    if (operand[0] & WAIT_FOR_IT) {
        if (object != OBJECT_NOBODY) {
            event_wait_for_object(object);
        } else if (leader_object()->movement.mover == MOVED_BY_SCRIPT) {
            event_wait_for_object(object_order[0]);
        }
    }
    return EventNextCommand((u32)(operand[0] & LENGTH) + COMMAND_AND_LENGTH);
}
