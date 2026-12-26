/*
 * field_map.h: the map the party walks on: opening it, its layers and how they
 * scroll and are drawn, its ways out, chests and doors, its name, and what moves
 * in it by itself: tiles, colours, and the pieces that cover the leader.
 *
 * A page of a layer holds the whole layer, of which a wide or a tall picture shows more than the original's 16 tiles
 * each way. As the layer scrolls, the row or the column that came in on the original's screen is built anew by the main
 * program and put into the shown map by the frame work after it: so tiles that changed out of sight are seen then. A
 * layer that an event changed is redrawn whole on its other page, and then the pages change places. That takes a few
 * frames, which scripts wait for.
 */
#ifndef FF6_FIELD_MAP_H
#define FF6_FIELD_MAP_H

#include "data/field_map_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"
#include "system/flow.h"
#include "system/game.h"
#include "video/picture.h"

/* ==== the open map ==== */

extern MapProperties map_properties;    /* $0520: its record. For a layer's size: map_last_column, map_last_row */
extern u16 map_number;                  /* $82 */
extern bool map_wanted;                 /* $84: the main loop opens game.map once the screen is dark */
extern bool arrival_step_pending;       /* $85: until the first step on a new map; no way out is taken meanwhile */
extern MapPlace leader_tile;            /* $AF, $B0: the tile the leader stands on */
extern u8 object_frame_count;           /* $47: its low two bits pick which objects move. EventFrame counts it */
extern u8 map_object_count;             /* $078F: how many objects the map brought */
extern u8 map_battle_count;             /* $078B: battles by chance since the map was opened */
extern u16 map_step_count;              /* $078C: steps since then */
extern bool tile_event_started;         /* $078E: a step on a tile has started a script */
extern u8 treasure_battle_group;        /* $0789: the formations of the chest that held monsters */

/* How the party arrives. */
extern Facing arrival_facing;           /* $0743 */
extern bool arrival_facing_kept;        /* $0743 bit 7: the leader goes on facing the way he does */
extern u8 arrival_level;                /* $0744: FLOOR_UPPER or FLOOR_LOWER */

/* The map's name, at the top of the screen. */
extern bool map_name_wanted;            /* $0745: to be shown, or on the screen */
extern u8 map_name_clock;               /* $0567: frames until it goes */
extern u8 dialog_window_first_row;      /* $BC: first row of eight lines that the dialogue's window covers, 1 or 18 */

/* ==== the layers ==== */

/* The kind of tile at each place, by layer (LAYER_1 to LAYER_3), row and column; places go round at the layer's size.
   In layer 3 a kind is six bits, and the two above mirror it. */
enum { LAYOUT_ROWS = 64, LAYOUT_COLUMNS = 256 };
enum { LAYER3_KIND = 0x3F, LAYER3_HFLIP = 0x40, LAYER3_VFLIP = 0x80 };
extern u8 layer_layouts[MAP_LAYERS][LAYOUT_ROWS][LAYOUT_COLUMNS];   /* $7F0000 */

/* Where a redrawing of a layer has got to: four steps, one a frame at the most. The event script takes a layer for
   settled only at REDRAW_DONE, the player's steps at REDRAW_HELD as well. */
typedef enum {
    REDRAW_DONE,
    REDRAW_STEP_4, REDRAW_STEP_3,       /* in the frame work, one layer after the other */
    REDRAW_STEP_2, REDRAW_STEP_1,       /* in the main program */
    REDRAW_HELD                         /* tiles have been changed; an event command starts the redrawing */
} RedrawStage;

/* A row or a column of cells that comes in at the edge of the screen. */
typedef enum { STRIP_NONE, STRIP_WANTED, STRIP_BUILT } StripState;

