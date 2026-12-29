/*
 * btlgfx_enemies.h: the enemies' pictures and how they come, go, fall and
 * crumble; the battle's backgrounds; enemies drawn on a layer; the scenes in
 * the middle of a battle; the opening of the picture.
 *
 * EnemyFigure, the sets of enemies, figures_by_depth, the shake, the
 * brightness and background_colours_now are in btlgfx.h.
 */
#ifndef FF6_BTLGFX_ENEMIES_H
#define FF6_BTLGFX_ENEMIES_H

#include "battle/battle_script.h"
#include "btlgfx/btlgfx.h"
#include "data/btlgfx_enemies_tables.h"

/* ==== setting up ==== */

/* All of this part's state as at a battle's start, that in btlgfx.h too; before BattleGfxLoadFormation. */
void BattleGfxEnemiesClear(void);

/* ==== the enemies' pictures ==== */

/* An enemy's picture is made of blocks of 32 dots. */
enum { ENEMY_PARTS = 16 };
typedef struct EnemyPart {
    s16 x, y;                           /* from his upper left corner, as he stands plain */
    u16 tile;                           /* as Sprite.tile */
} EnemyPart;
typedef struct EnemyParts {
    u8 count;                           /* $88B9 */
    EnemyPart parts[ENEMY_PARTS];       /* $8259 */
} EnemyParts;
extern EnemyParts enemy_parts[MONSTERS];
/* Where a part is from his upper left corner in each way he can be mirrored. */
void enemy_part_place(u8 enemy, u8 part, bool mirrored, bool upside_down, s16 *x, s16 *y);

/* The formation's pictures: drawn, then sent to SPRITE_TILES_ENEMIES. */
void BattleGfxDrawFormation(void);
Flow BattleGfxSendFormation(void);
void BattleGfxSendFormationAtOnce(void);        /* while the screen is off */
void BattleGfxLoadEnemyPalettes(void);  /* and which of them each enemy has */
void BattleGfxBuildEnemySprites(void);  /* enemy_parts */

/* One picture alone, by the monster's number or from 384 on another figure's: drawn and sent. They leave its colours
   in picture_colours (anim_screen) and its height in shown_picture_height (anim_slots). NO_PICTURE, which is
   NO_MONSTER too, and every other number that has none gives an empty picture of no size, in the first colours. */
enum { NO_PICTURE = 0xFFFF };
Flow BattleGfxShowPictureLow(u16 picture);      /* its first 192 tiles to TILES_ANIMATION */
Flow BattleGfxShowPictureHigh(u16 picture);     /* its first 160 to SPRITE_TILES_ANIMATION */
Flow BattleGfxShowPicture18F(void);     /* 64 tiles of picture 0x18F to SPRITE_TILES_POSES */
Flow BattleGfxShowPictureOrNone(u16 picture);   /* all 256 to TILES_ANIMATION */
extern u8 shown_picture_width;          /* $616B: in tiles */

/* The same in mode 7, into battle_plane_tiles and battle_plane_map: at column 0 and row 1; folded: its right half under
   its left one, from row 6. Its colours are 0x30 on (COLOURS_LAYER). */
enum { PLANE_TILES = 63, PLANE_BLANK = 63 };    /* tiles from 0 on that a picture may have; the one that stays empty */
Flow BattleGfxShowMode7Enemy(u16 picture);
Flow BattleGfxShowMode7EnemyFolded(u16 picture);
/* So many tiles of 16 colours into battle_plane_tiles from 0 on, in colours 0x30 to 0x3F; 0 stays see-through. At
   once. */
void BattleGfxTilesForMode7(const Tile *tiles, u8 count);

/* ==== enemies as part of layer 1 ====
 *
 * They are drawn into 19 rows of 32 cells kept here; BattleGfxSendEnemyLayer puts those into layer 1's picture rows. An
 * enemy's colours go into palettes 3, 4... in the order they come.
 */
