/* bonus_animations.c: the bonus content's battle animations: their pictures, frames and scripts, and what a summoned
 * one shows on layer 1 behind itself. */
#include <string.h>

#include "bonus_parts.h"

#define DOTS 64                 /* bytes of a decoded tile */

/* the first new ones, and how many there are then of the pictures */
enum { NEW_PICTURES = 650, PICTURES = 675, NEW_WEAPONS = 15 };

#define HEADERS 0x63E81B                /* of each animation's pictures, six bytes each */
#define FRAME_PLACES 0x67EED2
#define FRAME_PARTS 0x670000
#define LAST_FRAME_PARTS (16 * 6)       /* nothing says where the last one ends */
#define WEAPON_RECORDS 0xBF7B8
#define WEAPON_BYTES 8

/* Lists of tiles, of eight colours and of four; a list's number is counted in so many bytes, and so many tiles are
 * taken from one at most. */
#define LISTS 0x750000
#define ART 0x650858
#define LISTS_4 0x64C244
#define ART_4 0x640F04
#define LIST_BYTES 64
#define LONGEST_LIST 160
#define TILE_BYTES 32

/* Animation records: of the three spells, and of the summoned ones' eight acts. */
#define SPELL_RECORDS 0x98D4A
#define SUMMON_RECORDS 0x9A37F
enum { SPELLS = 3, SUMMONS = 8, RECORDS = SPELLS + SUMMONS, RECORD_THERE = 15, RECORD_BYTES = 14 };
enum { EFFECT_AT = 10, OWN_EFFECT = 0x80, NO_EFFECT = 0x0D };   /* screen effects of the summoned ones' own; here they
                                                                 * go by the pictures */

/* The scripts: a stretch with the new ones, and two that they call. */
#define SCRIPTS 0x620000
#define SCRIPT_PLACES 0x6207B2
#define OLD_SCRIPT_BYTES 0xCF50
static const struct { uint32_t start, end; } STRETCHES[] = { { 0x33EA, 0x4143 }, { 0x7135, 0x719B } };

/* The commands that a place is written after; behind MORE, others that several are. The command that jumps by the blow
 * of an attack has the number of its last place behind it there. Here it is the original's, which has none, and the
 * new scripts have one of their own with that number in it. */
enum {
    CALL = 0xFA, JUMP = 0xBF, JUMP_BY_BLOW = 0xC5, MORE = 0x80,
    SOME_PLACES_1 = 0x2D, SOME_PLACES_2 = 0x32, SOME_PLACES_3 = 0x9B, BLOW_COMMANDS = 0xA0
};
/* There layer 3 is mixed with what is under it; here with it, from the sub screen. */
static const uint8_t WATERFALL_THERE[] = { 0xD4, 0x02, 0x04, 0x12, 0x80, 0x8D, 0x67 };
static const uint8_t WATERFALL[] = { 0xD4, 0x02, 0x12, 0x04, 0x80, 0x3E, 0x13 };

/* In the order of the game's SummonTiles: sheets for sprites, and pictures of layer 1 that are records like the
 * enemies' ones. */
static const uint32_t SHEETS[] = { 0x6F9866, 0x6FB8A6, 0x6FC8C6 };
static const uint32_t BACKS[] = { 415, 76, 417, 418, 419, 416 };
enum { SHEET_TILES = 128, BACK_ROWS = 12, BACK_SIDE = 16, COLOURS_BYTES = 32 };
#define WATERFALL_SHEET 0x6FA886
#define WATERFALL_COLOURS 0x6FB886
static const uint32_t SHEET_COLOURS[] = { 0x6FD8C6, 0x6FC8A6, 0x6FA866 };   /* in the order of SummonColours */
enum { TILE_BLOCKS = COUNT(SHEETS) + COUNT(BACKS) + 1, COLOUR_SETS = COUNT(BACKS) + COUNT(SHEET_COLOURS) + 2 };

void add_empty_summons(void)
{
    Blocks tiles = { 0 };
    Bytes colours = { 0 };
    for (int n = 0; n < TILE_BLOCKS; n++) {
        block_ends(&tiles);
    }
    put_zeros(&colours, COLOUR_SETS * COLOURS_BYTES);
    pack_blocks("summon_tiles", &tiles);
    pack_bytes("summon_colours", &colours, COLOURS_BYTES);
}

