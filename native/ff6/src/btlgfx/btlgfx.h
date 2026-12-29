/*
 * btlgfx.h: what the ten parts of the battle's display share: the figures and
 * their places, the sprites of a frame, the layers with their tiles and maps,
 * the colours, what changes from line to line, the frame, pause and clock.
 *
 * Each section says which part defines what it declares ("defined by"). That
 * part's own header (btlgfx_<part>.h) has its routines and what only it uses.
 * What is said here goes before the lists of owners the parts were given.
 * Battlers, sets and sides are numbered as in battle/battle.h.
 *
 *   party    the frame, the figures, tiles, maps, sprites     anim_player  animations and their threads
 *   acts     the display's orders, strikes, damage numbers     anim_screen  what animations do to lines and colours
 *   enemies  enemies' pictures, backgrounds, scenes            anim_slots   what they do to figures and flights
 *   menus    the battle's menus                                effects      screen effects, effect pieces
 *   windows  windows, their texts and motion                   targets      choosing targets, hands, messages
 */
#ifndef FF6_BTLGFX_H
#define FF6_BTLGFX_H

#include "battle/battle.h"
#include "battle/battle_rules.h"
#include "input/pads.h"
#include "input/touch_game.h"
#include "system/flow.h"
#include "system/system.h"
#include "video/picture.h"

/* ==== numbers of figures ====
 *
 * A figure has its battler's number: 0 to 3 a member, 4 to 9 an enemy. Where the record keeps an enemy as 0 to 5, a
 * member with bit 7, or an enemy with bit 7, the port has one of the two forms below and never a flag in the number:
 *   figure   0 to 9, NOBODY for none: whoever may be of either side
 *   member   0 to 3, enemy 0 to 5: where the side is certain; the index of the arrays below
 * Sets of figures are BattlerSet, sets of one side a u8 with bit n for its nth.
 */
static inline bool figure_is_enemy(u8 figure) { return figure >= MEMBERS && figure < BATTLERS; }
static inline u8 enemy_of(u8 figure) { return (u8)(figure - MEMBERS); }
static inline u8 figure_of_enemy(u8 enemy) { return (u8)(enemy + MEMBERS); }

/* ==== the members as shown: defined by party ==== */

/* Sprite priority: over which layers a figure is. The usual one is PRIORITY_OVER; those an animation on a layer is to
   pass in front of get PRIORITY_UNDER. party has the routines that set it by who stands where (BattleGfxFigures...). */
enum { PRIORITY_UNDER = 2, PRIORITY_OVER = 3 };

/* What stands over a member's head. */
typedef enum {
    NO_SIGN, SIGN_POISON, SIGN_MUDDLED, SIGN_DARK, SIGN_BERSERK, SIGN_MUTE, SIGN_ASLEEP
} StatusSign;

enum {
    POSES_MIRRORED = 0x30,              /* a pose number from here on is pose - 0x30, mirrored */
    POSE_NOT_FORCED = 0, ROW_NOT_ASKED = 0,
    GROUND_MIDDLE = 0x100               /* ground_x of the middle of the ground */
};
typedef enum { STEP_NONE = -1, STEP_LEFT = 0, STEP_RIGHT = 1 } StepFacing;

