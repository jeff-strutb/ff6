/*
 * field_frame.h: the field's main loop and its frame work, the way to the other
 * programs and back, random battles, and what is laid over the picture: fades,
 * tints, light, mosaic, shaking, the dialogue window.
 */
#ifndef FF6_FIELD_FRAME_H
#define FF6_FIELD_FRAME_H

#include "field/field.h"
#include "system/flow.h"
#include "system/game.h"
#include "system/types.h"

/* ---- the frame ---- */

extern u8 field_frame_count_2;          /* $46: frames, as field_frame_count, but begun again before a battle; drives
                                           waves, shaking and slow walking on slopes */
extern bool field_same_map;             /* $58: the map to open is loaded already, as after a battle or the menu */
extern bool field_menu_wanted;          /* $59: the menu opens once the picture has faded out */

extern bool field_frame_shown;          /* a frame of the map has been on the screen since it came on: only then do its
                                           moving tiles go on */

Flow FieldMainLoop(void);               /* never ends */
void FieldStartMap(void);               /* the main loop opens game.map at once, whatever the picture's fade */
void FieldVblank(void);                 /* the frame work */
void FieldScreenOff(void);              /* black, and no frame work: for loading a map, or another program */
void FieldScreenOn(void);               /* the frame work runs again; the picture still dark, for the fade to raise */
void FieldSetScreen(void);              /* `picture` as a map needs it */
void FieldHideSprites(void);

/* ---- other programs ---- */

void FieldNewGameInit(void);
void field_game_clear(void);            /* a new game's state, while a script goes on */
Flow FieldRunWorldMap(void);
Flow FieldEnterBattle(void);
Flow FieldCallMenu(void);               /* menu_request says which; its answer is there after */
void FieldCallMenuExtra(void);          /* the best a character can wear, by the script: menu_request.operand */
void FieldNoteLeader(void);             /* into the game, before a battle or the menu: who leads, and how he stands */
void FieldCheckMenuButton(void);
Flow FieldMenuAndLoop(void);            /* the menu, if it is wanted and the picture is dark */
Flow FieldReloadKeepExperience(void);
void FieldRestorePartyObjects(void);
/* The gains of the levels after `from` up to `to`, on the character's most hit or magic points. */
void FieldAddLevelHitPoints(Character *character, u8 from, u8 to);
void FieldAddLevelMagicPoints(Character *character, u8 from, u8 to);

/* ---- chance ---- */

u8 FieldRandom(void);                   /* for events and movement */
u8 FieldRandomDanger(void);             /* whether a battle comes */
u8 FieldRandomFormation(void);          /* which */
bool FieldWorldEncounter(void);
void FieldStepEncounter(void);

/* ---- sound ---- */

void FieldPlayEffect(u8 effect);
void FieldPlayMapSong(void);

/* ---- fades ---- */

typedef struct ScreenFade {
    bool out;
    u8 step;                            /* how much a frame, 4.4 */
} ScreenFade;
enum { FULL_BRIGHTNESS = 0xF0 };
extern ScreenFade field_fade;           /* $4A */
extern u8 fade_brightness;              /* $4C: the picture's brightness, 4.4 */

static inline bool field_fading(void) { return field_fade.out || field_fade.step != 0; }
static inline void field_fade_stop(void) { field_fade = (ScreenFade){ false, 0 }; }
void FieldFadeIn(void);                 /* a level a frame, from the first */
void FieldFadeOut(void);                /* a level a frame, from the brightest */
void FieldFadeAtSpeed(bool out, u8 step);
void FieldFadeFrame(void);

/* ---- the mosaic flash ---- */

extern u16 mosaic_left;                 /* $0796: what is left of the flash, 8.8. Speed: map_change.mosaic_speed */
extern u8 map_mosaic;                   /* the map's blocks now, in dots a side; 1 for none */
void FieldMosaicFlash(void);

/* ---- a colour added to the picture or taken away ---- */

