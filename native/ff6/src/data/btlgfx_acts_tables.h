/*
 * btlgfx_acts_tables.h: what the battle commands look like: their poses and
 * animations, how items are thrown and used, how blows are warded off, the
 * steps of figures, the jump of a number. Made by tools/convert/btlgfx_acts.py.
 *
 * An animation's record is its place in the list of them (anim_player).
 */
#ifndef FF6_BTLGFX_ACTS_TABLES_H
#define FF6_BTLGFX_ACTS_TABLES_H

#include "battle/battle.h"
#include "data/battle_commands_tables.h"
#include "data/data.h"
#include "data/menu_items_tables.h"
#include "data/menu_shops_tables.h"

enum { NO_ANIMATION_RECORD = 0xFFFF };

/* ---- commands ---- */

/* The pose row a member takes when he begins the command. The commands behind are never his to begin. */
enum { COMMAND_POSES = 42 };
extern const u8 *command_poses;

/* The commands' own animations: records. */
enum { COMMAND_ANIMATIONS = 58 };
extern const u16 *command_animations;

extern const u16 *casting_glows;        /* 3: records of the glow before a spell: attack, effect or healing, summon */

enum { BATTLE_BACKGROUNDS = 56 };
extern const bool *background_kept_by_dance;    /* BATTLE_BACKGROUNDS: a dance does not change it */

/* ---- items ---- */

/* Records of the animations of the items from the first of them on. */
enum { FIRST_USED_ITEM = 0xE0, USED_ITEMS = 32 };
extern const u16 *item_animations;      /* USED_ITEMS; NO_ANIMATION_RECORD for none */

/* How an item is thrown and jumped with, by the item's number; NOTHING is the empty hand. */
typedef struct ItemLook {
    bool strikes;                       /* thrown, it is shown as a strike with it */
    u8 throw_animation, jump_animation; /* which of the throws and of the jumps among command_animations */
} ItemLook;
_Static_assert(sizeof(ItemLook) == 3, "ItemLook");
extern const ItemLook *item_looks;      /* ITEMS */

/* ---- figures ---- */

/* What a member wards a blow off with, by MemberFigure.blocker less 1. */
typedef struct Parry { u8 script, colours, sound; } Parry;
_Static_assert(sizeof(Parry) == 3, "Parry");
enum { PARRIES = 7 };
extern const Parry *parries;

/* Where those who step in front of a figure stand by it: [it looks right][the first of them,
   the second, the third]. */
enum { PROTECTORS = 3 };
typedef struct FigureStep { s16 x, y; } FigureStep;
_Static_assert(sizeof(FigureStep) == 4, "FigureStep");
extern const FigureStep (*protector_steps)[PROTECTORS];

/* Dots a member moves each frame when he changes his row: [SidesStand][member]. */
extern const s8 (*row_steps_back)[MEMBERS];
extern const s8 (*row_steps_front)[MEMBERS];

/* How the arena's one enemy stands, by the monster's number. */
typedef struct ArenaPlace {
    bool at_top;                        /* at the screen's upper edge */
    s8 step;                            /* else so far below the ground line */
} ArenaPlace;
_Static_assert(sizeof(ArenaPlace) == 2, "ArenaPlace");
extern const ArenaPlace *arena_places;  /* RIVALS */

/* ---- numbers ---- */

enum { NUMBER_JUMP_STEPS = 64 };
extern const u8 *number_jump;           /* a number's height over its figure's feet, step by step */

#endif