typedef struct MemberFigure {
    /* where he is */
    s16 x, y;                           /* $61B7, $61B9: his place on the screen, by his ground */
    s16 ground_x;                       /* $61C9: his place across the ground, GROUND_MIDDLE in the middle */
    s16 ground_x_shown;                 /* $61CB: the one x was last worked out for */
    s16 leap_x, leap_y;                 /* $61C5, $61C7: how far an animation has moved him */
    s16 shift_x, shift_y;               /* $61D4, $61D2: added besides, by animations */
    bool facing_right;                  /* $7B10 */

    /* worked out from that each frame, for whoever aims at him (party: BattleGfxUpdatePlaces) */
    s16 middle_x, middle_y;             /* $8033, $803B */
    s16 feet_y;                         /* $8043 */
    s16 hand_x, hand_y;                 /* $8087, $8093: where a hand pointing at him stands */
    s16 hand_offset;                    /* $809F: how far right it is moved; not 0 also turns the hand */

    /* what is drawn */
    u8 palette;                         /* $61BC: 0 to 7; his own is 4 and his place */
    u8 priority;                        /* $61BD: PRIORITY_ */
    bool mirrored, upside_down;         /* $61BE bits 6 and 7 */
    u8 usual_pose_row;                  /* $61BF: row of member_pose_rows he goes through when nothing is asked */
    u8 asked_pose_row;                  /* $61C0: the row asked for, or ROW_NOT_ASKED */
    u8 forced_pose;                     /* $61C1: the one pose he is held in, or POSE_NOT_FORCED */
    u8 act_pose;                        /* $61BB: the row he takes for a command (acts) */
    u8 pose;                            /* $61C3: the one drawn; from POSES_MIRRORED on mirrored */
    u8 pose_built;                      /* $61C4: the one his tiles were last put together for */
    u8 step_count;                      /* $61C2: frames of his movement */
    bool fast_steps;                    /* $61D0: goes through his poses twice as fast */
    u8 change_count;                    /* $61CD: counts down while he vanishes or comes back */
    StatusSign status_sign;             /* $61CF */
    bool float_held;                    /* $61D1: from his act until he steps back he does not bob up and down */

    /* how he acts */
    bool stepped_out;                   /* $61AE: has left his place to act */
    StepFacing step_facing;             /* $61B2: which way he looked then */
    bool has_acted;                     /* $62A0: from his act until he steps back; he is not shown running */
    u8 blocker;                         /* $62A5: what he stops the blow with, 0 for nothing (acts) */
    u8 armour_walk;                     /* $64CC: the way his armour moves, a row of armour_steps */

    /* his states: as they are, and those his looks were last chosen by */
    States states, states_shown;        /* $2EBD, $2EC1 */
    bool has_own_place;                 /* $2EC7: the battle's record gives him a place */
} MemberFigure;
extern MemberFigure member_figures[MEMBERS];
/* Who he is and whether he is in the back row: member_looks (battle.h). */

/* ==== the enemies as shown: defined by enemies ==== */

typedef struct EnemyFigure {
    s16 left_x, top_y;                  /* $80C3, $80CF: his upper left corner, by the formation */
    s16 leap_across, leap_down;         /* $80AB, $80B7: how far he has leapt from there */
    u8 width, height;                   /* $812F, $8130: in tiles */

    /* worked out from that each frame, for whoever aims at him (party: BattleGfxUpdatePlaces) */
    s16 middle_x, middle_y;             /* $800F, $801B */
    s16 feet_y;                         /* $8027 */
    s16 foot_offset;                    /* $8057: added to his lower edge */
    s16 depth_line;                     /* $804B: the line he is sorted by: who stands in front */
    s16 hand_x, hand_y;                 /* $8063, $806F: where a hand pointing at him stands */
    s16 hand_offset;                    /* $807B: as a member's */

    /* what is drawn */
    u8 palette;                         /* $80DB: 0 to 7; an enemy's own are 0 to 2 */
    u8 priority;                        /* $80DC: PRIORITY_ */
    bool faces_left;                    /* $80F3 bit 0 */
    bool upside_down;                   /* $80F3 bit 1 */
    bool mirror_now;                    /* $617E: turned round besides: he is drawn mirrored when just one of the two
                                           is so (battlers_turned_round, battle_rules.h) */
    bool marked;                        /* $80F4 bit 0, from the formation: left out while draw_marked_enemies is off,
                                           and drawn as part of a layer */
    bool changed;                       /* $62C2: drawn as the imp he was changed into */
    bool has_flashed;                   /* $618B: has flashed before he acts (acts) */
} EnemyFigure;
extern EnemyFigure enemy_figures[MONSTERS];
/* Which monster it is: battlers[MEMBERS + enemy].monster_number (battle.h). */