/* The layers the colour mathematics is for, and what it does. */
typedef struct LayerMath { bool subtract, half; u8 layers; } LayerMath;     /* layers: SHOW_ bits */
extern LayerMath layer_math;            /* $4E: now */
extern LayerMath layer_math_kept;       /* $4F: the map's own, put aside while a tint is on */
extern u8 main_layers;                  /* $51: SHOW_ bits */
extern u8 sub_layers;                   /* $52: now */
extern u8 sub_layers_kept;              /* $53: the map's own */

enum { TINT_RED = 0x20, TINT_GREEN = 0x40, TINT_BLUE = 0x80 };  /* as in the scripts */
typedef struct ScreenTint {
    u8 parts;                           /* $54 top bits: TINT_ */
    u8 most;                            /* $54 low bits: the strength to reach, 0 to 31 */
    u8 strength;                        /* $4D: now, in eighths; 0 for none */
    u8 step;                            /* $4B low bits: eighths a frame */
    bool growing;                       /* $4B top bit */
} ScreenTint;
extern ScreenTint screen_tint;
static inline bool screen_tint_runs(void) { return screen_tint.growing || screen_tint.step != 0; }

/* `order` is the script's byte: TINT_ parts, speed in bits 3 and 4, strength in bits 0 to 2. */
void FieldColourAddFade(u8 order);
void FieldColourTakeFade(u8 order);
void FieldTintStart(u8 order);
void FieldColourFadeFrame(void);
void FieldTintLoadMapSetting(void);

/* ---- the palettes ---- */

/* field_colours (field_map.h) has the colours to be shown, field_colours_kept (field_events.h) as they should be; in
   both the objects' are the second half. */
enum { FIRST_OBJECT_COLOUR = 128 };

typedef struct ColourParts { u8 red, green, blue; } ColourParts;    /* 0 to 31 each */

/* One step of a change to the backgrounds' or the sprites' 128 colours, from `first` up to but not `end`. The range
   goes round at 128, so 0 and 0 is all of them. */
void FieldBgColorsStepUpToLimit(u8 first, u8 end, ColourParts limit);
void FieldBgColorsStepDownToLimit(u8 first, u8 end, ColourParts limit);
void FieldBgColorsStepUpToLoaded(u8 first, u8 end);
void FieldBgColorsStepDownToLoaded(u8 first, u8 end);
void FieldBgColorsWhite(u8 first, u8 end);
void FieldBgColorsSubtract(u8 first, u8 end, ColourParts amounts);  /* takes four more of each part than it is told */
void FieldBgColorsRestore(void);
void FieldSpriteColorsStepUpToLimit(u8 first, u8 end, ColourParts limit);
void FieldSpriteColorsStepDownToLimit(u8 first, u8 end, ColourParts limit);
void FieldSpriteColorsStepUpToLoaded(u8 first, u8 end);
void FieldSpriteColorsStepDownToLoaded(u8 first, u8 end);
void FieldSpriteColorsWhite(u8 first, u8 end);
void FieldSpriteColorsSubtract(u8 first, u8 end, ColourParts amounts);
void FieldSpriteColorsRestore(void);

/* ---- the earthquake ---- */

typedef struct Shake {
    u8 strength;                        /* $074A bits 0 and 1: 0 for none */
    u8 length;                          /* bits 2 and 3: 0 for one jolt, else it goes on */
    bool shakes_layer[3], shakes_objects;   /* bits 4 to 7 */
    u8 offset;                          /* $074B: dots */
    u8 layer[3];                        /* $074C: dots each layer is moved now; the objects' is shake_objects */
} Shake;
extern Shake field_shake;
void FieldShakeSet(u8 order);           /* the script's byte: strength, length and what shakes, as above */
void FieldShakeFrame(void);

