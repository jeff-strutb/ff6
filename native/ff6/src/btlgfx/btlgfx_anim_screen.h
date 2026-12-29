/*
 * btlgfx_anim_screen.h: what animations do to lines, colours and the screen,
 * and the lines of the battle's picture: every layer's scroll, the windows'
 * edges and the colour laid over it, row by row; waves, the round and the
 * three-cornered window, ranges of colours made lighter or darker; angles,
 * sines and distances for whatever flies.
 *
 * battle_colours, layer_1_lines, layer_3_lines, scroll_choice, window_lines,
 * line_blend and battle_plane are defined by this part and declared in
 * btlgfx.h.
 */
#ifndef FF6_BTLGFX_ANIM_SCREEN_H
#define FF6_BTLGFX_ANIM_SCREEN_H

#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "data/btlgfx_anim_screen_tables.h"

/* ==== setting up, and the frame (hdma_channels.c, scroll_tables.c) ==== */

void BattleGfxAnimScreenStart(void);    /* all of this part's state as at a battle's start */
void BattleGfxMakeWaveTables(void);     /* the waves of ripples; once, before the first frame */

/* All that changes from line to line, into `picture`: layers, scrolls, windows, blend, modes; battle_plane too. It
   works out the frame's scrolls first (BattleGfxUpdateScrollTables), so that they show in the same frame. */
void BattleGfxShowLines(void);
void BattleGfxUpdateScrollTables(void);
void BattleGfxPickBackgroundScroll(void);       /* layer 2's row of scroll_patterns, by battle_background_shown */
void BattleGfxFillScrollDown(void);     /* layer 1's picture rows at rest: scroll -1 down */

/* Off while the scene at the battle's start opens the picture: then the picture's rows have no windows but the edges
   of the screen, and in place of line_blend they are darkened as picture_opening says (enemies). party puts it on
   when that scene is over, and so do animations in it that need their own lines. */
extern bool line_effects_on;            /* $7B96 */

extern bool background_wave_on;         /* $6283: the background ripples and does not shake (enemies sets it) */
extern LineScroll layer_1_line_shifts[64];      /* $63B0: added to the layer's scroll on its first 32 or 64 lines, while
                                                   scroll_choice[0] is SCROLL_1_32_LINES or SCROLL_1_64_LINES */
extern LineScroll layer_2_line_shifts[32];      /* $6330: the same for the background */

/* Layer 1 shows the background once more in its picture rows, for ripples over it. Whoever has a new picture for the
   layer takes it back. */
extern bool layer_1_shows_ground;       /* $8971 */
extern bool layer_1_shakes_along;       /* $62A9: then it shakes as the background does and has no place of its own */

extern bool plane_mirrored;             /* mode 7's picture is mirrored */
extern u8 plane_spin_scale;             /* $E9F0: of the spinning picture: 255 to begin with (effects sets it) */

extern bool member_arrow_hidden;        /* $62BE: no arrow over the member at the menu (targets draws it) */

/* ==== the picture round the original's (wide_layers.c) ==== */

void wide_layers_start(void);           /* at a battle's start */
void wide_layers_stand(void);           /* where the battle and its windows are in a tall picture, once a frame */
int wide_ground_under(int line);        /* the line of the background that is seen on a line of the screen */
void wide_layers_make(void);            /* the three layers' maps for this frame, in place of the battle's own */
/* In which row of them a line of the picture finds its layer, and its scroll across there. */
int wide_layer_part(unsigned layer, s32 *scroll_x);
bool wide_layer_fills_screen(unsigned layer);   /* an animation that does; not the background */
/* A background's rows: where it goes on below its last one, the row that is seen there; and the line of the original's
   picture by whose scroll a line goes that shows one of those. */
enum { GROUND_ROWS = 152 };
int wide_ground_row(u8 background, int row);
int wide_ground_line(int line);
/* The row of layer 2's map in this frame that has a row of the background, of any number, or of the next one. In a tall
   picture what is above the first and below the last is made for it (laid_ground.c). */
int wide_ground_map_row(bool next, int row);
/* Whether a layer shows nothing in a row of its map, from the scroll on across the picture; the row in dots. */
bool wide_layer_row_blank(unsigned layer, s32 scroll_x, int row, int tile_dots);
int wide_empty_part(void);              /* of the two layers for animations */

