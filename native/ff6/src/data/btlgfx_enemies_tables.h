/*
 * btlgfx_enemies_tables.h: the enemies' pictures and where a formation puts
 * them, the ways they come and go, the battle's backgrounds and its scenes.
 * Made by tools/convert/btlgfx_enemies.py.
 */
#ifndef FF6_BTLGFX_ENEMIES_TABLES_H
#define FF6_BTLGFX_ENEMIES_TABLES_H

#include "battle/battle.h"
#include "data/battle_script_tables.h"
#include "data/btlgfx_acts_tables.h"
#include "data/data.h"
#include "video/picture.h"

/* ---- the enemies' pictures ---- */

/* The room where pictures are put together, and that of the sprites' tiles: 16 by 16 tiles. */
enum { ENEMY_WORK_SIDE = 16, ENEMY_WORK_TILES = 256 };

/* By a monster's number; behind the original's monsters come the espers and other figures, and then the new monsters of
   the bonus content. Only the tiles with something in them are there, row by row from the top. */
enum { ENEMY_PICTURES = 542, PICTURE_IMP = 414, MONSTER_FROM_BACKGROUND = 0x106 };
static inline u16 picture_of_monster(u16 monster)
{
    enum { FIRST_NEW_MONSTER = 384, FIRST_NEW_PICTURE = 416 };

    return monster < FIRST_NEW_MONSTER ? monster : (u16)(monster - FIRST_NEW_MONSTER + FIRST_NEW_PICTURE);
}
typedef struct EnemyPicture {
    u32 first_tile;                     /* in enemy_picture_tiles */
    u16 colours;                        /* the first of two sets of enemy_palette_colours (anim_screen) */
    u8 width, height;                   /* in tiles */
    u16 rows[ENEMY_WORK_SIDE];          /* a bit for each tile that is there, bit 0 the leftmost */
} EnemyPicture;
_Static_assert(sizeof(EnemyPicture) == 40, "EnemyPicture");
extern const EnemyPicture *enemy_pictures;      /* ENEMY_PICTURES */
extern const Tile *enemy_picture_tiles;
extern const u8 *monster_foot_offsets;  /* MONSTER_KINDS: EnemyFigure.foot_offset */
extern const Tile *background_enemy_tiles;      /* ENEMY_WORK_TILES: the picture of MONSTER_FROM_BACKGROUND */
extern const u16 *fallen_enemy_colours; /* 16 */

/* How the six enemies of a formation share the room, by BattleFormation.layout. */
enum { FORMATION_LAYOUTS = 13 };
typedef struct EnemyRoom {
    u8 column, row;                     /* of the upper left tile */
    u8 width, height;                   /* the picture's largest size */
    u16 blocks;                         /* the blocks of 4 by 4 tiles his sprites show, bit 0 first, four to a row */
} EnemyRoom;
_Static_assert(sizeof(EnemyRoom) == 6, "EnemyRoom");
extern const EnemyRoom (*enemy_rooms)[MONSTERS];        /* FORMATION_LAYOUTS */

/* What goes of each dot in a step of the crumbling: the part of its colour's number that has these bits. */
enum { CRUMBLE_STAGES = 24 };
extern const Tile *crumble_patterns;    /* CRUMBLE_STAGES */
extern const u8 *crumble_tremble;       /* 8: sideways steps while an enemy crumbles */

/* ---- how they come and go ---- */