/* ---- the scripts ---- */

#define NOT_MOVED 0xFFFFFFFFu

/* Where a script or a part of one is behind the original's, or NOT_MOVED for none of the new. */
static uint32_t moved(uint32_t place)
{
    uint32_t at = OLD_SCRIPT_BYTES;
    for (size_t n = 0; n < COUNT(STRETCHES); n++) {
        if (place >= STRETCHES[n].start && place < STRETCHES[n].end) {
            return at + place - STRETCHES[n].start;
        }
        at += STRETCHES[n].end - STRETCHES[n].start;
    }
    return NOT_MOVED;
}

static bool is_place(const Bytes *script, size_t at)
{
    return at + 2 <= script->size && moved(word_at(script->data, at)) != NOT_MOVED;
}

/* Changes a place written there, if it is one of the new scripts'. */
static bool move(Bytes *script, size_t at)
{
    if (!is_place(script, at)) {
        return false;
    }
    uint32_t to = moved(word_at(script->data, at));
    script->data[at] = (uint8_t)to;
    script->data[at + 1] = (uint8_t)(to >> 8);
    return true;
}

static void move_places(Bytes *script)
{
    for (size_t at = 0; at + 2 < script->size; ) {
        int command = script->data[at], second = script->data[at + 1], places = 0;
        if ((command == CALL || command == JUMP) && move(script, at + 1)) {
            at += 3;
            continue;
        }
        if (command == MORE
            && (second == SOME_PLACES_1 || second == SOME_PLACES_2 || second == SOME_PLACES_3)) {
            for (at += 2; move(script, at); at += 2) {
            }
            continue;
        }
        while (command == JUMP_BY_BLOW && places <= second && is_place(script, at + 2 + 2 * (size_t)places)) {
            places++;
        }
        if (command != JUMP_BY_BLOW || places <= second) {
            at++;
            continue;
        }
        script->data[at] = MORE;
        script->data[at + 1] = (uint8_t)(BLOW_COMMANDS + second);
        for (at += 2; places > 0; places--, at += 2) {
            move(script, at);
        }
    }
}

static void add_scripts(void)
{
    Bytes all = { 0 };
    int waterfalls = 0;
    for (size_t n = 0; n < COUNT(STRETCHES); n++) {
        Bytes script = { 0 };
        put_rom(&script, SCRIPTS + STRETCHES[n].start, STRETCHES[n].end - STRETCHES[n].start);
        move_places(&script);
        put(&all, script.data, script.size);
    }
    for (size_t at = 0; at + sizeof WATERFALL <= all.size; at++) {
        if (memcmp(all.data + at, WATERFALL_THERE, sizeof WATERFALL) == 0) {
            memcpy(all.data + at, WATERFALL, sizeof WATERFALL);
            waterfalls++;
        }
    }
    if (waterfalls != 1) {
        fail("the waterfall is not where it was");
    }
    section_add("anim_scripts", &all);
}

/* ---- the pictures ---- */

/* The record of a new spell's or a summoned one's animation, in the order of the attacks. */
static void read_record(uint8_t record[RECORD_BYTES], uint32_t number)
{
    uint32_t place = number < SPELLS ? SPELL_RECORDS + number * RECORD_THERE
                                     : SUMMON_RECORDS + (number - SPELLS) * RECORD_THERE;
    memcpy(record, rom_at(place, RECORD_BYTES), RECORD_BYTES);
    if (record[EFFECT_AT] >= OWN_EFFECT) {
        record[EFFECT_AT] = NO_EFFECT;
    }
}

/* Whether an animation of so many pictures is one that a new record has on layer 3. */
static bool on_layer_3(uint32_t pictures)
{
    for (uint32_t n = 0; n < RECORDS; n++) {
        uint8_t record[RECORD_BYTES];
        read_record(record, n);
        uint32_t number = word_at(record, 4);
        if ((number == 0xFFFF ? number : number & 0x7FFF) == pictures) {
            return true;
        }
    }
    return false;
}

/* The lists of tiles that are in use, and those tiles, each once; both go behind the section's own. */
typedef struct Lists {
    Found starts, tiles;
    Bytes uses, art;
    int first_use, first_tile;
} Lists;