enum { ENEMY_LAYER_ROWS = 19, ENEMY_LAYER_COLUMNS = 32 };
extern Cell enemy_layer_cells[ENEMY_LAYER_ROWS][ENEMY_LAYER_COLUMNS];   /* $A97F */
void BattleGfxClearLayerMap(void);      /* the cells kept here become empty */
void BattleGfxDrawEnemiesOnLayer(u8 enemies);   /* a set of enemies; draws those of them who are there and seen */
void BattleGfxDrawFlaggedOnLayer(void); /* those with EnemyFigure.marked */
Flow BattleGfxSendEnemyLayer(void);
Flow BattleGfxClearEnemyLayer(void);    /* empties, and sends that */

/* ==== looks and order ==== */

void BattleGfxKeepColours(void);        /* battle_colours into battle_colours_kept */
void BattleGfxKeepEnemyLooks(void);     /* the enemies' palettes and priorities */
void BattleGfxRestoreEnemyLooks(void);
void BattleGfxOrderByDepth(void);       /* figures_by_depth, unless depth_order_ready */
void BattleGfxColoursToOneTint(u16 first, u16 count);   /* of battle_colours: shades of yellow, as bright as before */

/* ==== the battle's background ==== */

extern u8 battle_background_shown;      /* $ECB8: a number of battle_backgrounds; party sets the first */

/* While the battle goes up to its next background, the rows above layer 2's picture (its scroll and the line below 0)
   show what lies 256 dots to the right and 256 further down in battle_map_2: anim_screen sees to it as it gives the
   lines to the picture. Else the picture's 32 rows go round. */
extern bool next_background_above;      /* $8972 */
extern u8 ground_loaded, next_ground_loaded;    /* the backgrounds whose cells are in the map's left half and right */

void BattleGfxLoadBackground(void);     /* battle_background_shown, at once, while the screen is off */
Flow BattleGfxChangeBackground(u8 background);  /* fades it out and another in */
void BattleGfxBackgroundFrame(void);    /* the frame's work: background_colours_now, and what it does itself */
void BattleGfxLoadBackgroundColours(u8 which);  /* a script's command: 0, 1, or 2: the second in one of eight times */

/* For the battle that travels upward. */
Flow BattleGfxPartyToBlack(void);
void BattleGfxSetPartyPriority(u8 priority);    /* of all four members */
void BattleGfxAddLayer2ToFigures(void);

/* ==== the picture opens at the battle's start ====
 *
 * While picture_opening.on, the picture's lines are darkened by `dark` of each part, layers 1 to 3 and the sprites,
 * without anything else that line_blend would do; the lines from OPENING_LINES on have theirs as ever.
 */
enum { OPENING_LINES = 152 };
typedef struct PictureOpening {
    bool on;                            /* $E9F6 */
    u8 upper, lower;                    /* $E9F7, $E9F8: the lines the light has reached from 76 on */
    u8 dark[OPENING_LINES];             /* $EA32: 0 to 31 */
} PictureOpening;
extern PictureOpening picture_opening;
void BattleGfxOpenPictureStart(void);
void BattleGfxOpenPictureStep(void);    /* the frame's work: battle_brightness too */

/* ==== lines that the windows start from ====
 *
 * Scrolls that a window's motion copies into layer_3_lines, piece by piece. BattleGfxBuildScrollTables makes them, and
 * the lines of layers 1 to 3 as they are to begin with. [0] belongs to line 151 of the screen.
 */
extern LineScroll command_scroll_lines[64];     /* $4E75 */
extern LineScroll side_scroll_lines[72];        /* $4F75: the windows of Row, Def. and SwdTech */
extern LineScroll conditions_scroll_lines[80];  /* $5095 */
extern LineScroll list_scroll_lines[64];        /* $51D5 */
extern LineScroll cost_scroll_lines[40];        /* $53D5 */
extern LineScroll hands_scroll_lines[48];       /* $5475 */
extern LineScroll list_scroll_start[60];        /* $4305: where the lists' lines are at first */
void BattleGfxBuildScrollTables(void);