/* ==== the background in a tall picture (laid_ground.c) ==== */

/* What is above a background's first row: nothing of its own, more clouds, the dark, or its rays the other way up. */
typedef enum GroundAbove { ABOVE_NOTHING, ABOVE_CLOUDS, ABOVE_DARK, ABOVE_RAYS } GroundAbove;
GroundAbove ground_above(u8 background);
/* The battle stands at a place that is drawn at the background's foot, so that it must be at the picture's too. */
bool ground_place_at_foot(u8 background);
/* The row from which on a background goes with the figures, while what is above it stays at the picture's head. 0: it
   is all of one piece. */
int ground_parts_at(u8 background);

enum { LAID_ROWS = 128, CLOUD_ROWS = 28, LAID_TOP_ROWS = 4 };
typedef struct LaidGround {
    Cell below[LAID_ROWS][32];          /* from GROUND_ROWS on */
    Cell between[LAID_ROWS][32];        /* between its two parts, where it has them */
    Cell above[CLOUD_ROWS][32];         /* over and over, the last right above the first row: clouds or the dark */
    Cell top[LAID_TOP_ROWS][32];        /* ABOVE_DARK: in place of the background's first ones */
} LaidGround;
/* Makes it for a background, `rows` of those below; `next`: for one that comes in beside the present one. */
void ground_lay(u8 number, bool next, unsigned rows, LaidGround *to);
/* ABOVE_CLOUDS: the 32 cells beside a row of the background's, of any number, from the right end on. The later ones
   are those before its left end. */
void ground_beside_ship(u8 number, bool next, int row, Cell *beside);
/* ground_sides.c: what a background that would show something twice has beside it instead, by cells from its edge */
enum { GROUND_SIDE_CELLS = 16 };
bool ground_side_cell(u8 number, bool next, bool right, int row, unsigned past, Cell *cell);
/* ground_pieces.c: the scenery that is composed for nearly all of them, down to the foot of a wide picture. Its tiles
   are made once for each background that is seen. */
enum { COMPOSED_ROWS = SCREEN_LINES / 8 };
bool ground_is_composed(u8 number);
void ground_pieces_start(void);         /* at a battle's start, when all its tiles are empty */
void ground_pieces_put(u8 number, bool next);
bool ground_composed_cell(u8 number, bool next, bool right, int row, unsigned past, Cell *cell);
/* The stages of the last battle: below each is the stage before, as the tower has them. The rows of that between the
   sides, from GROUND_ROWS on; and its colours, put among the three palettes of a background that is loaded. */
enum { GROUND_FOOT_ROWS = COMPOSED_ROWS - GROUND_ROWS / 8 };
bool ground_has_foot(u8 number);
const Cell *ground_foot(bool next, int row);
void ground_carry_colours(u8 number, u16 colours[]);

/* ==== animations that the screen's edge cut off (cut_pictures.c) ==== */

/* Beside a picture in large tiles, `blank` where it shows nothing: what goes on past its right edge, or its left one,
   from the edge outward. Cells of `to` that nothing goes on into stay as they are. */
enum { CUT_PICTURE_COLUMNS = 16, CUT_PICTURE_ROWS = 16, CUT_SIDE_CELLS = 8 };
void cut_picture_goes_on(TileSet *tiles, const Cell cells[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS],
                         const bool blank[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS], bool right,
                         Cell to[CUT_PICTURE_ROWS][CUT_SIDE_CELLS]);
/* Whether one that fills the screen can stand beside itself: its last column goes on in its first one. */
bool picture_goes_round(TileSet *tiles, const Cell cells[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS],
                        const bool blank[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS]);

/* ==== chance ==== */

extern u8 display_random_next;          /* $72: place in random_table for BattleGfxRandom (party) */

/* ==== colours ==== */

/* How much of red, green and blue is added to a range of colours, or taken from it: 0 to 31 each. */
typedef struct ColourAmounts { u8 red, green, blue; } ColourAmounts;
static inline ColourAmounts same_amounts(u8 amount) { return (ColourAmounts){ amount, amount, amount }; }

