/*
 * data.h: the game's own data. assets/us/game.dat or assets/jp/game.dat is made from the player's
 * cartridge by tools/convert.py: every table as an array of numbers or of
 * the struct the game reads it as, every packed picture, map and layout
 * unpacked. It is read once, at the start.
 *
 * Each part of the game has its tables in data/<part>_tables.{h,c}: a typed,
 * constant pointer for each table, bound to its section by name. Game code reads
 * `monster_records[n].hit_points`; it never sees a section, an offset in the
 * file, or a place in the cartridge.
 *
 * Data that points into other data (a script's jump, a list of texts) holds an
 * index or an offset into the section it points into, worked out by the
 * converter.
 */
#ifndef FF6_DATA_H
#define FF6_DATA_H

#include "system/types.h"

/* A run of bytes of its own length: a script, a text, a picture. */
typedef struct Bytes { const u8 *at; u32 size; } Bytes;

/* A section of blocks of different lengths, one after the other. */
typedef struct BlockSet { const u32 *starts; const u8 *bytes; u32 count; } BlockSet;
static inline Bytes block(const BlockSet *set, u32 n)
{
    return (Bytes){ set->bytes + set->starts[n], set->starts[n + 1] - set->starts[n] };
}

void data_load(void);           /* at the start; ends the run with a message when game.dat is missing or another version's */

/* ---- for the quick save (system/state.h) ---- */

u32 data_size(void);
const u8 *data_at(u32 place);   /* by bytes from the data's start */
bool data_holds(const u8 *at, u32 *place);      /* whether a pointer leads into the data, or to its end, and where to */
u32 data_print(void);           /* a number of all its bytes: another for other data */

/* For data/<part>_tables.c alone. The section must hold exactly `count` elements of `size` bytes (count 0: any number, given
   back in *found when it is not NULL); anything else ends the run with the section's name. */
const void *data_section(const char *name, size_t size, u32 count, u32 *found);
BlockSet data_blocks(const char *name, u32 count);
#define DATA_BIND(pointer, name, count) ((pointer) = data_section((name), sizeof *(pointer), (count), NULL))

/* Each part's binding, called by data_load. */
void data_bind_field_map(void);
void data_bind_field_objects(void);
void data_bind_field_events(void);
void data_bind_field_frame(void);
void data_bind_world_flight(void);
void data_bind_world_rides(void);
void data_bind_world_ground(void);
void data_bind_battle_rules(void);
void data_bind_battle_commands(void);
void data_bind_battle_script(void);
void data_bind_battle_flow(void);
void data_bind_btlgfx_anim_player(void);
void data_bind_btlgfx_anim_slots(void);
void data_bind_btlgfx_anim_screen(void);
void data_bind_btlgfx_acts(void);
void data_bind_btlgfx_effects(void);
void data_bind_btlgfx_enemies(void);
void data_bind_btlgfx_party(void);
void data_bind_btlgfx_menus(void);
void data_bind_btlgfx_targets(void);
void data_bind_btlgfx_windows(void);
void data_bind_ending_figures(void);
void data_bind_ending_scenes(void);
void data_bind_menu_core(void);
void data_bind_menu_items(void);
void data_bind_menu_gear(void);
void data_bind_menu_shops(void);
void data_bind_menu_party(void);
void data_bind_cutscene(void);
void data_bind_sound(void);

#endif