/* ==== who is there and who is drawn ==== */

/* Defined by party. */
extern u8 members_in_battle;            /* $201D: there and shown */
extern u8 members_seen;                 /* $6192: can be seen */
extern u8 members_turned_round;         /* $2F47: stand among the enemies, facing the other way */
extern u8 members_shown;                /* $61AC: animations take a member off the screen and bring him back */
extern u8 members_not_hidden;           /* $61AD: not gone from the field by his states */
extern u8 members_not_turned;           /* $6193: the others of members_turned_round */
extern u8 members_reflected;            /* $619C: drawn a second time upside down below themselves (effects sets it) */
extern bool party_figures_off;          /* $62BF: the party is not drawn at all */
extern bool party_in_armour;            /* $64BA: rides in Magitek armour */
extern u8 members_in_armour;            /* the members who do: not all of them in the battles of Narshe (battle/kefka_narshe.h) */
extern u8 party_window_order[MEMBERS + 1];      /* $64D6: the members the party window lists; NOBODY after the last */

/* Whom a target may be chosen from: there, and in all three of the sets above. */
static inline bool member_in_armour(u8 member) { return member < MEMBERS && (members_in_armour >> member & 1) != 0; }

static inline u8 members_targetable(void)
{
    return (u8)(members_in_battle & members_shown & members_not_hidden & members_not_turned);
}

/* Defined by enemies. An enemy is drawn when he is in enemies_in_battle and in the four below. */
extern u8 enemies_in_battle;            /* $201E: there and shown */
extern u8 enemies_shown;                /* $61AB */
extern u8 enemies_not_hidden;           /* $6191: not held back while others leave or come */
extern u8 enemies_not_vanished;         /* $E9E6: not vanished, nor taken off the screen by an animation */
extern u8 enemies_drawn;                /* $60AB: those who may be drawn on a layer: all, but for some effects */
extern u8 enemies_reflected;            /* $619D: as members_reflected */
extern u8 enemies_seen;                 /* $92: there, shown and in monsters_in_reach: worked out each frame */
extern u8 enemies_targeted;             /* $62AF: those the attack under way is aimed at */
extern bool draw_marked_enemies;        /* $7B67, the other way about: off leaves EnemyFigure.marked out. On at start */

/* The order in which the ten are drawn: the first is in front. */
typedef struct DepthPlace { s16 line; u8 figure; } DepthPlace;
extern DepthPlace figures_by_depth[BATTLERS];   /* $7A1F: furthest down first. Defined by enemies */
extern bool depth_order_ready;          /* $7B0C: a new order is made and not yet drawn from. Defined by enemies */
extern bool drawing_order_held;         /* $62D2: not sorted while an animation runs. Defined by anim_player */

/* ==== the sprites of a frame: defined by party ====
 *
 * The frame's work shows the sprites the frame before has staged here, clears them and stages the next: see the
 * order below. Nobody writes to picture.sprites but party.
 *
 *   0 to 7       hands at targets and the arrow over a member (targets), written straight to their places
 *   8 to 114     figures, effect pieces, numbers, armour, signs: taken from the front with battle_sprites_take, so that
 *                who is drawn first is in front
 *   115 to 123   none
 *   124 to 127   hands of the menus (menus and targets)
 *
 * A place is that of the screen: s16, so nothing has a ninth bit apart. Sprites are 16 dots square, large ones 32.
 * The windows begin at row BATTLE_PICTURE_LINES. Sprites 0 to 123 do not reach into them: party cuts off there what
 * goes further down when it shows the frame, and who draws needs no test of his own. Whatever is not to be seen has
 * shown = false; no place means "off the screen".
 */
