/*
 * field_objects_tables.h: the tables of the map objects and of the characters'
 * levels, made by tools/convert/field_objects.py.
 */
#ifndef FF6_FIELD_OBJECTS_TABLES_H
#define FF6_FIELD_OBJECTS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- pictures of people and things ---- */

/* The pictures of every person and thing on the maps, one set after the other, and after them the tiles that all maps
   share for their objects (the vehicles among them). A set that is asked for a pose it does not have shows what comes
   after it. */
enum { OBJECT_TILES = 6752, COMMON_OBJECT_TILES_START = 6528, COMMON_OBJECT_TILES = 224 };
extern const Tile *object_tiles;

enum { PICTURE_SETS = 165 };
extern const u16 *object_picture_sets;  /* by a person's or thing's pictures: its first tile in object_tiles */

/* A pose of a person: three rows of two tiles, head first, counted from the set's first tile. The upper half shows the
   first two rows, the lower half the third. The poses from 64 on are the first 64 mirrored, but some walking ones keep
   or turn their legs against that, so each half says for itself whether it is mirrored. */
typedef struct Pose {
    u16 tiles[3][2];
    bool upper_mirrored, lower_mirrored;
} Pose;
_Static_assert(sizeof(Pose) == 14, "Pose");
enum { OBJECT_POSES = 128 };
extern const Pose *poses;

/* ---- which pose is shown ---- */

extern const u8 (*walk_pictures)[4];    /* on foot: by facing and step, a pose */
extern const u8 (*vehicle_pictures)[4]; /* the same for the rider of a chocobo or a walking armor */
extern const u8 *standing_pictures;     /* 4, by facing */
extern const u8 *clock_pictures;        /* 8: the first pose of an object that changes by the clock */

/* ---- vehicles ---- */

/* One of the 16 by 16 pieces a vehicle is put together from. */
typedef struct VehiclePiece {
    u16 tile;                           /* among the sprites' tiles */
    u8 palette, priority;
    bool hflip, vflip;
} VehiclePiece;
typedef struct VehicleQuarters { VehiclePiece upper_left, upper_right, lower_left, lower_right; } VehicleQuarters;
_Static_assert(sizeof(VehicleQuarters) == 24, "VehicleQuarters");

extern const VehicleQuarters (*armor_pictures)[4];      /* by facing and step */
extern const VehicleQuarters *raft_pictures;            /* 4, by facing */
extern const VehicleQuarters *chocobo_right_pictures;   /* 4, by step */
extern const VehicleQuarters *chocobo_left_pictures;
extern const s8 *chocobo_side_bob;                      /* 4, by step: dots the rider goes down, facing right or left */

/* A step of a chocobo seen from behind or from the front: one piece wide, with a small one that sways. */
typedef struct ChocoboStep {
    s8 sway_x, sway_y;                  /* the small piece, from the bird's own place */
    s8 rider_bob;
    VehiclePiece sway, upper, lower;
} ChocoboStep;
_Static_assert(sizeof(ChocoboStep) == 22, "ChocoboStep");
extern const ChocoboStep *chocobo_behind_steps, *chocobo_front_steps;   /* 4 each */

/* ---- movement ---- */

/* How an object goes in each of the sixteen directions; the first is DIRECTION_UP. */
typedef struct DirectionMove {
    s8 share_x, share_y;                /* 64 for full speed that way, 32 for half */
    u8 facing;
} DirectionMove;
_Static_assert(sizeof(DirectionMove) == 3, "DirectionMove");
extern const DirectionMove *direction_moves;
extern const u8 *object_speed_factors;  /* 10, by speed number; times a share this is 1/256 dots a frame */
extern const u8 (*jump_curves)[64];     /* the low and the high jump: dots off the ground, by the frames left */

/* ---- portraits ---- */

enum { PORTRAIT_SIDE = 5, PORTRAIT_TILES = PORTRAIT_SIDE * PORTRAIT_SIDE };
extern const u8 *portrait_tile_order;   /* by place, row by row: which of the portrait's tiles lies there */

/* ---- characters ---- */

/* What a character starts with. */
typedef struct CharacterStart {
    u8 hp, mp;
    u8 commands[4];
    u8 vigor, speed, stamina, magic_power;
    u8 attack, defence, magic_defence, evasion, magic_evasion;
    u8 gear[6];                         /* by GearPlace (system/game.h) */
    u8 run_factor;                      /* how well he runs away, 0 to 3 */
    bool hands_locked;                  /* what he holds cannot be changed in battle */
    s8 level_change;                    /* added to the average level when he joins */
} CharacterStart;
_Static_assert(sizeof(CharacterStart) == 24, "CharacterStart");
enum { CHARACTER_STARTS = 64 };
extern const CharacterStart *character_starts;

enum { CHARACTER_NAMES = 64 };
extern const u8 (*character_names)[6];

enum { LEVEL_GAINS = 98, SKILLS_BY_LEVEL = 8, SPELLS_BY_LEVEL = 16 };
extern const u8 *level_hp_gains;        /* by level less one: what the next level adds */
extern const u8 *level_mp_gains;
extern const u8 *sword_skill_levels;    /* 8, rising: the level that teaches each */
extern const u8 *blitz_levels;

typedef struct SpellAtLevel { u8 spell, level; } SpellAtLevel;
_Static_assert(sizeof(SpellAtLevel) == 2, "SpellAtLevel");
extern const SpellAtLevel *celes_spell_levels;  /* 16, by rising level */

#endif
