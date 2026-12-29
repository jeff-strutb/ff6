/*
 * field_events.h: the event scripts and the dialogue: what the other parts of
 * the field see of them.
 *
 * An event script is a run of commands in event_script (data/field_events_tables.h).
 * A place in it is an offset from its beginning. NO_SCRIPT, the very first
 * command, does nothing for ever: a script that rests there is no event at all.
 */
#ifndef FF6_FIELD_EVENTS_H
#define FF6_FIELD_EVENTS_H

#include "system/flow.h"
#include "system/game.h"

/* ---- the running event ---- */

/* The event script calls pieces of script, and has them or its own loops run several times: a level for each. */
typedef struct EventLevel {
    u32 return_to;                      /* $0594: where the script goes on when the level is over */
    u32 begin;                          /* $05F4: where the level's script begins */
    u8 runs_left;                       /* $05C4, a level further on: this run counted */
} EventLevel;
enum { EVENT_LEVELS = 16 };

/* What holds the script up; more than one can be asked for. */
enum { EVENT_WAITS_FOR_OBJECT = 0x80, EVENT_WAITS_FOR_FADE = 0x40, EVENT_WAITS_FOR_CAMERA = 0x20 };

extern u32 event_place;                 /* $E5: the command that comes next, or is being carried out */
extern u8 event_depth;                  /* $E8: levels in use; the running one is event_levels[event_depth - 1] */
extern EventLevel event_levels[EVENT_LEVELS];
extern u8 event_waits_for;              /* $E1: EVENT_WAITS_FOR_ bits */

static inline bool event_running(void) { return event_place != NO_SCRIPT; }

/* Starts an event from its first command, with nothing to come back to: what a timer, a tile, a chest, a person spoken
   to or touched, a battle by chance, the menu and a new game all do. Who moves the leader meanwhile is the caller's to
   say. */
void event_start(u32 script);
/* The command a script would come to first if the leader started it now with the A button, past what it asks of the
   event flags. */
u8 event_first_command(u32 script);
/* Opens a level that runs a piece of script so many times and then goes on at return_to. */
void event_call(u32 script, u32 return_to, u8 runs);
/* Has a map's entrance script run before whatever the event script was at. When it is over, event flag
   FLAG_ENTRANCE_RUNS is cleared and the event rests for a frame; the return to where the script was is a command of its
   own in the frame after. */
void event_call_entrance(u32 script);

enum {
    FLAG_ENTRANCE_RUNS = 0x1CF,
    BATTLE_FLAG_TIME_IS_UP = 69,        /* $1DD1 bit 5, in game.battle_flags: a timer that ends battles has run out */
    BATTLE_FLAG_TIMER_SHOWN = 70        /* bit 6: the first timer is to be shown */
};

/* ---- event commands ----
 *
 * One routine carries out one command. `operand` is the bytes after the command's number, as many as it has. It ends
 * by moving the script on, with EventNextCommand (the next command follows at once) or EventPassCommand (it follows in
 * the next frame), or leaves the script where it is, for the command to come up again in the next frame.
 *
 * Commands that other parts hold have this very form, by the record's names: EventSetUpCharacter,
 * EventRaiseToAverageLevel, EventTakeOffEquipment, EventSetCharacterName (field_objects.h); EventSetParentMap,
 * EventChangeTilesNow, EventChangeTiles, EventShowTileChanges (field_map.h).
 */
typedef enum EventTurn { EVENT_GOES_ON, EVENT_TURN_OVER } EventTurn;
typedef EventTurn EventCommand(const u8 *operand);

EventTurn EventNextCommand(u32 length); /* the command's length, its number included */
EventTurn EventPassCommand(u32 length);

/* Whom a command names: 0 to 15 a character, 16 to 47 somebody of the map, 48 the camera, 49 to 52 whoever has the
   first to fourth place of the party the player leads. */