/* The amounts that animations step for each group of palettes. */
typedef enum {
    AMOUNTS_LAYER_3, AMOUNTS_BACKGROUND, AMOUNTS_LAYER_1, AMOUNTS_SPRITES, AMOUNTS_ENEMIES, AMOUNTS_PARTY, AMOUNT_GROUPS
} AmountGroup;
extern ColourAmounts colour_amounts[AMOUNT_GROUPS];     /* $88BF */

u16 BattleGfxAddColour(u16 colour, ColourAmounts more);         /* no part above 31 */
u16 BattleGfxSubtractColour(u16 colour, ColourAmounts less);    /* none below 0 */

/* `count` of battle_colours from `first` on, made anew from battle_colours_kept. */
void BattleGfxAnimLightenColours(u16 first, u16 count, ColourAmounts more);
void BattleGfxAnimDarkenColours(u16 first, u16 count, ColourAmounts less);
void BattleGfxAnimDarkenBackground(ColourAmounts less);
void BattleGfxAnimStepColourAmounts(ColourAmounts *amounts);    /* by the change at anim_script[0] */

/* The first of the two sets of enemy_palette_colours that belong to the enemy's picture drawn last. */
extern u16 picture_colours;             /* $6169 (enemies sets it) */

/* The waves of coloured light: where they start, one further each frame, and how much of their strength is taken off.
   The upper three bits of that also pick the first colour. */
extern u8 colour_wave_at, colour_wave_darkness;         /* $62AD, $62AE */

/* ==== when an animation begins ==== */

void BattleGfxAnimWavesStop(void);      /* the layers' waves at rest, and no row of colours waiting for its turn */

/* ==== ways, angles and sines ==== */

/* From one place to another. The angle is 256 to a turn. */
typedef struct MeasuredLine {
    u8 angle;                           /* $85: the way from the first place to the second */
    u16 length;                         /* $86 */
    u8 across;                          /* $88: how far apart they are across */
} MeasuredLine;
MeasuredLine BattleGfxMeasureLine(u8 x, u8 y, u8 to_x, u8 to_y);

typedef struct LineWay {
    s8 way_x, way_y;                    /* 1, 0 or -1 */
    u8 length_x, length_y;
} LineWay;
LineWay BattleGfxMeasureWay(u8 start_x, u8 start_y, u8 end_x, u8 end_y);

/* A place some steps on along the slot's line, or back. slot->line.remainder goes on with it. */
void BattleGfxAnimLineAhead(AnimSlot *slot, u8 steps, s16 *x, s16 *y);
void BattleGfxAnimLineBack(AnimSlot *slot, u8 steps, s16 *x, s16 *y);

/* The sine of an angle, 256 to a turn; the cosine is that of the angle and 0x40. */
s16 BattleGfxSineTimes(u8 angle, u8 size);      /* `size` at the most */
s8 BattleGfxSineTimesByte(u8 angle, u8 size);   /* half of `size` at the most */

/* The swirl in which a slot's picture and the lines of layer 1 turn together: angles and sizes of its two swings. The
   way across goes by the first angle and the way down by the second. anim_slots starts it. */
typedef struct Swirl {
    u8 angle_x, angle_y;                /* $5F7D, $5F6D */
    u8 size_x, size_y;                  /* $5F9D, $5F8D */
    u8 wave_phase;                      /* $5FA1: how far the lines' wave has run on */
} Swirl;
extern Swirl swirl;
void BattleGfxClearSwings(void);        /* at rest */
void BattleGfxMakeWaveInPairs(u8 height);       /* the lines' wave for it: one turn over 64 lines */
void BattleGfxAnimClearLayerAWave(void);        /* layer 1's lines straight again */

/* ==== the effect's window ==== */

/* The round window: effect_window_shape (effects) is its form. Its measures grow no further than their limits. */
typedef struct RoundWindow {
    u8 size, size_limit;                /* $9613, $9616 */
    u8 middle_x, middle_x_limit;        /* $9614, $9617 */
    u8 middle_y, middle_y_limit;        /* $9615, $9618 */
    u8 sway;                            /* $9619: how far its lines sway */
    u8 angle;                           /* $961A: of the swaying, the waves and the breathing */
} RoundWindow;
extern RoundWindow round_window;

/* Both work their shape out and put it into window_lines_clean, whence the next frame takes it. A round window of
   size 0 is shut, one of 128 stays as it is. */
