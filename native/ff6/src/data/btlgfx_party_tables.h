/*
 * btlgfx_party_tables.h: where the figures of a battle stand and how the party
 * looks in it: formations, the places a battle gives the party, poses, tiles and
 * colours of the members, signs, armour, the Blitzes' buttons. Made by
 * tools/convert/btlgfx_party.py.
 */
#ifndef FF6_BTLGFX_PARTY_TABLES_H
#define FF6_BTLGFX_PARTY_TABLES_H

#include "battle/battle.h"
#include "data/data.h"
#include "input/pads.h"
#include "video/picture.h"

/* ---- who stands where ---- */

/* A formation as it is shown. Its monsters' numbers are formation_records (data/battle_script_tables.h). */
enum { BATTLE_FORMATIONS = 645 };
typedef struct BattleFormation {
    u8 layout;                          /* 0 to 15: how the enemies' pictures share their tiles (enemies) */
    u8 enemies;                         /* a set of enemies: there from the beginning */
    u8 marked;                          /* a set of enemies: EnemyFigure.marked */
    struct { u8 x, y; } places[MONSTERS];       /* upper left corners */
} BattleFormation;
_Static_assert(sizeof(BattleFormation) == 15, "BattleFormation");
extern const BattleFormation *battle_formations;        /* BATTLE_FORMATIONS */

/* What some battles set up for the party: places, the song, and guests who fight along. An entry is for the character
   it names, wherever he stands, or with replaces_party for the party's place of the same number. */
enum { PARTY_BATTLES = 24, PARTY_BATTLE_GUESTS = 4 };
typedef struct PartyGuest {
    u8 character;                       /* NOTHING for none; without replaces_party the list ends there */
    bool comes_later;                   /* is out of sight until a scene brings him in */
    bool as_enemy;                      /* stands among the enemies, turned round */
    u8 picture, script;                 /* NOTHING for his own, and for none */
    bool has_place;                     /* the next two count; else he stands as the sides do */
    u16 ground_x;                       /* MemberFigure.ground_x */
    u16 y;                              /* and .y */
} PartyGuest;
_Static_assert(sizeof(PartyGuest) == 10, "PartyGuest");
typedef struct PartyBattle {
    bool replaces_party;
    bool nobody_listed;                 /* the party window stays empty */
    u8 background;                      /* NOTHING: the battle's own */
    u8 enemies_seen;                    /* a set of enemies: those who can be seen */
    u8 song;                            /* NOTHING: the usual choice */
    PartyGuest guests[PARTY_BATTLE_GUESTS];
} PartyBattle;
_Static_assert(sizeof(PartyBattle) == 46, "PartyBattle");
extern const PartyBattle *party_battles;        /* PARTY_BATTLES */

/* Rows by SidesStand; the fifth of the first is background 0x2C's. */
enum { SIDES_STANDS = 4, MEMBER_LINE_ROWS = 5 };
extern const u8 (*member_lines)[MEMBERS];       /* MEMBER_LINE_ROWS: where each member stands, down */
extern const bool (*member_mirrored)[MEMBERS];  /* SIDES_STANDS: whether he is mirrored */
extern const bool (*member_faces_right)[MEMBERS];       /* SIDES_STANDS */
extern const s16 (*member_ground_places)[MEMBERS];      /* SIDES_STANDS: his place across the ground */
extern const s16 (*back_row_steps)[MEMBERS];    /* SIDES_STANDS: added to it in the back row */

extern const bool *opening_scene_first;       /* 16, by BattleRecord.arrival: the opening's scene comes before the
                                                   monsters' arrival, not after it */
enum { BATTLE_SONGS = 9 };              /* the last is of the bonus content */
extern const u8 *battle_songs;          /* BATTLE_SONGS: by battle_record.song; SOUND_NO_SONG for none */
extern const s8 *shake_steps;           /* 17: scroll of the shaking screen, 16 steps and the first again; what is down
                                           takes the step after the one across */

/* ---- the members' pictures ---- */

/* A look: a character, or what he is changed into. */
enum { LOOKS = 24, LOOK_POSES = 32, LOOK_IMP = 15, LOOK_MORPH = 18 };
typedef struct PosePicture { Tile tiles[4][2]; } PosePicture;   /* 16 dots by 32 */
_Static_assert(sizeof(PosePicture) == 512, "PosePicture");
extern const PosePicture (*look_poses)[LOOK_POSES];     /* LOOKS */
extern const u8 *look_colour_set;       /* LOOKS: a set of look_colours (data/btlgfx_effects_tables.h) */