enum { NAMED_CAMERA = 48, NAMED_PARTY_PLACE = 49 };
enum { OBJECT_NOBODY = 49, CHARACTER_NOBODY = 17 };
/* The object's number; OBJECT_NOBODY, a spare object that is never shown, for an empty place. */
u8 EventObjectOffset(u8 named);
/* The character's number; CHARACTER_NOBODY for an empty place. From CHARACTERS up there is no record. */
u8 EventCharacterOffset(u8 named);

void EventReset(void);
void event_random_numbers_start(void);  /* anew, as whenever a saved game is loaded (event_screens.c) */
/* The event script's turn in a frame. It waits when a command opens a menu, a scene or another program. */
Flow EventFrame(void);

/* ---- timers (game.timers) ---- */

void FieldTimersCount(void);            /* a frame on the map */
void FieldTimersElsewhere(void);        /* a frame of a menu or a battle */
void FieldTimerStartEvent(void);

/* ---- what events ask of the rest of the field ---- */

/* How the battle asked for begins. */
enum { BATTLE_WITHOUT_SOUND = 0x40, BATTLE_WITHOUT_MOSAIC = 0x80 };

extern bool battle_wanted;              /* $56: the main loop starts a battle */
extern u8 battle_enter_flags;           /* $078A: BATTLE_WITHOUT_ bits */
extern bool camera_held;                /* $0559: the camera object moves the picture, not the leader */
extern u8 pan_target_x;                 /* $0557: the column the camera goes to; the row: field_objects.h */
extern u8 party_to_restore;             /* $055D: the party led before a touch changed it */
extern bool beam_on;                    /* $0781: a turning shape of light lies over an object */
extern u8 beam_object;                  /* $077F: that object's number */

/* The colours as they should be, which effects start from and go back to; those on show are field_colours
   (field_map.h). */
extern u16 field_colours_kept[256];     /* $7200: the backgrounds'; from 128 ($7300) the objects' */

/* ---- what the party owns, and its condition ---- */

void FieldAddItem(u16 item);
u16 FieldFindMostHitPoints(const Character *who);   /* with what the things worn add, 9999 at the most */
void FieldClearEventFlags(void);        /* for a new game: event flags 0 to 0x2FF */
void FieldClearChestFlags(void);

/* ---- the dialogue ----
 *
 * The text is drawn, letter by letter, into tiles of layer 3's set, from DIALOG_FIRST_TILE on. It normally has four lines of
 * sixteen cells. A cell is 16 by 16 dots, four tiles: upper left, lower left, upper right, lower right. A letter is in
 * the tiles when it is drawn, a page is cleared part by part and the choice's hand moved in DialogUpdate: there is
 * nothing left to send.
 */
enum {
    DIALOG_LINES = 4, CHAPTER_LINES = 10, DIALOG_CELLS_IN_LINE = 16, DIALOG_CELL_TILES = 4,
    DIALOG_TILES = CHAPTER_LINES * DIALOG_CELLS_IN_LINE * DIALOG_CELL_TILES,
    DIALOG_FIRST_TILE = 0x100,
    DIALOG_RIGHT_EDGE = 224,            /* no letter reaches this far */
    DIALOG_LEFT_EDGE = 4,               /* the pen at the beginning of a line */
    DIALOG_CLEAR_STEPS = 9
};

typedef enum DialogState { DIALOG_NONE, DIALOG_RUNS, DIALOG_ENDED } DialogState;
typedef enum DialogKeyWait { DIALOG_KEY_NONE, DIALOG_KEY_PRESS, DIALOG_KEY_RELEASE } DialogKeyWait;
typedef enum DialogWindow { DIALOG_WINDOW_NONE, DIALOG_WINDOW_OPEN, DIALOG_WINDOW_SHUTS } DialogWindow;

