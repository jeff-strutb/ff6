/*
 * field_map_tables.h: the maps of the field: what each is made of, its ways out, its chests, the objects on it, and
 * the art of its layers. Made by tools/convert/field_map.py.
 */
#ifndef FF6_FIELD_MAP_TABLES_H
#define FF6_FIELD_MAP_TABLES_H

#include "data/data.h"
#include "system/game.h"
#include "video/picture.h"

enum { MAPS = 510, MAP_LAYERS = 3 };

/* ---- the maps ---- */

typedef struct MapLayerSource {
    u16 layout;                         /* in map_layouts; 0 for an empty layer */
    u8 last_column, last_row;           /* the layer's size in tiles less one: 15, 31, 63 or 127; places go round */
    MapPlace start;                     /* layers 2 and 3: the tile they start from while the camera is at 0, 0 */
} MapLayerSource;

typedef struct MapProperties {
    MapLayerSource layers[MAP_LAYERS];
    MapPlace edges;                     /* the camera is held inside this width and height; 0, 0 for no edges */
    u8 title;                           /* in map_titles */
    u8 battle_background;
    u8 menu_limits;                     /* two bits for the main menu: what may be done in it here */
    u8 light_windows;                   /* 0 to 3: how the lamp, the beam and the searchlights light up the layers */
    u8 tile_properties;                 /* in map_tile_properties */
    u8 graphics[4];                     /* in map_graphics, for layers 1 and 2; each covers a part of the one before */
    u8 layer3_graphics;                 /* in layer3_graphics */
    u8 tile_sets[2];                    /* in map_tile_sets, for layers 1 and 2 */
    u8 overlay;                         /* in map_overlays */
    u8 movement;                        /* in layer_movements */
    u8 palette;                         /* in map_palettes */
    u8 palette_cycle;                   /* in palette_cycles from 1 on; 0 for none */
    u8 moving_tiles;                    /* in moving_tile_sets; its tiles are there even when nothing moves */
    u8 layer3_animation;                /* in layer3_animations from 1 on; 0 for none */
    u8 song;                            /* 0 for none of its own */
    u8 colour_math;                     /* number of the colour mathematics' setting */
    bool tiles_move;
    bool battles;                       /* there are battles by chance */
    bool layer3_front;                  /* layer 3 stands before everything else */
    bool layer_waves[MAP_LAYERS];       /* the layer sways line by line */
    bool searchlights;
    bool timer_digits;                  /* the digits of the event timer are loaded */
} MapProperties;
_Static_assert(sizeof(MapProperties) == 48, "MapProperties");
extern const MapProperties *map_property_records;   /* MAPS */

/* Each map's name as text of the dialogue (dialog_font), with the zero that ends it. */
enum { MAP_TITLES = 75 };
extern BlockSet map_titles;

/* Each map's own script when it is entered, an offset in event_script; NO_SCRIPT where the script is only an end. */
extern const u32 *map_entrance_scripts; /* MAPS */

/* How layers 2 and 3 move. */
typedef struct LayerMovement {
    s16 pan_x, pan_y;                   /* the speed it has of its own, 1/256 dots a frame */
    u8 share_x, share_y;                /* its share of layer 1's movement, in sixteenths */
} LayerMovement;
_Static_assert(sizeof(LayerMovement) == 6, "LayerMovement");
enum { LAYER_MOVEMENTS = 24 };
extern const LayerMovement (*layer_movements)[2];

/* ---- ways out ---- */

/* Where a way out leads. */
typedef struct MapDestination {
    u16 map;                            /* MAP_PARENT for the map the party came in from */
    u8 flags;                           /* ENTER_ bits, as in game.map_flags */
    MapPlace place;
} MapDestination;
_Static_assert(sizeof(MapDestination) == 6, "MapDestination");
enum { MAP_PARENT = 0x1FF };
enum {
    ENTER_NOTES_PARENT = 0x02,          /* the map left becomes the one that MAP_PARENT leads back to */
    ENTER_LOWER_LEVEL = 0x04,           /* the party arrives on the lower of two levels */
    ENTER_NAME_SHOWN = 0x08,
    ENTER_FACING = 0x30, ENTER_FACING_SHIFT = 4     /* 0 up, 1 right, 2 down, 3 left */
};

typedef struct TileExit { MapPlace at; MapDestination to; } TileExit;
_Static_assert(sizeof(TileExit) == 8, "TileExit");
/* Map n has the exits from tile_exit_starts[n] up to but not including tile_exit_starts[n + 1]. Those of the two world
   maps are the entrances there, and the only ones with ENTER_NOTES_PARENT. */
extern const u16 *tile_exit_starts;     /* MAPS + 1 */
extern const TileExit *tile_exits;