typedef struct MapLayer {
    s32 x, y;                           /* $5B: where the screen's corner is on it, in 1/256 dots */
    MapPlace middle;                    /* $0541: the tile in the middle of the screen; goes round at 256 */
    u8 last_column, last_row;           /* $88: layers 2 and 3; read them with map_last_column and map_last_row */
    u8 share_x, share_y;                /* $0553: layers 2 and 3: the share of layer 1's movement, in sixteenths */
    u8 page;                            /* $058B, $058C: which of map_layer_maps[layer] is shown, 0 or 1.
                                           MapSendRedrawnLayers draws the other and turns to it */
    RedrawStage redraw;                 /* $055A */
    StripState row, column;             /* $0585, $0586 */
} MapLayer;
/* By LAYER_1 to LAYER_3. Their speeds are scroll_speed and pan_speed (field_objects.h). */
extern MapLayer map_layers[MAP_LAYERS];

/* A layer's last column and row, that places go round by; layer 1's are layer1_mask_x and layer1_mask_y
   (field_objects.h). They are the map's, but one that opens with OPEN_KEEPS_SCROLL keeps those of the map before. */
static inline u8 map_last_column(unsigned layer)
{
    return layer == LAYER_1 ? layer1_mask_x : map_layers[layer].last_column;
}
static inline u8 map_last_row(unsigned layer)
{
    return layer == LAYER_1 ? layer1_mask_y : map_layers[layer].last_row;
}

/* The scroll in whole dots, as objects and the picture use it. */
static inline s16 map_scroll_x(unsigned layer) { return (s16)(map_layers[layer].x >> 8); }
static inline s16 map_scroll_y(unsigned layer) { return (s16)(map_layers[layer].y >> 8); }

/* The screen follows the leader from the first tile up to, and without, the last; $FF for no limit there. */
typedef struct CameraLimits { u8 left, right, top, bottom; } CameraLimits;
extern CameraLimits camera_limits;      /* $062C */

/* ==== the art ==== */

/* The tiles of layers 1 and 2:
       0 to 639    the map's four sets of graphics, from 0, 256, 384 and 512 on, a later one over an earlier one; the
                   last goes on under the groups that follow
       640 to 703  the tiles that move or stand still beside them, 16 groups of four
       704 to 711  the curtain at the sides of the opera's castle (map_sides.c)
       736 to 763  the window's frame (field_frame)
       768 to 895  two tiles in one, where Figaro Castle dives (castle_dive.c)
       768 to 991  the study on the chapter palace map only (study.c) */
enum { MOVING_TILES_FIRST = 640, WINDOW_TILES_FIRST = 736, JOINED_TILES_FIRST = 768, JOINED_TILES = 128 };
enum { STUDY_FIRST = 768, STUDY_TILES = 14 * 16, MAP_TILES = STUDY_FIRST + STUDY_TILES };
bool study_cells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS]);
void study_frame(void);
void infusion_place_rig(void);
void infusion_frame(void);
extern TileSet field_map_tiles;
/* The tiles of layer 3: the map's own 256, then the dialogue's from DIALOG_FIRST_TILE on (field_events). */
enum { FIELD_LAYER3_TILES = 512 };
extern TileSet field_layer3_tiles;
/* The cells: two pages for each layer. A page's map of 256 by 128 cells is in the upper rows of a TileMap; the 32
   rows below are field_frame's, for the dialogue window (field.h). Whoever writes the map's cells keeps the row below
   PAGE_ROWS; it goes round there, which FieldScrollUpdate sees to in the scroll of each line. */
enum { MAP_PAGES = 2, PAGE_ROWS = 2 * LAYOUT_ROWS, PAGE_COLUMNS = 256, PAGE_MAP_ROWS = PAGE_ROWS + 32 };
extern TileMap map_layer_maps[MAP_LAYERS][MAP_PAGES];

/* The field's colours as the main program makes them, 0 to 127 the backgrounds', 128 up the objects'. Like
   field_sprites, the frame work shows them in the next frame (picture.colours): every effect of the field writes here
   and never there. field_colours_kept (field_events.h) has them as they should be. */
extern u16 field_colours[256];          /* $7E7400 */

