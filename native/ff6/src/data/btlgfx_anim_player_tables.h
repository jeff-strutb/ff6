/*
 * btlgfx_anim_player_tables.h: the battle's animations: which spell, skill, item
 * or weapon has which, their scripts, frames and tiles. Made by
 * tools/convert/btlgfx_anim_player.py.
 */
#ifndef FF6_BTLGFX_ANIM_PLAYER_TABLES_H
#define FF6_BTLGFX_ANIM_PLAYER_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* The animation of a spell, a skill or an item: up to four at a time, each a number of anim_pictures. */
enum { FIRST_NEW_RECORD = 406, ANIMATION_RECORDS = 417, ANIMATION_NONE = 0xFFFF };
typedef struct AnimationRecord {
    u16 sprites;                        /* as sprites, on each target; ANIMATION_NONE */
    u16 layer_1, layer_3;               /* on a layer, one for all */
    u16 extra;                          /* sprites once more, on who acts; its tiles are those of `sprites` */
    bool sprites_start;                 /* off: there are none, or their tiles are only made ready for `extra` */
    bool layer_1_starts, layer_3_starts;        /* off: there is none, or it is only made ready for the screen effect */
    bool extra_on_screen;               /* `extra` belongs to the whole screen */
    u8 sprite_colours, layer_1_colours, layer_3_colours;        /* sets of animation_colours */
    u8 sound;
    u8 screen_effect;                   /* 0 to 126 (effects) */
    bool enemies_on_layers;             /* the layers are made ready with the enemies drawn on them */
    u8 target_pause;                    /* frames from the start on one target to that on the next */
} AnimationRecord;
_Static_assert(sizeof(AnimationRecord) == 20, "AnimationRecord");
extern const AnimationRecord *animation_records;        /* ANIMATION_RECORDS: spells first, by number, and
                                                           from FIRST_NEW_RECORD on the attacks from 256 on */

enum { WEAPON_ANIMATIONS = 106, WEAPON_ANIMATIONS_SECOND = 35, FIRST_NEW_WEAPON_ROW = 93 };
typedef struct WeaponAnimation {
    u16 hit;                            /* the animation at who is struck: on layer 1, or by hit_on_figure as sprites */
    u16 sprites[2];                     /* the swing: seen from one side and the other */
    u8 sprite_colours, layer_colours;   /* sets of animation_colours */
    u8 effect;                          /* 0 to 4: what it needs of the screen (acts) */
    bool hit_on_figure;
    u8 sound;
} WeaponAnimation;
_Static_assert(sizeof(WeaponAnimation) == 12, "WeaponAnimation");
extern const WeaponAnimation *weapon_animations;        /* WEAPON_ANIMATIONS */
extern const WeaponAnimation *weapon_animations_second; /* WEAPON_ANIMATIONS_SECOND: the other set, by acts' choice */

/* An animation: its script, its pictures and their tiles. */
enum { ANIMATIONS = 676 };
typedef struct FrameSize { u8 width, height; } FrameSize;       /* in tiles of 16 dots */
typedef struct AnimPictures {
    u32 tiles;                          /* where its list of tiles begins in anim_tile_list */
    u32 layer_3_tiles;                  /* the same when it is drawn on layer 3 */
    u16 script;                         /* where its script begins in anim_scripts */
    u16 first_frame;                    /* of anim_frame_parts.starts */
    u8 frames;
    FrameSize size;
} AnimPictures;
_Static_assert(sizeof(AnimPictures) == 16, "AnimPictures");
extern const AnimPictures *anim_pictures;       /* ANIMATIONS */

/* The scripts of animations and of the battle's scenes. A script begins with two bytes of head: in the upper half of
   the first how many frames each picture stays, less one; in the top three bits of the second where at a figure the
   picture belongs. Jumps in them are offsets from the start of all. */
enum { ANIM_SCRIPT_BYTES = 0x10000 };
extern const u8 *anim_scripts;          /* ANIM_SCRIPT_BYTES */

/* The parts of a frame, each 16 dots square: frame n has those from anim_frame_starts[n] to where the next begin. */
enum { ANIM_FRAMES_ALL = 3025 };
typedef struct FramePart {
    u8 column, row;                     /* 0 to 15 */
    u8 tile;                            /* of the animation's own, 16 to a row: the upper left of the four */
    bool hflip, vflip;
} FramePart;
_Static_assert(sizeof(FramePart) == 5, "FramePart");
extern const u32 *anim_frame_starts;    /* ANIM_FRAMES_ALL + 1 */
extern const FramePart *anim_frame_parts;

/* The tiles of an animation, in order, each one of anim_tiles, turned or not. Those of 16 colours use the first 8. */
typedef struct TileUse {
    u16 tile;
    bool hflip, vflip;
} TileUse;
_Static_assert(sizeof(TileUse) == 4, "TileUse");
extern const TileUse *anim_tile_list;
extern const Tile *anim_tiles;

/* Sprite animations that attacks need besides their own: a spell the first and the last, a weapon all but the first. */
enum { SHARED_ANIMATIONS = 7 };
typedef struct SharedFrames {
    u16 number;                         /* of anim_pictures */
    u8 plain, mirrored;                 /* the first of anim_frames[0] and [1] they become */
} SharedFrames;
_Static_assert(sizeof(SharedFrames) == 4, "SharedFrames");
extern const SharedFrames *shared_frames;       /* SHARED_ANIMATIONS */

enum { SHORT_COLOURS = 7 };
extern const u16 (*short_colours)[8];   /* SHORT_COLOURS: for the upper half of the sprites' palette */

#endif