void BattleGfxRoundWindow(void);        /* also BattleGfxRoundWindowFar and party's BattleGfxDrawRoundWindow */
void BattleGfxTriangleWindow(void);     /* triangle_corners about anim_mark_x and anim_mark_y (anim_slots) */

/* ==== commands of the main family ==== */

/* anim_colour_levels.c */
void BattleGfxAnimStepBackgroundLighter(void);
void BattleGfxAnimStepBackgroundDarker(void);
void BattleGfxAnimSetBackgroundLighter(void);
void BattleGfxAnimSetBackgroundDarker(void);
void BattleGfxAnimStepLayer1Lighter(void);
void BattleGfxAnimStepLayer1Darker(void);
void BattleGfxAnimSetLayer1Lighter(void);
void BattleGfxAnimSetLayer1Darker(void);
void BattleGfxAnimStepLayer3Lighter(void);
void BattleGfxAnimStepLayer3Darker(void);
void BattleGfxAnimSetLayer3Lighter(void);
void BattleGfxAnimSetLayer3Darker(void);
void BattleGfxAnimStepSpritesLighter(void);
void BattleGfxAnimStepSpritesDarker(void);
void BattleGfxAnimSetSpritesLighter(void);
void BattleGfxAnimSetSpritesDarker(void);
void BattleGfxAnimStepEnemiesLighter(void);
void BattleGfxAnimStepEnemiesDarker(void);
void BattleGfxAnimSetEnemiesLighter(void);
void BattleGfxAnimSetEnemiesDarker(void);
void BattleGfxAnimStepPartyLighter(void);
void BattleGfxAnimStepPartyDarker(void);
void BattleGfxAnimSetPartyLighter(void);
void BattleGfxAnimSetPartyDarker(void);

/* anim_colour_turning.c */
void BattleGfxAnimTurnColoursUp(void);
void BattleGfxAnimTurnColoursDown(void);

/* anim_layer_commands.c */
void BattleGfxAnimSetSlotLayer(void);
void BattleGfxAnimPickMapQuarter(void);
void BattleGfxAnimSwingOnWave(void);
void BattleGfxAnimSetBackgroundDrift(void);
void BattleGfxAnimSetColourArithmetic(void);
void BattleGfxAnimHoldDrawingOrder(void);
void BattleGfxAnimAnchorLayer(void);
void BattleGfxAnimLetGoOn(void);
void BattleGfxAnimSetMosaic(void);
void BattleGfxAnimKeepMaps(void);

/* anim_layer_waves.c */
void BattleGfxAnimRunWaves(void);
void BattleGfxAnimSetWaves(void);
void BattleGfxAnimChooseScrollTable(void);

/* anim_round_window.c */
void BattleGfxAnimMoveRoundWindow(void);
void BattleGfxAnimRoundWindowOnGoal(void);
void BattleGfxAnimRoundWindowOnMember(void);
void BattleGfxAnimRoundWindowOnStart(void);
void BattleGfxAnimDrawRoundWindow(void);
void BattleGfxAnimChangeRoundWindow(void);
void BattleGfxAnimSetRoundWindowAll(void);

/* anim_screen_settings.c */
void BattleGfxAnimPlaySound(void);

/* ==== commands behind 0x80 ==== */

/* anim_line_colour.c */
void BattleGfxAnimBlueFromEdges(void);
void BattleGfxAnimSetDarkness(void);
void BattleGfxAnimBlueWaves(void);
void BattleGfxAnimClearLineColours(void);
void BattleGfxAnimTwoColourWaves(void);
void BattleGfxAnimRainbowWaves(void);

/* anim_line_effects.c */
void BattleGfxAnimFallClear(void);
void BattleGfxAnimFallStart(void);
void BattleGfxAnimFallStep(void);
void BattleGfxAnimOpenShutter(void);

/* anim_line_scroll.c */
void BattleGfxAnimLevelLayerB(void);
void BattleGfxAnimStreamLayerA(void);
void BattleGfxAnimStreamLayerB(void);
void BattleGfxAnimSmearDown(void);
void BattleGfxAnimSmearUp(void);
void BattleGfxAnimClearScrollA(void);
void BattleGfxAnimClearScrollB(void);
void BattleGfxAnimSinkLayerA(void);
void BattleGfxAnimSinkLayerB(void);
void BattleGfxAnimBendLayerA(void);
void BattleGfxAnimBendLayerB(void);
void BattleGfxAnimRoundLayerB(void);