/* Where in the uses a list begins. */
static uint32_t list_start(Lists *lists, uint32_t number, bool four_colours)
{
    uint32_t place = (four_colours ? LISTS_4 : LISTS) + number * LIST_BYTES;
    int fresh = (int)(lists->uses.size / 4), start = *found_number(&lists->starts, place, fresh);
    for (uint32_t n = 0; start == fresh && n < LONGEST_LIST; n++) {
        uint32_t word = rom16(place + n * 2), tile = (four_colours ? ART_4 : ART) + (word & 0x3FFF) * TILE_BYTES;
        int new_tile = (int)(lists->art.size / DOTS), at = *found_number(&lists->tiles, tile, new_tile);
        if (at == new_tile) {
            put_dots(&lists->art, tile, TILE_BYTES);
        }
        put16(&lists->uses, lists->first_tile + at);
        put8(&lists->uses, word >> 14 & 1);
        put8(&lists->uses, word >> 15);
    }
    return (uint32_t)(lists->first_use + start);
}

/* The new AnimPictures' tiles go behind what the language has. */
static Bytes add_pictures(void)
{
    Lists lists = {
        .first_use = (int)section_count("anim_tile_list"), .first_tile = (int)section_count("anim_tiles")
    };
    Bytes out = { 0 };
    for (uint32_t n = NEW_PICTURES; n < PICTURES; n++) {
        const uint8_t *header = rom_at(HEADERS + n * 6, 6);
        uint32_t number = header[1] | (header[0] >> 6 & 1u) << 8;
        uint32_t list = list_start(&lists, number, header[0] >> 7), script = moved(rom16(SCRIPT_PLACES + n * 2));
        put32(&out, list);
        put32(&out, on_layer_3(n) ? list_start(&lists, number, true) : 0);
        put16(&out, (int)script);
        put(&out, header + 2, 2);
        put8(&out, header[0] & 0x3F);
        put(&out, header + 4, 2);
        put8(&out, 0);
        if (script == NOT_MOVED) {
            fail("an animation's script is not among the new ones");
        }
    }
    section_add("anim_tile_list", &lists.uses);
    section_add("anim_tiles", &lists.art);
    return out;
}

void add_animation_pictures(void)
{
    add_pictures();
}

static void add_frames(void)
{
    enum { NEW = FRAMES - NEW_FRAMES };
    Bytes parts = { 0 }, starts = { 0 };
    size_t before = section_count("anim_frame_parts");
    for (uint32_t n = 0; n < NEW; n++) {
        uint32_t start = rom16(FRAME_PLACES + n * 2);
        put_frame_parts(&parts, FRAME_PARTS, start,
                        n + 1 < NEW ? rom16(FRAME_PLACES + n * 2 + 2) : start + 2 * LAST_FRAME_PARTS);
        put32(&starts, (uint32_t)(before + parts.size / 5));
    }
    section_add("anim_frame_starts", &starts);
    section_add("anim_frame_parts", &parts);
}

/* ---- the summoned ones' own ---- */

/* A picture on layer 1: its tiles in rows of sixteen, each where it is seen. */
static void put_back(Blocks *tiles, const Picture *picture)
{
    size_t taken = 0;
    for (int row = 0; row < BACK_ROWS; row++) {
        for (int column = 0; column < BACK_SIDE; column++) {
            if (picture->rows[row] >> column & 1) {
                put(&tiles->data, picture->art.data + taken, DOTS);
                taken += DOTS;
            } else {
                put_zeros(&tiles->data, DOTS);
            }
        }
    }
    block_ends(tiles);
}

static int part_of(int colour, int part)        /* red, green or blue */
{
    return colour >> 5 * part & 31;
}

static int brightness(int colour)
{
    return 3 * part_of(colour, 0) + 6 * part_of(colour, 1) + part_of(colour, 2);
}

/* Colours of a picture, and how many of its dots have each. */
typedef struct Used {
    int colour, dots, value;
} Used;