enum {
    SPRITES_HANDS = 0, SPRITES_FRAME = 8, SPRITES_FRAME_END = 115, SPRITES_MENU_HANDS = 124
};
extern Sprite battle_sprites[SPRITES];
Sprite *battle_sprites_take(u8 count);  /* $71: the next `count` places, one after the other, not yet shown; past the
                                           end of the frame's places it hands out ones that are never shown */

/* ==== lines of the screen ====
 *
 * The battle's picture is rows 0 to 150, the windows rows 151 to 214. The background goes on all round, beside the
 * windows and below them too, with what is laid over it (hdma_channels.c, wide_layers.c). In a tall picture the windows'
 * rows are seen at its foot (picture.lowered_by); here and in all that belongs to them they keep their numbers.
 */
enum { BATTLE_PICTURE_LINES = 151, WINDOWS_END_LINE = 215 };

/* ==== tiles and maps: defined by party ====
 *
 * Two sets of tiles, each one numbering for everybody. Layers 1 and 2 show battle_tiles, layer 3 battle_letters; layer
 * 4 is not used. A cell's tile is the number in the set (Layer.first_tile stays 0). Cells in a table of the cartridge
 * count from their layer's own start; the converter leaves them so and who puts them into a map adds that start:
 *   0 for layer 1 and TILES_GROUND for layer 2 in the picture's rows, TILES_SPRITES for both in the windows' rows,
 *   0 for layer 3.
 *
 * battle_tiles, 16 colours. Areas and who fills them:
 */
enum {
    TILES_ANIMATION = 0,                /* 256: an animation on layer 1 (anim_player); an effect's picture (effects); an
                                           enemy's whole picture on the layer (enemies) */
    TILES_GROUND = 256,                 /* 256: the background's sets 1 and 2 (enemies) */
    TILES_SPRITES = 512,                /* 512: the sprites' tiles, SPRITE_TILES_ below; layers can show them too */
    TILES_WINDOWS = 1024,               /* 128: 8 on: 21 letters in 16 colours; 32 on: the window's look; 64 on: signs
                                           (windows) */
    TILES_GROUND_3 = 1152,              /* 128: the background's set 3 (enemies) */
    TILES_NEXT_GROUND = 1280,           /* 256: sets 1 and 2 of a background that comes in beside the present one
                                           (enemies): they have room of their own here */
    TILE_EMPTY = 1536,                  /* see-through, for empty cells of layers 1 and 2: 32 tiles that nobody writes,
                                           for a cell of big tiles shows the next one and the two a row below too */
    TILES_GROUND_EDGES = 1568,          /* 288: where the background goes over into the dark in a tall picture, and what is
                                           below a stage of the last battle in a wide one, */
    GROUND_EDGE_TILES = 288,
    TILES_NEXT_GROUND_EDGES = TILES_GROUND_EDGES + GROUND_EDGE_TILES,   /* 288: and that of the next one (laid_ground.c,
                                                                           ground_pieces.c) */
    TILES_COMPOSED = TILES_NEXT_GROUND_EDGES + GROUND_EDGE_TILES,       /* 896: the scenery beside the background in a
                                                                           wide picture, */
    COMPOSED_TILES = 896,
    TILES_NEXT_COMPOSED = TILES_COMPOSED + COMPOSED_TILES,      /* 896: and beside the next one (ground_pieces.c) */
    BATTLE_TILES = TILES_NEXT_COMPOSED + COMPOSED_TILES
};

/* The sprites' 512 tiles, as Sprite.tile counts them; in battle_tiles they are TILES_SPRITES further. */
enum {
    SPRITE_TILES_POSES = 0,             /* 32: the members' poses, 4 tiles across and 2 down for each: the upper 16 dots
                                           and beside them the lower (party) */
    SPRITE_TILES_MOVING = 32,           /* 32: signs and the like, four pictures in turn (party) */
    SPRITE_TILES_ANIMATION = 64,        /* 128: sprites of an attack; a weapon's 96 begin at 96 (anim_player) */
    SPRITE_TILES_NUMBERS = 96,          /* damage numbers shown together, over the end of those (acts) */
    SPRITE_TILES_SINGLE_NUMBERS = 192,  /* 32: four numbers, 4 tiles across and 2 down each (acts) */
    SPRITE_TILES_ALWAYS = 224,          /* 32: hands, arrows and what is always there (party) */
    SPRITE_TILES_ENEMIES = 256          /* 256: the enemies' pictures, 16 tiles to a row (enemies); while the party
                                           rides in armour its tiles are in columns 12 to 15 (party) */
};