typedef struct LongExit {
    MapPlace at;
    u8 length;                          /* tiles past the first */
    bool down;                          /* else across */
    MapDestination to;
} LongExit;
_Static_assert(sizeof(LongExit) == 10, "LongExit");
extern const u16 *long_exit_starts;     /* MAPS + 1 */
extern const LongExit *long_exits;

/* ---- chests ---- */

typedef enum ChestKind { CHEST_EMPTY, CHEST_MONEY, CHEST_ITEM, CHEST_MONSTERS, CHEST_NEW_ITEM } ChestKind;
typedef struct Chest {
    MapPlace at;
    u16 flag;                           /* its bit in game.chests */
    u8 kind;                            /* ChestKind */
    u8 contents;                        /* hundreds of money, the item (a new one from FIRST_NEW_ITEM on), or the group
                                           of formations */
} Chest;
_Static_assert(sizeof(Chest) == 6, "Chest");
extern const u16 *chest_starts;         /* MAPS + 1 */
extern const Chest *chests;

/* The tiles that stand for an open chest and for open doors. */
typedef struct TilePatch { u8 width, height; u8 tiles[6]; } TilePatch;
_Static_assert(sizeof(TilePatch) == 8, "TilePatch");
typedef enum {
    PATCH_CHEST_OPEN, PATCH_DOOR_A_OPEN, PATCH_DOOR_B_OPEN, PATCH_DOOR_WIDE_OPEN, TILE_PATCHES
} TilePatchNumber;
extern const TilePatch *tile_patches;

/* ---- objects ---- */

/* How an object of the special kind, one sprite with pictures of its own, is drawn. */
typedef struct SpecialDrawing {
    u8 place;                           /* where its pictures go: tile pairs in the second half of the sprites' */
    bool mirrored;
    bool rides;                         /* on another of the map's objects, `carrier` */
    u8 carrier;                         /* 0 to 31, the map's first being 0 */
    u8 shift_x, shift_y;                /* dots from its own place, or from its carrier's */
} SpecialDrawing;

typedef struct MapObject {
    u32 event;                          /* what it starts, an offset in event_script; not for the special kind */
    u16 flag;                           /* the event flag that says whether it is there */
    MapPlace at;
    u8 picture_set;                     /* in object_picture_sets */
    u8 palette;                         /* 0 to 7 */
    u8 speed;                           /* 0 to 3 */
    u8 moved_by;                        /* 0 nothing, 1 its script, 2 the player, 3 chance */
    u8 facing;                          /* 0 up, 1 right, 2 down, 3 left */
    u8 sprite_group;                    /* 0 to 2: which of the sprites' groups it is drawn in */
    u8 vehicle;                         /* 0 to 3 */
    u8 fixed_layer;                     /* 0 to 3: its depth among the layers wherever it stands; 0 goes by the tile */
    u8 clock_picture;                   /* 0 none, else 1 to 7: it changes by the clock, and facing says how */
    bool rider_shown;                   /* of a vehicle */
    bool special;                       /* `drawing` is used, and event is not */
    bool on_layer2;                     /* it goes with layer 2 */
    bool keeps_or_large;                /* the special kind: 32 by 32 dots; others: does not turn to who speaks to it */
    SpecialDrawing drawing;
} MapObject;
_Static_assert(sizeof(MapObject) == 28, "MapObject");
enum { MAP_OBJECTS = 32 };              /* the most on one map */
extern const u16 *map_object_starts;    /* MAPS + 1 */
extern const MapObject *map_objects;

extern const u8 *object_shown_flags_new_game;   /* 128: the event flags from FLAG_OBJECTS on, a bit each */

/* ---- the layers ---- */

/* The kind of tile at each place of a layer, row by row; a row is as long as the layer is wide. Layout 0 is never used:
   it stands for an empty layer. A few layers are higher than their layouts; the rows past the end are empty, and never
   on the screen. */
enum { MAP_LAYOUTS = 410 };
extern BlockSet map_layouts;

/* What each kind of tile lets the party do; the bits are field_objects.h's. */
typedef struct TileProperties { u8 floors[256], exits[256]; } TileProperties;
_Static_assert(sizeof(TileProperties) == 512, "TileProperties");
enum { TILE_PROPERTY_SETS = 49 };
extern const TileProperties *map_tile_properties;

/* The tiles of layers 1 and 2, in sets of 256. */
enum { MAP_GRAPHICS = 100, GRAPHICS_TILES = 256 };
extern const Tile (*map_graphics)[GRAPHICS_TILES];

/* A tile of layers 1 and 2 is four cells: upper left, upper right, lower left, lower right. */
enum { CORNERS = 4 };
typedef struct MapTileSet { Cell tiles[256][CORNERS]; } MapTileSet;
_Static_assert(sizeof(MapTileSet) == 6144, "MapTileSet");
enum { MAP_TILE_SETS = 89 };
extern const MapTileSet *map_tile_sets;