/* The middle colour of a group; `far` grows by how far its dots are from it. */
static int middle(const Used *used, int count, long *far)
{
    int dots = 0, mean[3];
    for (int n = 0; n < count; n++) {
        dots += used[n].dots;
    }
    for (int part = 0; part < 3; part++) {
        int sum = 0;
        for (int n = 0; n < count; n++) {
            sum += used[n].dots * part_of(used[n].colour, part);
        }
        mean[part] = (sum + dots / 2) / dots;
        for (int n = 0; n < count; n++) {
            int apart = part_of(used[n].colour, part) - mean[part];
            *far += (long)used[n].dots * apart * apart;
        }
    }
    return mean[0] | mean[1] << 5 | mean[2] << 10;
}

/* Dots of up to sixteen colours in three and none: the colours from the darkest to the lightest are cut into three
 * groups, where the dots change the least, and each group gets its middle colour. */
static void put_in_four_colours(Bytes *tiles, Bytes *colours, Bytes dots, const uint8_t *own)
{
    Used used[15];
    int counts[16] = { 0 }, count = 0, best_first = 0, best_second = 0, best[3] = { 0 };
    long nearest = -1;
    uint8_t to[16] = { 0 };
    for (size_t n = 0; n < dots.size; n++) {
        counts[dots.data[n]]++;
    }
    for (int value = 1; value < 16; value++) {
        if (counts[value]) {
            Used one = { word_at(own, (size_t)value * 2), counts[value], value };
            int at = count++;
            for (; at > 0 && brightness(used[at - 1].colour) > brightness(one.colour); at--) {
                used[at] = used[at - 1];
            }
            used[at] = one;
        }
    }
    for (int first = 1; first < count - 1; first++) {
        for (int second = first + 1; second < count; second++) {
            long far = 0;
            int middles[3] = {
                middle(used, first, &far), middle(used + first, second - first, &far),
                middle(used + second, count - second, &far)
            };
            if (nearest < 0 || far < nearest) {
                nearest = far;
                best_first = first;
                best_second = second;
                memcpy(best, middles, sizeof best);
            }
        }
    }
    for (int n = 0; n < count; n++) {
        to[used[n].value] = n < best_first ? 1 : n < best_second ? 2 : 3;
    }
    for (size_t n = 0; n < dots.size; n++) {
        put8(tiles, to[dots.data[n]]);
    }
    put(colours, own, 2);
    for (int n = 0; n < 3; n++) {
        put16(colours, best[n]);
    }
    put_zeros(colours, COLOURS_BYTES - 8);
}

static void change_summons(void)
{
    Blocks tiles = { 0 };
    Bytes colours = { 0 }, waterfall = { 0 };
    for (size_t n = 0; n < COUNT(SHEETS); n++) {
        put_dots(&tiles.data, SHEETS[n], SHEET_TILES * TILE_BYTES);
        block_ends(&tiles);
    }
    for (size_t n = 0; n < COUNT(BACKS); n++) {
        Picture picture = picture_of(BACKS[n]);
        put_back(&tiles, &picture);
        put_rom(&colours, PICTURE_COLOURS + 16 * (uint32_t)picture.colours, COLOURS_BYTES);
    }
    for (size_t n = 0; n < COUNT(SHEET_COLOURS); n++) {
        put_rom(&colours, SHEET_COLOURS[n], COLOURS_BYTES);
    }
    put_dots(&waterfall, WATERFALL_SHEET, SHEET_TILES * TILE_BYTES);
    put_in_four_colours(&tiles.data, &colours, waterfall, rom_at(WATERFALL_COLOURS, COLOURS_BYTES));
    block_ends(&tiles);
    put_rom(&colours, WATERFALL_COLOURS, 8);
    put_zeros(&colours, COLOURS_BYTES - 8);
    section_change_blocks("summon_tiles", &tiles);
    section_change("summon_colours", &colours);
}

void add_animations(void)
{
    Bytes records = { 0 }, weapons = { 0 };
    add_scripts();
    Bytes pictures = add_pictures();
    section_add("anim_pictures", &pictures);
    for (uint32_t n = 0; n < RECORDS; n++) {
        uint8_t record[RECORD_BYTES];
        read_record(record, n);
        put_animation(&records, record);
    }
    section_add("animation_records", &records);
    for (uint32_t n = 0; n < NEW_WEAPONS; n++) {
        put_weapon(&weapons, rom_at(WEAPON_RECORDS + n * WEAPON_BYTES, WEAPON_BYTES), false);
    }
    section_add("weapon_animations", &weapons);
    add_frames();
    change_summons();
}