/* battle_letters, 4 colours. */
enum {
    LETTERS_ANIMATION = 0,              /* 128: an animation on layer 3 (anim_player) */
    LETTERS_FONT = 256,                 /* 256: the small letters (menus); a message's line and the pages of a dialogue
                                           are drawn over them (targets) and the letters then put back (menus) */
    EMPTY_LETTER = 0x1EE,               /* the blank of the small letters: an empty cell of layer 3 */
    BATTLE_LETTERS = 512
};

/* Change tiles at once. These see to the sprites' own set too; nobody writes to a TileSet himself. */
void battle_tiles_write(u16 first, const Tile *tiles, u16 count);
void battle_tiles_clear(u16 first, u16 count);
void battle_letters_write(u16 first, const Tile *tiles, u16 count);
void battle_letters_clear(u16 first, u16 count);

/* The maps: 64 cells wide, 64 high. Rows 0 to 31 are the battle's picture, rows 32 to 63 the windows. The picture's
 * rows of layers 1 and 3 are 32 cells wide and go round: battle_map_put keeps columns 32 to 63 the same as 0 to 31.
 *
 *   battle_map_1   picture: an animation or enemies drawn on the layer, four quarters of 16 by 16 cells (anim_player,
 *                  enemies, effects); windows: columns 0 to 31 the frames of the command and party window and their
 *                  texts (windows), columns 32 to 63 the slot machine's reels (menus)
 *   battle_map_2   picture: the background, 64 wide; a next background's 19 rows are at column 32, row 13 (enemies);
 *                  windows: frames (windows)
 *   battle_map_3   picture: an animation, or a message in rows 2 and 3 (anim_player, targets); windows: texts, lists
 *                  and the event timer (windows, menus, party)
 *
 * Where the record sends a map for the windows, layer 1 begins at $6800, layer 2 at $7000, layer 3 at $7800; n words
 * from there is column (n & 31) + (n & $400 ? 32 : 0), row WINDOW_ROWS + (n >> 5 & 31).
 */
enum { PICTURE_ROWS = 0, WINDOW_ROWS = 32, REEL_COLUMNS = 32, NEXT_GROUND_COLUMN = 32, NEXT_GROUND_ROW = 13 };
enum { GROUND_PALETTES = 0xF8 };         /* of layer 2, a bit each: 3 to 7, a next background's too; not the windows' */
extern TileMap battle_map_1, battle_map_2, battle_map_3;
void battle_map_put(TileMap *map, u8 column, u8 row, u8 width, u8 height, const Cell *cells);   /* cells row by row */
void battle_map_fill(TileMap *map, u8 column, u8 row, u8 width, u8 height, Cell cell);
void battle_map_empty(TileMap *map, u8 column, u8 row, u8 width, u8 height);    /* the layer's empty cell */

/* The same through the frames: 32 tiles, 64 letters or 512 cells to a frame, each with a BattleGfxFrameStep, as the
   menus and the clock go on meanwhile. `tiles` and `cells` must stay as they are until it is done. */
Flow BattleGfxSendTiles(u16 first, const Tile *tiles, u16 count);
Flow BattleGfxSendLetters(u16 first, const Tile *tiles, u16 count);
Flow BattleGfxSendCells(TileMap *map, u8 column, u8 row, u8 width, u8 height, const Cell *cells);