/* ---- the dialogue window, and how the screen is divided ----
 *
 * The original showed the map on 208 lines, under 7 black ones and over 9; here it goes on over them and as far as the
 * picture and the map do (field_view.c). Over those 208 lie, in bands of 8 lines: the dialogue window or
 * its text alone, the band with a map's name, and on some scenes a strip under the picture where only text is seen.
 *
 * What a line shows is worked out anew each frame from dialog_window_state, dialog_text_only (field_events.h),
 * dialog_window_first_row (field_map.h: the map's bands are 1 to 26) and what is here. So nothing is kept of the lines
 * that a window covers, and nothing is put back when it goes.
 */
enum { MAP_FIRST_LINE = 7, MAP_LINES = 208, BAND_LINES = 8, MAP_BANDS = MAP_LINES / BAND_LINES };
enum { SHORT_MAP_LINES = 144 };         /* of the map's lines, those of a picture that ends early */

enum { WINDOW_STEPS = 5, WINDOW_BANDS = 9 };
typedef struct MessageWindow {          /* $BB: the list of chapters has a step more for every line more */
    u8 step;                            /* it shows 2 step - 1 of its 9 bands, about the middle one */
    u8 drawn_step;                      /* the size its inside is drawn for: opening squeezes it, shutting cuts it */
    u8 first_row;                       /* the band its 9 begin at, and its kind, as they were when it opened */
    bool text_only;
} MessageWindow;
extern MessageWindow message_window;
int field_window_steps(void);           /* that the window has when it is open */
/* The map's line at which the window's drawing begins when it is so many steps open. */
int field_window_begins(int step);

/* The band with the map's name is on the screen. MapNameOpenWindow sets it and MapNameCloseWindow clears it: that is
   all they do to the screen. */
extern bool map_title_shown;

void FieldWindowOpenClose(void);        /* a step a frame */
void FieldWindowLoad(void);             /* art, colours, frame and cells of the window, when a map opens */
void FieldLoadWindowGraphics(void);

/* What a line of the picture shows. */
typedef enum { PART_BLACK, PART_MAP, PART_WINDOW, PART_TEXT_ONLY, PART_TITLE, PART_TEXT_BELOW } ScreenPart;
typedef struct LinePart {
    ScreenPart part;
    s16 line;                           /* line inside the part, 0 its first; the map's from 0 to 207, and beyond */
} LinePart;
LinePart field_line_part(int line);
/* The same at the sides of a wide picture, past the window or the text: the map goes on there. */
LinePart field_line_part_beside(int line);
int field_text_line_at(int line);       /* which of the dialogue's lines of text is there; -1: none */

void FieldScreenTablesInit(void);       /* the whole screen is the map's again */
void FieldScreenSplitForText(void);     /* FLAG_TEXT_BELOW */
bool field_text_below(void);            /* the split is on */
void FieldScrollUpdate(void);           /* the layers' scroll, line by line */
void FieldLayerLines(void);             /* layers shown and mosaic, line by line */
void FieldColourLines(void);            /* fixed colour and mathematics, line by line */
void FieldShapeShowCopy(void);          /* the light's edges, line by line */

/* ---- light ---- */

typedef struct Lamp {
    bool on;                            /* $077B bit 7 */
    u8 half_radius;                     /* its low bits: half the radius to reach */
    u8 radius;                          /* $077C: now; stays when the lamp goes off */
} Lamp;
extern Lamp field_lamp;

/* The light's first and last column on each line of the map, 0 the original's first, from LINES_FIRST to LINES_LAST,
   and on the game's own screen (field_slide), which it may leave on any side; first past last for none. The main
   program draws it, the frame work shows it. */
typedef struct LightEdge { s16 left, right; } LightEdge;
extern LightEdge *const light_edges;

void field_lights_forget(void);         /* at power on */
void FieldLightClear(void);             /* no light on any line */
void FieldShapeSetsInit(void);          /* light over all of the map */
void FieldLightWindows(void);           /* which layers the light cuts */
void FieldLampFrame(void);
void FieldBeamFrame(void);
void FieldSearchlightFrame(void);

/* ---- the first timer on the screen ---- */

void FieldTimerDraw(void);
void FieldTimerLoadDigits(void);

#endif