enum { POSE_ROWS = 39, POSE_STEPS = 4 };
extern const u8 (*member_pose_rows)[POSE_STEPS];        /* POSE_ROWS: poses a member goes through; row 0 is no row */

/* A sprite as part of a figure: where it is from the figure's place, and its look. */
typedef struct SpritePart {
    s8 x, y;
    u16 tile;                           /* as Sprite.tile */
    u8 palette;
    bool hflip, vflip;
} SpritePart;
_Static_assert(sizeof(SpritePart) == 8, "SpritePart");
/* The two sprites of a member: [mirrored + 2 * upside down][lying]. Tiles count from the member's own first. */
extern const SpritePart (*member_layouts)[2][2];        /* 4 */

/* What stands beside a figure: [1 for poses 0x14 and 0x44][StatusSign - 1]; no sign uses the seventh. */
enum { SIGN_PARTS = 7, SIGN_SHIFTS = 8 };
extern const SpritePart (*sign_parts)[SIGN_PARTS];      /* 2 */
extern const u16 *sign_mirror_shift;    /* SIGN_SHIFTS, by StatusSign: how far right a mirrored member's sign goes */

extern const s8 *float_heights;         /* 8: how far a floating member bobs above his place */

/* The block of tiles that is there in every battle. The names give a block's first tile. */
enum {
    SHARED_TILES_MOVING = 0,            /* 4 pictures of 32: SPRITE_TILES_MOVING, one after the other */
    SHARED_TILES_MOVING_EACH = 32,
    SHARED_TILES_NUMBERS = 128,         /* 32: digits and others; acts knows which */
    SHARED_TILES_COMMON = 160,          /* 32: SPRITE_TILES_ALWAYS */
    SHARED_TILES_MISS = 192,            /* the word for a miss (acts), and more digits behind it */
    SHARED_TILES = 256                  /* the record's $7F:A400 is tile 0, 32 bytes to a tile */
};
extern const Tile *shared_battle_tiles;         /* SHARED_TILES */

/* ---- the armour ---- */

enum { ARMOUR_PICTURES = 5 };
typedef struct ArmourPicture { Tile tiles[4][4]; } ArmourPicture;
_Static_assert(sizeof(ArmourPicture) == 1024, "ArmourPicture");
extern const ArmourPicture *armour_pictures;    /* ARMOUR_PICTURES */
extern const u8 (*armour_steps)[4];     /* 4, by MemberFigure.armour_walk: its four pictures in turn */
extern const SpritePart *armour_sprites;        /* MEMBERS */

/* ---- colours, 15-bit ---- */

extern const u16 (*party_shared_colours)[4];    /* MEMBERS: the last four of each member's palette */
extern const u16 *spare_palette_colours;        /* 12: for the palette of the party's empty place */
extern const u16 *petrify_colours, *freeze_colours;     /* 11 each, from the second of a member's palette on */
typedef enum { SKIN_POISON, SKIN_ZOMBIE, SKIN_BERSERK, SKIN_COLOURS } SkinColour;
extern const u16 (*status_skin_colours)[2];     /* SKIN_COLOURS */
typedef enum {
    GLOW_REFLECT, GLOW_SAFE, GLOW_SHELL, GLOW_HASTE, GLOW_SLOW, GLOW_CHANGE, GLOW_NONE, GLOW_STOP, GLOWS
} Glow;
extern const u16 *glow_colours;         /* GLOWS: what an outline glows in */
extern const u8 *glow_member_step;      /* MEMBERS: sets the four members' glow apart */

/* ---- the Blitzes ---- */

enum { BLITZES = 8, BLITZ_PRESSES = 10, BLITZ_CODES = 15 };
typedef struct Blitz {
    u8 presses[BLITZ_PRESSES];          /* rows of blitz_buttons; 0 behind the last */
    u8 count;                           /* with the one that ends it */
} Blitz;
_Static_assert(sizeof(Blitz) == 11, "Blitz");
extern const Blitz *blitzes;            /* BLITZES */
/* What counts as each press, any of the buttons: 1 and 2 are A and B, then X, Y, L, R, then the directions round from
   down and left by down, right and up to left. */
extern const Buttons *blitz_buttons;    /* BLITZ_CODES */

#endif