/* anim_palettes.c */
void BattleGfxAnimRestoreThreePalettes(void);
Flow BattleGfxAnimTakeLayerAPalette(void);      /* the only one here that waits */
void BattleGfxAnimLoadPictureColours(void);
void BattleGfxAnimLoadPictureColoursB(void);
void BattleGfxAnimRandomPalette(void);
void BattleGfxAnimRandomPaletteOften(void);
void BattleGfxAnimCopyThreePalettes(void);
void BattleGfxAnimLoadHalfPalette(void);
void BattleGfxAnimLoadLayerAPalette(void);
void BattleGfxAnimLoadLayerBPalette(void);
void BattleGfxAnimLoadSpritePalette(void);

/* anim_screen_settings.c */
void BattleGfxAnimAskHdma5(void);
void BattleGfxAnimForbidMenus(void);
void BattleGfxAnimBlankMaps(void);
void BattleGfxAnimMoveBattlerOnly(void);
void BattleGfxAnimDarken(void);
void BattleGfxAnimSmallTiles(void);
void BattleGfxAnimSpinPlane(void);
void BattleGfxAnimSetRoundWindow(void);
void BattleGfxAnimWindowLayers1And2(void);
void BattleGfxAnimWindowLayers3And4(void);
void BattleGfxAnimSetColourMath(void);
void BattleGfxAnimSetLayerMap(void);
void BattleGfxAnimSetPlaneEdges(void);
void BattleGfxAnimScalePlane(void);
void BattleGfxAnimSetMode(void);
void BattleGfxAnimSetLayersShown(void);
void BattleGfxAnimLayer3InFront(void);
void BattleGfxAnimHideCursors(void);
void BattleGfxAnimStopFigureTransfers(void);
void BattleGfxAnimHideParty(void);

/* ==== command behind 0xC7: anim_palette_loads.c ==== */

void BattleGfxScriptTurnedEnemyColours(void);

/* ==== shared by the files of this part ==== */

enum { PALETTES = 16 };
extern u8 colour_turn_frames[PALETTES]; /* $6085: frames until a row of colours of that palette takes its next step */

/* Eight waves of 32 lines, heights 0 to 14 in steps of two. */
enum { WAVES = 8, WAVE_LINES = 32, SWIRL_LINES = 64 };
extern s16 wave_tables[WAVES][WAVE_LINES];      /* $E7BF */
extern s16 swirl_wave[SWIRL_LINES];     /* $44F5 */

/* The effect's window as a shape, whose middle is between lines SHAPE_MIDDLE - 1 and SHAPE_MIDDLE. It reaches as far as
   the screen can from any middle. */
enum { SHAPE_LINES = 512, SHAPE_MIDDLE = 256, WINDOW_LEFTMOST = 8, WINDOW_RIGHTMOST = 247 };
extern LineEdges window_shape[SHAPE_LINES];     /* $961F */
static const LineEdges EDGES_SHUT = { PICTURE_RIGHT, PICTURE_LEFT };
static const LineEdges EDGES_OPEN = { WINDOW_LEFTMOST, WINDOW_RIGHTMOST };
void BattleGfxShutWindowLines(void);    /* the shape empty */
void BattleGfxPlaceWindowShape(void);   /* into window_lines_clean, its middle on line round_window.middle_y */
void window_shape_line(int line, int middle, int half);         /* a line so wide to both sides of a column */

/* Half widths of a circle, line by line from its middle outward; above and below are the same. */
typedef struct CircleLines {
    u16 count;
    u16 near;                           /* how many of them are nearer to the middle than an eighth of the circle */
    u8 half[SHAPE_MIDDLE];              /* $9E1F */
} CircleLines;

/* window_circle_waves.c */
typedef struct WindowWaves { u8 frame_turn, size, line_turn; } WindowWaves;     /* $961C to $961E; turns of 256 */
void BattleGfxBendWindowLines(const CircleLines *circle, WindowWaves waves);

#endif