extern DialogWindow dialog_window_state;    /* $BA: open also while it opens */
extern bool dialog_text_only;           /* $0564: the text lies over the map without a window */
extern DialogState dialog_state;        /* $0568 */
extern const u8 *dialog_script;         /* $C9: the next byte of the text */
extern u8 dialog_pen;                   /* $BF: where the next letter goes, in dots, plus DIALOG_LEFT_EDGE */
extern u8 dialog_cell;                  /* $C1: the cell the pen is in, counted through the lines, 0 to 63 */
extern DialogKeyWait dialog_key_wait;   /* $D3: what the text waits for the A button to do */
extern u8 dialog_clear_step;            /* $CC: from DIALOG_CLEAR_STEPS down while a full page is cleared */
extern u16 dialog_item;                  /* $0583: the item whose name a text can show */
extern u32 dialog_number;               /* $0754: the number a text can show, as money found; seven digits */

extern bool chapter_menu;
extern u16 locked_rows;
static inline unsigned dialog_lines(void) { return chapter_menu ? CHAPTER_LINES : DIALOG_LINES; }
void DialogReset(void);
void DialogUpdate(void);
/* One step of the text at dialog_script: a letter, or what a code asks for. */
void FieldDialogStep(void);
/* The same, but in English a word that does not fit any more goes to a new line first. */
void FieldDialogWrapAndStep(void);

/* ==== between this part's own files ==== */

/* ---- the script's round: event_run.c and event_flow.c ---- */

extern u16 event_pause;                 /* $E3: frames the script rests */
void event_wait_for_object(u8 object);  /* the script is held until that object has done its own script */
/* The commands that give an object a script: it stands behind the first operand byte, which is its length. */
EventTurn EventGiveObjectScript(u8 object, const u8 *operand);
/* These two carry out several commands each, told apart by the command's own number. */
EventCommand EventObjectCommand, EventStartPartyMemberScript;
/* Puts who looks where, and the A button, among the event flags; before each command. */
void EventNoteLeaderAndButton(void);

/* A command that opens another program and so takes more than a frame. The script stands at it all the while; when it
   is done it has moved the script on, and *turn says whether the next command follows at once. */
typedef Flow EventWaitingCommand(const u8 *operand, EventTurn *turn);