/* Mode 7: a turned picture in place of layer 1, on the picture's rows. One at a time. */
extern TileSet battle_plane_tiles;      /* 256 tiles of 256 colours (effects, enemies) */
extern TileMap battle_plane_map;        /* 128 by 128 (effects, enemies) */
typedef struct PlaneValues { s16 a, b, c, d, centre_x, centre_y; } PlaneValues;
extern PlaneValues battle_plane;        /* $E9C4: shown by the frame's work. Defined by anim_screen */

/* ==== colours: defined by anim_screen ====
 *
 * battle_colours is what the frame's work shows, but for the background's three palettes, of which it shows
 * background_colours_now. 16 to a palette.
 */
enum {
    COLOURS_LETTERS = 0,                /* palettes 0 and 1 and the first half of 2: layer 3's, windows and texts */
    COLOURS_TEXT_BLOCK = 20,            /* $7E28: 12 that fade (windows) */
    COLOURS_WINDOW_LOOK = 33,           /* $7E42: the window's look (windows) */
    COLOURS_GREY_BLOCK = 40,            /* $7E50: 8 that fade (windows) */
    COLOURS_LAYER = 48,                 /* $7E60: palettes 3 and 4: an animation, enemies on a layer, or a next
                                           background */
    COLOURS_GROUND = 80,                /* $7EA0: palettes 5 to 7: the background (enemies) */
    COLOURS_SPRITES = 128,              /* sprite palette n is COLOURS_SPRITES + 16 * n */
    COLOURS_ENEMIES = 128,              /* $7F00: sprite palettes 0 to 2: the enemies' (enemies) */
    COLOURS_ANIMATION = 176,            /* $7F60: sprite palette 3: an animation's (anim_player) */
    COLOURS_MEMBERS = 192               /* $7F80: sprite palettes 4 to 7: the members' (party) */
};
extern u16 battle_colours[256];         /* $7E00 */
extern u16 battle_colours_kept[256];    /* $7C00: a copy to change from */
extern u16 background_colours_now[48];  /* $EC11: the background's with this frame's changes. Defined by enemies */

/* ==== layers and lines ==== */

/* What layers the picture's rows and the windows' rows have: SHOW_ bits (picture.h). Defined by windows. */
extern u8 battle_main_layers, battle_sub_layers;        /* $898D, $898E */
extern u8 menu_main_layers, menu_sub_layers;    /* $8991, $8992: layer 1 is on the second while the slots show */

/* How the picture's rows are drawn. Defined by effects. */
typedef struct BattleLook {
    bool mode_7;                        /* $896F: mode 7, else mode 1 */
    bool layer_3_front;                 /* bit 3; on at start */
    bool big_tiles_1, big_tiles_3;      /* bits 4 and 6: 16 dots square */
    u8 mosaic, mosaic_layers;           /* $8970: blocks of so many dots, on these layers (SHOW_ bits) */
} BattleLook;
extern BattleLook battle_look;
extern bool slots_open;                 /* rows of the windows show the slot machine ($7B8A). Defined by menus */

/* Scrolls line by line. The picture's rows of layers 1 and 3 are 32 cells high and wide: who works on them counts on
   that, and anim_screen, which alone gives the lines to the picture, does the going round. The rows for the windows are
   scrolls inside rows WINDOW_ROWS on, again as if they began at 0. */
typedef struct LineScroll { s16 x, y; } LineScroll;
extern LineScroll layer_1_lines[SCREEN_LINES];  /* $43F5. Defined by anim_screen */
extern LineScroll layer_2_lines[SCREEN_LINES];  /* $4775: the background, and the windows' frames. Defined by menus */
extern LineScroll layer_3_lines[SCREEN_LINES];  /* $4AF5. Defined by anim_screen */

/* Which of those lines are used: several repeat a few of the first ones. Defined by anim_screen. */
extern u8 scroll_choice[3];             /* $800C: for layers 1 to 3, a row of scroll_patterns (anim_screen's tables) */