/* Tile n of layer 3 is the four tiles from 4 n on, in one palette. */
enum { LAYER3_TILES = 256, LAYER3_KINDS = 64 };
typedef struct Layer3Graphics { u8 palettes[LAYER3_KINDS]; Tile tiles[LAYER3_TILES]; } Layer3Graphics;
_Static_assert(sizeof(Layer3Graphics) == 16448, "Layer3Graphics");
enum { LAYER3_GRAPHICS = 18 };
extern const Layer3Graphics *layer3_graphics;

enum { MAP_PALETTES = 55, MAP_COLOURS = 128 };
extern const u16 (*map_palettes)[MAP_COLOURS];

/* ---- tiles that move ---- */

enum { MOVING_GROUPS = 8, MOVING_PICTURES = 4, GROUP_TILES = 4 };
typedef struct MovingGroupSource {
    s16 speed;                          /* added to the group's clock each time */
    u16 pictures[MOVING_PICTURES];      /* in moving_tile_pictures */
} MovingGroupSource;
/* Eight groups of four tiles that move, and eight behind them that stand still. Set 18 has no still ones, and their
   picture is empty. */
typedef struct MovingTileSet {
    MovingGroupSource moving[MOVING_GROUPS];
    u16 still[MOVING_GROUPS];
} MovingTileSet;
_Static_assert(sizeof(MovingTileSet) == 96, "MovingTileSet");
enum { MOVING_TILE_SETS = 20 };
extern const MovingTileSet *moving_tile_sets;
extern const Tile (*moving_tile_pictures)[GROUP_TILES];

enum { LAYER3_PHASES = 8 };
typedef struct Layer3Animation {
    u16 speed;
    u16 tiles;                          /* in each phase; they lie at the start of the layer's own */
    u16 phases[LAYER3_PHASES];          /* first tile of each phase in the animation's pictures */
} Layer3Animation;
_Static_assert(sizeof(Layer3Animation) == 20, "Layer3Animation");
enum { LAYER3_ANIMATIONS = 6 };
extern const Layer3Animation *layer3_animations;
extern const Tile (*layer3_animation_tiles)[LAYER3_TILES];

/* ---- colours that move ---- */

typedef enum PaletteCycleKind {
    CYCLE_COUNTS,                       /* changes nothing */
    CYCLE_ROTATES, CYCLE_SHOWS_FRAMES, CYCLE_GLOWS,
    CYCLE_NONE
} PaletteCycleKind;
typedef struct PaletteCycle {
    u8 kind;                            /* PaletteCycleKind */
    u8 steps;
    u8 step_frames;
    u8 first, count;                    /* the colours it moves */
    u8 frames_from;                     /* CYCLE_SHOWS_FRAMES: its first step's colours in palette_cycle_colours */
} PaletteCycle;
_Static_assert(sizeof(PaletteCycle) == 6, "PaletteCycle");
enum { PALETTE_CYCLES = 10, CYCLES_AT_ONCE = 2, CYCLE_COLOURS = 256, COLOURS_TO_A_STEP = 16 };
extern const PaletteCycle (*palette_cycles)[CYCLES_AT_ONCE];
extern const u16 *palette_cycle_colours;        /* the colours of the next step lie COLOURS_TO_A_STEP further on */
enum { GLOW_STEPS = 18 };
extern const u8 *palette_glow_shares;           /* the share of its light a colour keeps at each step, in 256ths */

/* ---- overlays: pieces of the map drawn once more, as sprites that cover the leader ---- */

/* What covers somebody on one kind of map tile: the first of the sprite's four tiles, OVERLAY_NONE for nothing. */
typedef struct OverlayTile { u8 tile; bool hflip, vflip; } OverlayTile;
enum { OVERLAY_NONE = 0, OVERLAY_PICTURES = 16 };
typedef struct MapOverlay {
    u8 pictures[OVERLAY_PICTURES];      /* the pictures the map uses, in overlay_pictures */
    OverlayTile tiles[256];             /* by the kind of map tile */
} MapOverlay;
_Static_assert(sizeof(MapOverlay) == 784, "MapOverlay");
enum { MAP_OVERLAYS = 44 };
extern const MapOverlay *map_overlays;
extern const Tile (*overlay_pictures)[CORNERS]; /* 256, in one colour */

/* A sprite of the leader's overlay: its place from the leader's, and which of the tiles round him it covers with. Both
   lists go by the leader's Direction (field_objects.h). */
typedef struct OverlayPiece { s8 across, down; u8 tile; } OverlayPiece;
_Static_assert(sizeof(OverlayPiece) == 3, "OverlayPiece");
enum { STAIR_WAYS = 5, MOVE_WAYS = 5 };
extern const OverlayPiece (*overlay_stair_pieces)[3];   /* standing on stairs, then the four slanting ways */
extern const OverlayPiece (*overlay_move_pieces)[2];    /* 1 to 4: the four straight ways */

#endif
