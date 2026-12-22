/* field_frame_tables.h: tables of the field's main loop and screen. Made by tools/convert/field_frame.py. */
#ifndef FF6_FIELD_FRAME_TABLES_H
#define FF6_FIELD_FRAME_TABLES_H

#include "system/types.h"
#include "video/picture.h"

/* The first map after power on. */
typedef struct FirstMap {
    u16 map;
    u8 flags;                           /* as game.map_flags */
    u8 x, y;                            /* the party's tile */
} FirstMap;
_Static_assert(sizeof(FirstMap) == 6, "FirstMap as the converter packs it");
extern const FirstMap *first_map;

/* ---- random battles ---- */

enum { FORMATIONS_A_GROUP = 4, WORLD_GROUND_KINDS = 8, WORLD_SQUARES = 8, GROUND_CLASSES = 4, ENCOUNTER_RATES = 4 };
enum { ANY_FORMATION_MET = 0xFF };      /* a group: any formation the party has met before */
enum { RATE_SAFE = 3 };                 /* a square's rate on the world map: no battles */

extern const u16 (*encounter_groups)[FORMATIONS_A_GROUP];       /* 256: met 5, 5, 5 and 1 times in 16 */

typedef struct WorldGround {
    u8 backgrounds[2];                  /* of a battle on it, for each world */
    u8 rate_class;                      /* which of a square's rates counts on it */
    u8 group_class;                     /* and which of its groups */
} WorldGround;
_Static_assert(sizeof(WorldGround) == 4, "WorldGround as the converter packs it");
extern const WorldGround *world_grounds;        /* WORLD_GROUND_KINDS */

typedef struct EncounterSquare {
    u8 groups[GROUND_CLASSES];
    u8 rates[GROUND_CLASSES];           /* 0 to 3 */
} EncounterSquare;
_Static_assert(sizeof(EncounterSquare) == 8, "EncounterSquare as the converter packs it");
/* [world][down][across]: squares of 32 by 32 tiles */
extern const EncounterSquare (*world_encounter_squares)[WORLD_SQUARES][WORLD_SQUARES];

typedef struct MapEncounter { u8 group, rate; } MapEncounter;
_Static_assert(sizeof(MapEncounter) == 2, "MapEncounter as the converter packs it");
extern const MapEncounter *map_encounters;      /* 512 maps */

/* Danger a step adds: [what the party wears against battles, 0 to 3][rate]. */
extern const u16 (*world_encounter_rates)[ENCOUNTER_RATES];
extern const u16 (*map_encounter_rates)[ENCOUNTER_RATES];

/* ---- a new game ---- */

extern const u8 *starting_rages;                /* 32: a bit for each */
extern const u8 *starting_lores;                /* 3: a bit for each */
extern const u8 (*starting_technique_names)[6]; /* 8 */
extern const u16 *starting_window_colours;      /* 7 */

/* ---- effects on the screen ---- */

typedef struct LightWindows { u8 use[6]; } LightWindows;        /* as picture.window_use */
_Static_assert(sizeof(LightWindows) == 6, "LightWindows as the converter packs it");
extern const LightWindows *light_windows;       /* 4, by MapProperties.light_windows */

typedef struct MapScreens {
    u8 math_layers;                     /* SHOW_ bits, as main and sub */
    bool math_subtract, math_half;
    u8 main, sub;
} MapScreens;
_Static_assert(sizeof(MapScreens) == 5, "MapScreens as the converter packs it");
extern const MapScreens *map_screens;           /* 21, by MapProperties.colour_math */

enum { MOSAIC_FLASH_STEPS = 30 };
extern const u8 *mosaic_flash;                  /* the blocks' size in dots, up and down again */
extern const u8 *shake_masks;                   /* 4: bits a random number keeps, by strength or length */
extern const u8 *tint_speeds;                   /* 4: eighths of a strength a frame */

enum { WAVE_PHASES = 16, LAYER3_WAVE_PHASES = 8 };
extern const s16 *wave_sway;                    /* 32: dots down, read from the phase on for 16 lines */
extern const s16 *layer3_wave_sway;             /* 16: read from the phase on for 8 lines */

extern const s8 *sine_table;                    /* 256 to a turn, 127 the largest */

/* ---- the dialogue window ---- */

enum { WINDOW_DESIGNS = 8, WINDOW_ART_TILES = 28, WINDOW_ART_COLUMNS = 32, WINDOW_ART_ROWS = 9, WINDOW_LINES = 72 };

extern const Tile (*window_graphics)[WINDOW_ART_TILES];         /* WINDOW_DESIGNS */
extern const Cell (*window_frame_cells)[WINDOW_ART_COLUMNS];    /* WINDOW_ART_ROWS, for field_map_tiles */
enum { DIALOG_LINE_CELLS = 64, DIALOG_NO_TILE = 0xFF };
extern const u8 *dialog_line_cells;     /* for the cells of a line of text, two rows of 32: which of its 64 tiles */

/* [step - 1][line]: the window of 1, 3, 5, 7 and 9 bands; lines past its end are 0. */
extern const u8 (*window_shades)[WINDOW_LINES];                 /* grey added in the upper half, taken in the lower */
extern const s8 (*window_squeeze)[WINDOW_LINES];                /* scroll down of the frame */
extern const s8 *window_text_scroll;            /* WINDOW_LINES: scroll down of the text in the full window */
enum { TITLE_LINES = 32 };
extern const s8 *title_text_scroll;             /* TITLE_LINES: the same for a map's name */
extern const u8 *soft_edge_shades;              /* 16: grey taken at the edge of a cut off picture, strong to weak */

/* ---- the timer ---- */

enum { TIMER_COLON = 10, TIMER_ART_TILES = 11 };
extern const Tile *timer_digits;                /* the digits, then the colon */

#endif
