/* parts.h: what the parts of the conversion work with.
 *
 * A place is written as the game's own number, bank and address together (0xC46AC0); ver picks between the places of
 * the two versions. One under 0xC00000 is a place in the Game Boy Advance version's cartridge, whose tables are mostly
 * as they were in the original: so what reads the one reads the other too. Memory lasts to the end of the conversion.
 * Whatever goes wrong ends it (fail). */
#ifndef CONVERT_PARTS_H
#define CONVERT_PARTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define COUNT(array) (sizeof (array) / sizeof (array)[0])

/* ---- the cartridge ---- */

extern bool g_japanese;

static inline uint32_t ver(uint32_t us, uint32_t japanese)
{
    return g_japanese ? japanese : us;
}

void read_from(bool japanese);                  /* whose cartridges are read from now on; ver's choice goes with it */
bool has_advance(void);                         /* whether those of the Game Boy Advance version are there */

const uint8_t *rom_at(uint32_t place, size_t size);
uint8_t rom8(uint32_t place);
uint16_t rom16(uint32_t place);
uint32_t rom24(uint32_t place);
uint32_t rom32(uint32_t place);
int8_t rom8s(uint32_t place);
int16_t rom16s(uint32_t place);

/* A number at a place in unpacked data. */
static inline uint16_t word_at(const uint8_t *data, size_t at)
{
    return (uint16_t)(data[at] | data[at + 1] << 8);
}

/* A number of so many bits in a run of bytes, lowest bit first. */
uint32_t bits_at(const uint8_t *data, int first, int width);

/* ---- what the native game leaves out ---- */

/* The Sprint Shoes, as native/ff6/tools/convert/left_out.py has it: the party dashes while a button is held. */
enum {
    ITEM_SPRINT_SHOES = 0xE6, NO_ITEM = 0xFF,
    SHOES_MONEY = 15                    /* hundreds: their price, which their chest has in their place */
};

/* ---- bytes put one after the other ---- */

typedef struct Bytes {
    uint8_t *data;
    size_t size, room;
} Bytes;

void *memory(size_t size);                      /* zeros */
void put8(Bytes *bytes, int value);
void put16(Bytes *bytes, int value);
void put32(Bytes *bytes, uint32_t value);
void put(Bytes *bytes, const void *data, size_t size);
void put_rom(Bytes *bytes, uint32_t place, size_t size);
void put_zeros(Bytes *bytes, size_t size);

/* A packed block unpacked; the second takes its place from the pointer at a place. */
Bytes unpack(uint32_t place);
Bytes unpack_from(uint32_t pointer);
Bytes unpack_sized(uint32_t place, size_t size);        /* it must be this long */

/* Tiles of 1 to 4 bit planes as a byte a dot, and a map's cell from the cartridge's 16 bits. */
void put_tiles(Bytes *bytes, const uint8_t *data, size_t size, int planes);
void put_rom_tiles(Bytes *bytes, uint32_t place, size_t size, int planes);
void put_cell(Bytes *bytes, int word);
void put_rom_cells(Bytes *bytes, uint32_t place, size_t count);

/* ---- numbers found again ---- */

/* From a run of bytes to a number, for what many share. */
typedef struct Found {
    struct FoundEntry *entries;
    size_t count, room;
} Found;

int *found(Found *found, const void *key, size_t key_size, int number_if_new);
int *found_number(Found *found, uint32_t key, int number_if_new);

/* ---- the sections of game.dat ---- */

void pack(const char *name, const void *data, size_t size, size_t element);
void pack_bytes(const char *name, const Bytes *bytes, size_t element);
void pack_rom(const char *name, uint32_t place, size_t count, size_t element);

/* Blocks of different lengths. */
typedef struct Blocks {
    Bytes starts, data;
} Blocks;

void block_ends(Blocks *blocks);                /* what has been put into data since the last one is a block */
void pack_blocks(const char *name, Blocks *blocks);
Bytes block_of(const Blocks *blocks, size_t number);
size_t blocks_count(const Blocks *blocks);

/* ---- sections that are there, changed (convert_bonus) ---- */

void pack_into(bool japanese);                  /* which version's they are, and where new ones go */
Bytes section(const char *name);                /* a copy of what it has */
size_t section_element(const char *name);
size_t section_count(const char *name);
void section_change(const char *name, const Bytes *bytes);
void section_add(const char *name, const Bytes *bytes);                 /* more behind what it has */
void section_put(const char *name, size_t number, const Bytes *bytes);  /* others from an element on */
void section_widen(const char *name, const Bytes *bytes, size_t element);
Blocks section_blocks(const char *name);
void section_change_blocks(const char *name, Blocks *blocks);
void sections_same_begin(void);                 /* remembers which are the same in both versions */
void sections_same_end(void);                   /* those are so again: the Japanese ones as the English */

_Noreturn void fail(const char *format, ...);

/* ---- the parts ---- */

void convert_field_map(void);
void convert_field_objects(void);
void convert_field_events(void);
void convert_field_frame(void);
void convert_world_flight(void);
void convert_world_rides(void);
void convert_world_ground(void);
void convert_battle_rules(void);
void convert_battle_commands(void);
void convert_battle_script(void);
void convert_battle_flow(void);
void convert_btlgfx_anim_player(void);
void convert_btlgfx_anim_slots(void);
void convert_btlgfx_anim_screen(void);
void convert_btlgfx_acts(void);
void convert_btlgfx_effects(void);
void convert_btlgfx_enemies(void);
void convert_btlgfx_party(void);
void convert_btlgfx_menus(void);
void convert_btlgfx_targets(void);
void convert_btlgfx_windows(void);
void convert_ending_figures(void);
void convert_ending_scenes(void);
void convert_menu_core(void);
void convert_menu_items(void);
void convert_menu_gear(void);
void convert_menu_shops(void);
void convert_menu_party(void);
void convert_cutscene(void);
void convert_sound(void);

/* Behind all of them, once for both versions: the bonus content, or empty room for it. */
void convert_bonus(void);

#endif