/* The windows' edges line by line for the picture's rows; left past right is empty. Window 1 is that of the menu's
   opening windows and lists, window 2 an effect's. An effect's goes on beside the screen where it is cut there; one
   that covers the screen covers all of a wide picture. Defined by anim_screen. */
typedef struct LineEdges { s16 left, right; } LineEdges;
typedef struct LineWindows { LineEdges menu, effect; } LineWindows;
extern LineWindows window_lines[SCREEN_LINES];          /* $9F1F: as shown */
extern LineWindows window_lines_clean[SCREEN_LINES];    /* $9A1F: what they are put back to; .effect is $9A21, which
                                                           effects write and window_restore_asked takes over */
extern bool window_restore_asked;       /* $6197 */
extern u8 windowed_layers;              /* W12SEL, W34SEL: the layers (SHOW_ bits) an effect's window cuts */

/* What is added to a line and how ($8993, four bytes a line). Defined by anim_screen; windows makes the rows from
   BATTLE_PICTURE_LINES on at the start. `fixed` is a whole colour: one part alone cannot be written. */
typedef struct LineBlend {
    u16 fixed;                          /* 15-bit, red lowest */
    u8 layers;                          /* SHOW_ bits: the layers that are changed */
    bool subtract, half;
    bool with_sub;                      /* the second screen is added, else `fixed` */
    ColourRegion black, off;            /* as Picture's math_black and math_off */
} LineBlend;
extern LineBlend line_blend[SCREEN_LINES];

/* What is done to the picture's rows at once (acts: BattleGfxFillColourArithmetic writes `blend` into them all but for
   `fixed`, and battle_sub_layers). The record waits for line 160 before; here a frame is whole and nothing waits. */

/* Shaking. Defined by enemies; anim_player's script commands and acts set `screen_shake`, party the others. */
typedef enum { SHAKE_NOT, SHAKE_ACROSS, SHAKE_BOTH } ScreenShake;
extern ScreenShake screen_shake;        /* $6285 */
extern s16 shake_across, shake_down;    /* $64B0, $64B2 */

extern u8 battle_brightness;            /* $E9F9: 0 to 15, 0 also switches the picture off. Defined by enemies */

/* ==== an animation's picture on layers 1 and 3: defined by anim_player ====
 *
 * Who has a new picture fills this in; the frame's work puts the map into the layer and works out the scroll that
 * brings `middle` to `at`.
 */
typedef struct LayerPicture {
    bool asked;                         /* $7B15, $7B21: taken back by the frame's work */
    const Cell *map;                    /* $7B1A, $7B26: 16 by 16 cells */
    u8 quarter;                         /* $62C8, $62C9: the quarter of the layer it goes into; then 0 again */
    bool keep_map;                      /* $60A7, $60A8: only the scroll is worked out */
    s16 middle_x, middle_y;             /* $7B16, $7B18; $7B22, $7B24: the point that belongs on the target */
    s16 at_x, at_y;                     /* $7B1D, $7B1F; $7B29, $7B2B: where that is to be */
    bool held;                          /* $60AC, $60AD: the animation on the layer is not drawn until it is let go */
} LayerPicture;
extern LayerPicture layer_1_picture, layer_3_picture;
extern s16 animation_scroll_x, animation_scroll_y;      /* $64B4, $64B6: what came out for layer 1 */