/* The groups of tiles that move; an event can change a group's speed and set its clock. */
typedef struct MovingTiles {
    u16 clock;                          /* bits 9 and 10 pick the picture */
    s16 speed;                          /* added to it each frame */
    u16 pictures[MOVING_PICTURES];      /* in moving_tile_pictures */
} MovingTiles;
extern MovingTiles moving_tiles[MOVING_GROUPS]; /* $1069 */

/* ==== routines for the rest of the field ==== */

/* map_open.c: brings in game.map. It runs the map's entrance script, which may wait for anything an event can. */
Flow FieldOpenMap(void);

/* map_exits.c */
void MapCheckExits(void);
void MapStepFromParentPlace(void);      /* one tile on from the place on the parent map, the way the party faced */

/* event_tile_trigger.c, chests_doors.c */
void FieldTileTriggerStartEvent(void);
void FieldOpenChest(void);
bool field_chest_ahead(void);           /* one that is seen to be shut; of what is hidden it does not tell */
bool FieldOpenDoorAhead(void);          /* whether a door was opened */

/* event_tile_change.c: of the form EventCommand (field_events.h) */
EventTurn EventSetParentMap(const u8 *operand);
EventTurn EventChangeTilesNow(const u8 *operand);
EventTurn EventChangeTiles(const u8 *operand);
EventTurn EventShowTileChanges(const u8 *operand);

/* map_scroll.c: the main program's */
void MapScrollLayers(void);
void MapBuildNewStrips(void);

/* map_redraw.c: the steps of a redrawing, the first three the main program's, the last the frame work's */
void MapBuildLayer1Half(void);
void MapBuildLayer2Half(void);
void MapLayer3BuildHalfScreen(void);
void MapSendRedrawnLayers(void);

/* map_strips_send.c: the frame work's: a built strip goes into the page shown */
void MapLayer1SendColumn(void);
void MapLayer1SendRow(void);
void MapLayer2SendColumn(void);
void MapLayer2SendRow(void);
void MapLayer3SendColumn(void);
void MapLayer3SendRow(void);

/* tile_animation.c, palette_cycle.c. The two that change tiles did so at the end of a picture: the frame work calls
   them first of all, before it counts the frame. */
void MapTileAnimationSend(void);
void MapLayer3AnimationSend(void);
void MapPaletteCycleStep(void);

/* overlay_sprites.c */
void MapPlaceOverlaySprites(void);
void MapHideOverlaySprites(void);
void MapDrawOverlaySprites(void);

/* map_name_window.c */
void MapNameCloseWindow(void);

/* map_objects_setup.c */
void ObjectPriorityFromTile(Object *object);
void ObjectResetCharacterFlags(void);
void ObjectResetShownFlags(void);

/* ==== the picture round the original's (field_view.c) ==== */

/* The game's own screen stands in the middle of the picture, or so many columns right of it, below 0 left, and so many
   lines down, below 0 up. All that has its place on the map is drawn so much further: the layers, the objects, the
   light. */
extern s16 field_slide, field_slide_down;

/* The first and the last column and line that are shown of the map; the rest is cut off. */
typedef struct PictureCut { s16 left, right, top, foot; } PictureCut;
extern PictureCut field_cut;

void field_view_frame(void);
s16 field_layer_slide(unsigned layer);
s16 field_layer_slide_down(unsigned layer);
bool field_view_shows(int column, int line, int width, int height);
bool field_view_waits_outside(const Object *object);

/* ==== between this part's own files ==== */

void MapLoadProperties(void);
void MapPlaceCamera(void);
void MapResetScroll(void);
void MapLoadLayerSpeeds(void);
void MapLoadLayerSizes(void);
void MapPlaceLayers(void);
void MapDrawAllLayers(void);
void MapLoadGraphics(void);
void MapLoadLayer3Graphics(void);
void MapLoadPalette(void);
void MapLoadLayouts(void);
void MapUnpackTileProperties(void);
void MapOpenEmptiedChests(void);
void FieldRedrawOpenDoors(void);
void MapLoadOverlay(void);
void MapAnimationLoad(void);
void MapAnimationPutBack(void);
void MapPaletteCycleLoad(void);
void ObjectLoadMapObjects(void);
void ObjectMarkPlacesAll(void);
void MapShowTitle(void);
void MapNameOpenWindow(void);