typedef enum { MOTION_NONE, MOTION_ON_LEAVING, MOTION_ON_COMING, MOTION_ON_PARTY } MotionOn;
typedef struct EnemyMotion {
    u8 on;                              /* MotionOn: who is animated */
    bool keeps_hidden;                  /* whoever was hidden before stays so */
    u16 attack;                         /* the attack whose animation it is: a record of acts' attack data */
} EnemyMotion;
_Static_assert(sizeof(EnemyMotion) == 4, "EnemyMotion");
enum { ENEMY_WAYS = 18, WAY_FLICKER = 0x0D, WAY_KEEPS_PICTURES = 0x0E, WAY_AT_ONCE = 0x11 };
enum { WAY_FLIES_PAST = ENEMY_WAYS };     /* the Espers', who also come flying (enemy_leave_and_come.c) */
extern const EnemyMotion *enemies_leave;        /* ENEMY_WAYS */
extern const EnemyMotion *enemies_come; /* ENEMY_WAYS: when nobody leaves */
enum { ENEMY_EFFECTS = 14, ENEMY_EFFECT_SOUND = 9 };
extern const EnemyMotion *enemy_effects;        /* ENEMY_EFFECTS; the one of number ENEMY_EFFECT_SOUND is not used */

enum { FLICKER_TURNS = 32 };
extern const u8 *flicker_waits_old, *flicker_waits_new; /* FLICKER_TURNS: frames each set of enemies is shown in turn */

/* ---- backgrounds ---- */

enum { BACKGROUND_SIDE = 32, BACKGROUND_COLOURS = 48 };
typedef struct BackgroundTiles { u16 first, count; } BackgroundTiles;   /* in background_tiles; count 0 for none */
typedef struct BattleBackground {
    BackgroundTiles sets[3];            /* to TILES_GROUND, 128 tiles behind it, and TILES_GROUND_3 */
    u8 maps[2];                         /* background_maps: the left and the right half */
    u8 colours;                         /* background_colours */
    bool waves;
} BattleBackground;
_Static_assert(sizeof(BattleBackground) == 16, "BattleBackground");
extern const BattleBackground *battle_backgrounds;      /* BATTLE_BACKGROUNDS */
extern const Tile *background_tiles;
extern const Cell (*background_maps)[BACKGROUND_SIDE * BACKGROUND_SIDE];
extern const u16 (*background_colours)[BACKGROUND_COLOURS];
extern const u16 (*animation_background_colours)[BACKGROUND_COLOURS];   /* 2: what an animation gives the background */

/* ---- scenes ---- */

typedef enum {
    SCENE_END,
    SCENE_MESSAGE, SCENE_DIALOGUE,      /* number: the text */
    SCENE_OPEN_DIALOGUE, SCENE_CLOSE_DIALOGUE,
    SCENE_READY,                        /* for animations */
    SCENE_PLAY,                         /* those that have been started, to their end */
    SCENE_MEMBER_ANIMATION,             /* who: the character; number: the script */
    SCENE_ENEMY_ANIMATION,              /* who: the enemy */
    SCENE_PARTY_ANIMATION,              /* number: a row of scene_party_scripts */
    SCENE_ATTACK,                       /* who: the character who acts; aim; number: the attack, as EnemyMotion's */
    SCENE_SHOW_CHARACTER, SCENE_LIST_CHARACTER,     /* who, goes */
    SCENE_SONG                          /* number: the song, or 0 to break off the one that plays */
} SceneStepKind;
/* SceneStep.aim: with SCENE_AIM_SELF set he himself, SCENE_AIM_BY_ENEMY the first enemy at him; else a set of
   enemies. */
enum { SCENE_AIM_SELF = 0x80, SCENE_AIM_BY_ENEMY = 0xFF };
typedef struct SceneStep {
    u8 kind;                            /* SceneStepKind */
    u8 group;                           /* of animation threads: that of the figure of this number */
    u8 who;
    bool goes;
    u8 aim;
    u16 number;                         /* a script's is its place in the animations' scripts (anim_player) */
} SceneStep;
_Static_assert(sizeof(SceneStep) == 8, "SceneStep");
enum { BATTLE_SCENES = 64 };
extern const u16 *battle_scenes;        /* BATTLE_SCENES: the first step of each */
extern const SceneStep *scene_steps;    /* each scene ends with SCENE_END */
enum { SCENE_LOOKS = 24, SCENE_LOOK_ARMOUR = 22, SCENE_LOOK_DOWN = 23 };
extern const u16 (*scene_party_scripts)[SCENE_LOOKS];   /* by a member's picture, and the last two */

#endif