/* ==== the frame ====
 *
 * Two things run in a frame (system/system.h): first the display's frame work, BattleGfxFrameWork (party), then the
 * battle's main program from where it waited to its next wait. What the main program stages is shown by the next
 * frame's work. All that the record's interrupt sends is a plain write into `picture` or the sets and maps here.
 *
 * BattleGfxFrameWork, in this order:
 *   shows    sprites, colours; one of the 32 moving pieces, poses' tiles (party)
 *            a row of ready_map_send and one of window_send (party), one of a list (menus: BattleGfxSendListRow)
 *            layer_1_picture and layer_3_picture (party)
 *            a part of a crumbling enemy (enemies: BattleGfxSendCrumblePart)
 *            the event timer (party)
 *            layers, windows and blend of all lines, battle_plane and scrolls into `picture` (anim_screen:
 *            BattleGfxShowLines, one routine for all that the record sends by line)
 *            brightness
 *   builds   menu_close_asked if the open menu's member left the queue; the sprites cleared
 *            BattleGfxRunRoulette (targets), BattleGfxDrawFigures, BattleGfxUpdatePlaces (party),
 *            BattleGfxDrawHands (targets), BattleGfxUpdatePoses, BattleGfxDrawNameAndNumber,
 *            BattleGfxShowStatusColours unless party_figures_off (party)
 *            BattleGfxWindowScrollStep, BattleGfxWindowMoveLines (menus), three times while window_motion_fast
 *            BattleGfxMenuRunStep (menus), the sounds asked for, BattleGfxCountFrame (party): in it
 *            BattleGfxOpenPictureStep (enemies), running away by L and R, battle_frames, the timer
 *   and      shake_across and shake_down, BattleGfxBackgroundFrame (enemies), the pads, display_frame_count
 *
 * The main program waits with one of these. They differ in what they do after the wait.
 */
void BattleGfxFrameWork(void);
TouchGame BattleTouchGame(void);        /* what can be done now, for the touch controls (battle_touch.c) */
Flow BattleGfxWaitFrame(void);          /* one frame and nothing more */
Flow BattleGfxFrameStep(void);          /* and window commands, the next menu, the party window, countdowns, facing, the
                                           battle's clock (BattleDoorTimePasses, unless battle_held) */
/* BattleGfxFrameStepFull (battle.h) does besides: takes the party's state, its status pictures, lets enemies fall. */

/* ==== clock: defined by party ==== */

/* battle_frames (battle.h) counts the battle's frames: animations go by it. */
extern u8 display_frame_count;          /* $98: counts all */
extern bool battle_one_tint;            /* $628A: the formation that is shown in one tint */
extern bool battle_held;                /* $E9EF: a scene has the display and the battle's rules do not run */
extern bool battle_opening;             /* $628C: the start is being shown */
extern bool running_forbidden;          /* $629A: nobody runs away: after a win, while the scene is emptied */
extern bool after_win_begun;            /* $628D: the scene after a won battle; no armour is drawn from then on */

/* Pads: `buttons` (input/pads.h). In battle .repeating is $04, .pressed $08, .bare $0A. */

/* ==== the command menu's state, as others ask for it: defined by menus ==== */

extern u8 menu_queue_place[MEMBERS];    /* $4001: each member's place in the line for the command menu */
enum { NOT_QUEUED = 0xFF };
extern u8 open_menu_member;             /* $62CA: whose command menu is open */
extern bool menu_open;                  /* $7BCA */
extern bool menu_close_asked;           /* $7BCB */
extern bool menus_forbidden;            /* $628B: none may be asked for or opened */
extern bool menu_open_forbidden;        /* $E9F1: those in line wait */
extern bool menu_controls_enemy[MEMBERS];       /* $62CC: the other kind of command menu: he controls a monster */
extern bool window_motion_fast;         /* $7B85: windows move three steps a frame. Defined by windows */

/* ==== sounds asked for: defined by party; the frame's work plays them, one a frame ==== */

typedef struct SoundAsks {
    bool menu_opens;                    /* $93 (windows) */
    bool hand_moves;                    /* $94 */
    bool refused;                       /* $95 */
    bool chosen;                        /* $96 */
    bool command_89;                    /* $97: sound command 0x89 (enemies) */
    bool command_2c;                    /* $6281: sound command 0x2C (anim_player) */
} SoundAsks;
extern SoundAsks sound_asks;
void BattleGfxAskSound(u8 effect, u8 pan);      /* a sound effect; pan 0 left to 255 right */

/* ==== chance ==== */

u8 BattleGfxRandom(void);               /* party: the display's own, apart from the battle's */

#endif