/* event_flow.c */
EventCommand EventLoopBegin, EventLoopEnd, EventLoopEndIfFlag, EventCall, EventCallTimes, EventCallByCase, EventReturn;
EventCommand EventWaitFrames, EventWaitQuarters, EventWaitSetTime, EventRestFrame, EventStay;
EventCommand EventJumpByChance, EventJumpIfBattleFlagClear, EventJumpIfAny, EventJumpIfAll, EventJumpByAnswer;
/* event_object_commands.c */
EventCommand EventWaitForObject, EventObjectSolid, EventObjectPassThrough, EventObjectSetSprite, EventObjectSetPalette;
EventCommand EventObjectSetVehicle, EventObjectCreate, EventObjectDelete, EventObjectShow, EventObjectHide;
EventCommand EventObjectSetScript, EventObjectTouchOn, EventObjectTouchOff;
/* event_party_commands.c */
EventCommand EventRefreshPartyObjects, EventSetActiveParty, EventPartyFrontMemberLeads, EventGivePlayerControl;
EventCommand EventTakePlayerControl, EventAssignToParty, EventSetPartyPlaces, EventSetPartyMap, EventPlaceParty;
EventCommand EventRestoreParty, EventRestorePartyOne;
/* event_camera_commands.c */
EventCommand EventHoldCamera, EventReleaseCamera, EventScrollLayer;
/* event_dialogue_commands.c */
EventCommand EventShowText, EventHoldForTextEnd, EventHoldForTextKey, EventShowTextAndHold;
/* event_battle_commands.c */
EventCommand EventBattleAsSet, EventColosseumBattle, EventTreasureBattle, EventBattle, EventBattleReturnToCameraGoal;
EventCommand EventShrineBattle;
EventCommand EventReloadSavedGame;
/* event_palette_commands.c, event_screen_effects.c, event_picture.c */
EventCommand EventTintBackgrounds, EventTintBackgroundRange, EventTintSprites, EventTintSpriteRange, EventLoadPalette;
EventCommand EventColoursToOneShade, EventStopColourMath, EventFlashScreen, EventAddColour, EventSubtractColour;
EventCommand EventShakeScreen, EventFadeIn, EventFadeOut, EventFadeInAtSpeed, EventFadeOutAtSpeed, EventStopFade;
EventCommand EventHoldForFade, EventMosaic, EventSpotlight, EventMovingTilesFrame, EventMovingTilesSpeed;
EventCommand EventHideSpareSprites, EventChoosePicture, EventLightOff, EventLightOn;
/* event_map_change.c */
EventCommand EventChangeMapWithFade, EventChangeMap;
/* event_belongings.c, event_vitals.c */
EventCommand EventGiveItem, EventTakeItem, EventGiveMoney, EventTakeMoney, EventGiveEsper, EventTakeEsper;
EventCommand EventGiveNewItem;
EventCommand EventTeachAllSwordSkills, EventTeachLastBlitz;
EventCommand EventClearStatus, EventSetStatus, EventToggleStatus, EventChangeHitPoints, EventChangeMagicPoints;
/* event_timers.c, event_flags.c, event_case_word.c */
EventCommand EventStartTimer, EventStopTimer;
EventCommand EventFlagSet, EventFlagClear, EventBattleFlagSet, EventBattleFlagClear;
EventCommand EventBonusFlagSet, EventBonusFlagClear;
EventCommand EventAskWhichParty, EventAskWhoIsInParties, EventAskWhoIsHere, EventAskWhoExists, EventAskWhoLeads;
EventCommand EventAskFirstRoster, EventAskSecondRoster;
EventCommand EventNumberSet, EventNumberAdd, EventNumberSubtract, EventNumberCompare;
/* event_sound.c */
EventCommand EventPlaySong, EventPlaySongAtVolume, EventFadeInSong, EventFadeOutSong, EventFadeInLastSong;
EventCommand EventPlaySound, EventPlaySoundMoving, EventSoundRequest, EventSongNextPart, EventWaitForSoundEnd;
EventCommand EventWaitForSongPlace, EventWaitForSongEnd;
/* event_screens.c */
EventCommand EventEquipCharacter, EventStartLoadedGame;
EventWaitingCommand EventNameCharacter, EventChooseParties, EventOpenShop, EventLastBattleOrder, EventColosseumMenu;
EventWaitingCommand EventLoadMenu, EventCutsceneFirst, EventCutsceneSecond, EventCutsceneThird, EventCutsceneFourth;
EventWaitingCommand EventWorldSceneFirst, EventWorldSceneSecond, EventEndingScene, EventTheEnd, EventSaveScreen;
EventWaitingCommand EventToTitle;

/* ---- the dialogue's files ---- */

typedef struct DialogTimeLimit {
    bool on;                            /* $056B, top bit: the wait for the button ends by itself */
    u16 frames;                         /* its low bits: left until then */
} DialogTimeLimit;
extern DialogTimeLimit dialog_time_limit;
extern u16 dialog_pause;                /* $0569: frames the text rests */
extern u8 dialog_answer;                /* $056E: the line of a choice that the hand is at, or that was taken, from 0 */
enum { CHOICE_LINES = CHAPTER_LINES };
extern u8 choice_count;                 /* $056F: lines of the choice on the page */
extern u8 choice_cells[CHOICE_LINES];   /* $0570: the cell each begins at, where the hand stands */
extern bool dialog_expanding;           /* $CF: the letters come out of a name, a number or the like, not the script */

void DialogOpenMessage(u16 number);     /* dialog_state.c */
void DialogOpenAgain(void);             /* the one opened last, from its beginning */
const u8 *field_touch_message(u16 number); /* touch_messages.c: its words with the touch controls; NULL: the same */
bool FieldDialogDrawLetter(u16 letter); /* dialog_letters.c: false if it did not fit and is to be drawn again */
void FieldDialogNewLine(void);
void FieldDialogNewPage(void);
void FieldDialogClearStrip(void);
u32 DialogMeasureWord(bool expanding);  /* dialog_word_width.c: dots up to the next space */

#endif