/* ==== enemies come, go and fall ==== */

/* A look at who has been beaten; those sink to black, which takes 32 frames. */
Flow BattleGfxEnemiesFall(void);
Flow BattleGfxCommandFall(const DisplayOrder *order);   /* SHOW_FALL */
Flow BattleGfxDissolveEnemies(void);    /* those hit by the act that is shown */

/* Orders of the display. `order` stands in display_orders. */
Flow BattleGfxCommandNewFormation(const DisplayOrder *order);           /* SHOW_NEW_FORMATION */
Flow BattleGfxCommandEnemiesComeAndGo(const DisplayOrder *order);       /* SHOW_COMING_GOING */
Flow BattleGfxRunEnemyEffect(const DisplayOrder *order);        /* SHOW_MONSTER_EFFECT */
Flow BattleGfxPlayScene(u8 scene, u16 part);    /* SHOW_SCENE: a number of battle_scenes, and which of the parts that
                                           follow one another there: 0 but for Kefka before the Statues */

/* The frame's work while an enemy crumbles: an eighth of the two pictures. */
void BattleGfxSendCrumblePart(void);

/* ==== animations in a scene, and in what enemies show ==== */

void BattleGfxSceneReady(void);         /* before any is started */
Flow BattleGfxScenePlay(void);          /* those that have been started, to their end */

/* ==== shared by the files of this part ==== */

void scene_act_set(u8 actor, BattlerSet targets);       /* who acts on whom in the animation that is started next */

extern Tile enemy_work[ENEMY_WORK_TILES];       /* $AE3F: a picture being put together, 16 tiles to a row */
enum { NO_COLOURS = 0xFFFF };
extern u16 enemy_colour_sets[MONSTERS]; /* $8117: EnemyPicture.colours of each enemy's; NO_COLOURS for nobody */
extern bool enemy_crumbling;            /* $9A */

/* enemy_shapes_load.c */
void enemy_work_clear(void);
/* Puts a picture together in enemy_work, its upper left tile at `first`; no more of it than width and height. */
void enemy_picture_build(const EnemyPicture *picture, u16 first, u8 width, u8 height);
void enemy_picture_load(u8 enemy);      /* that of an enemy of the formation, where his room is; and his size */

/* enemy_crumble.c */
void enemy_crumble_clear(void);
void BattleGfxEnemyFromBackground(u8 enemy);
Flow BattleGfxEnemyCrumbles(void);

/* enemies_on_layer.c: 64 cells of a row of layer 1 in a wide picture: what stuck out of the screen at its right. */
void enemies_cut_on_layer(Cell *cells, int row);

/* enemy_beside.c. In a wide picture the ghost train and Poltergeist go on where their pictures are cut off. For
   everybody else these do nothing. */
bool enemy_is_long_train(u8 enemy);
void enemy_beside_load(u8 enemy);       /* the tiles for it, when his picture is in enemy_work */
void enemy_beside_put(u8 enemy, bool mirrored, bool upside_down, s16 top, u8 priority);     /* it, as he is drawn */
void enemy_beside_on_layer(Cell *cells);    /* 64 of a row of layer 1: beside his picture, if that is in it */

/* battle_background.c */
/* A cell of a background's map as battle_map_2 has it. */
Cell ground_cell(const BattleBackground *background, Cell cell, bool next);
Flow BattleGfxLoadNextBackground(u8 background);        /* beside the present one */
Flow BattleGfxLoadOtherBackground(u8 background);
Flow BattleGfxChangeBackgroundPart(u8 background);      /* without its second map */

/* next_background.c */
Flow BattleGfxNextBackground(void);

/* enemy_leave_and_come.c. leaving, coming: sets of enemies. way: a row of enemies_leave and enemies_come */
Flow BattleGfxEnemiesLeaveAndCome(u8 way, u8 leaving, u8 coming);
void enemy_motion_clear(void);

/* enemy_dissolve.c */
void BattleGfxDarkenPalette(u16 first); /* 16 of battle_colours one step darker */

#endif