/* Forget the redrawing under way (map_redraw.c) and the doors opened (chests_doors.c), when a map opens. */
void MapForgetRedrawing(void);
void FieldForgetOpenDoors(void);
/* chests_doors.c: after an event has changed layer 1: the doors that it shut stay shut when the map is loaded again. */
void FieldForgetShutDoors(void);
extern u8 open_doors[LAYOUT_ROWS][LAYOUT_COLUMNS];      /* the doors that stand open; a quick save keeps them */

/* A block of tiles written into a layer's layout, row by row. Across it goes round; what goes past the layer's 64 rows
   is left out. */
void MapPutTileBlock(unsigned layer, MapPlace at, u8 width, u8 height, const u8 *tiles);

/* A row of map tiles as cells: two lines across a page. */
typedef struct TileRow { Cell lines[2][PAGE_COLUMNS]; } TileRow;

/* map_strips.c, map_strips_layer3.c: the cells of one tile of a layer, and the row and the column made of them */
void MapTileCells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS]);
void map_cells_of_tile(unsigned layer, u8 tile, Cell cells[CORNERS]);
void MapLayer3TileCells(u8 tile, Cell cells[CORNERS]);
void MapBuildTileRow(unsigned layer, u8 row, TileRow *built);
void MapBuildRow(unsigned layer);
void MapBuildColumn(unsigned layer);
/* map_sides.c: what stands beside a map that is narrower than the picture. A column of a layer's page shows one of the
   layer's, or, past the map's edge, what its side has. */
typedef enum { SIDE_NONE, SIDE_COLUMN, SIDE_CURTAIN, SIDE_LAID_LEFT, SIDE_LAID_RIGHT } SideKind;
typedef struct PageColumn {
    SideKind side;                      /* SIDE_NONE: `column` as the map has it; laid: a column of side_patches.c */
    u8 column;
    bool turned;                        /* as in a mirror */
} PageColumn;
PageColumn map_page_column(unsigned layer, unsigned column);
void map_page_cells(unsigned layer, unsigned column, u8 row, Cell cells[CORNERS]);
bool map_has_sides(void);
bool map_layer_goes_along(unsigned layer);      /* it keeps its place on layer 1 */
bool map_distance_goes_on(unsigned layer);      /* a layer that has a picture of the far distance, without an end */
void map_sides_frame(int dot);          /* the map's in the first column that the original showed */
void map_sides_load_tiles(void);        /* after the map's own */
void map_sides_load_colours(void);
/* side_patches.c: the land that is laid beside a map, in so many columns on each side */
enum { SIDE_COLUMNS = 8 };
void side_patches_load(void);           /* with the map's layouts */
bool side_is_laid(unsigned layer, bool right);
u8 side_tile(unsigned layer, bool right, unsigned column, u8 row);
/* map_rooms.c: other rooms of the map, which the original never showed from the party's, are left dark */
void map_rooms_begin(void);             /* when a map opens, before it is drawn */
void map_rooms_layout_changed(void);
void map_rooms_frame(void);
void map_room_cells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS]);
bool map_rooms_hide(const Object *object);
/* castle_dive.c: the map where Figaro Castle draws in its wings and sinks */
void castle_dive_set_size(void);        /* after the map's properties */
void castle_dive_begin(void);           /* before the map is drawn for the first time */
bool castle_dive_cells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS]);
void castle_dive_frame(void);
/* map_strips_send.c */
void MapPutTileRow(unsigned layer, unsigned page, u8 row, const TileRow *built);

/* The strips that the main program builds and the frame work puts into the maps. */
typedef struct LayerDrawing {
    TileRow row;
    Cell column[PAGE_ROWS][2];          /* by line, left and right */
    u8 row_page, row_to;                /* the page, and the row of the map */
    u8 column_page, column_to;          /* the page, and the column of the map */
} LayerDrawing;
extern LayerDrawing layer_drawings[MAP_LAYERS];

#endif
