/* convert_menu.c: the menus (the game's src/data/menu_*_tables.h). */
#include "bonus_parts.h"
#include "menu_parts.h"

#include <stdio.h>
#include <string.h>

/* ---- what all menus use ---- */

#define LAYER_2 1
#define MAPS_START 0x3849
#define LAYER_BYTES 0x2000
#define SCREEN_BYTES 0x800
#define ROW_BYTES 0x40

const char *name_with(const char *name, const char *more)
{
    size_t size = strlen(name) + strlen(more) + 1;
    char *whole = memory(size);
    snprintf(whole, size, "%s%s", name, more);
    return whole;
}

uint32_t pointer(uint32_t table, uint32_t number)
{
    return (table & 0xFF0000) | rom16(table + number * 2);
}

/* MenuPiece from the cartridge's four bytes. */
static void put_piece(Bytes *out, const uint8_t *piece)
{
    int look = piece[3];
    put16(out, piece[2] | (look & 1) << 8);
    put8(out, piece[0] & 0x7F);
    put8(out, piece[1]);
    put8(out, look >> 1 & 7);
    put8(out, look >> 4 & 3);
    put8(out, piece[0] >> 7);
    put8(out, look >> 6 & 1);
    put8(out, look >> 7);
    put8(out, 0);
}

static void put_frame(Bytes *frames, int picture, int length)
{
    put16(frames, picture);
    put8(frames, length);
    put8(frames, 0);
}

static int put_picture(Pictures *pictures, const uint8_t *picture)
{
    put16(&pictures->pictures, (int)(pictures->pieces.size / 10));
    put16(&pictures->pictures, picture[0]);
    for (int n = 0; n < picture[0]; n++) {
        put_piece(&pictures->pieces, picture + 1 + n * 4);
    }
    return (int)(pictures->pictures.size / 4) - 1;
}

void add_picture(Pictures *pictures, const uint8_t *picture, int length)
{
    put16(&pictures->lists, (int)(pictures->frames.size / 4));
    put_frame(&pictures->frames, put_picture(pictures, picture), length);
}

void add_pictures(Pictures *pictures, uint32_t list)
{
    int length;
    put16(&pictures->lists, (int)(pictures->frames.size / 4));
    do {
        uint32_t place = (list & 0xFF0000) | rom16(list);
        length = rom8(list + 2);
        list += 3;
        /* Where a list begins anew nothing is drawn: the picture there is not looked at. */
        int shown = 0;
        if (length != FRAME_AGAIN) {
            int *number = found_number(&pictures->numbers, place, -1);
            if (*number < 0) {
                *number = put_picture(pictures, rom_at(place, 1 + 4 * (size_t)rom8(place)));
            }
            shown = *number;
        }
        put_frame(&pictures->frames, shown, length);
    } while (length < FRAME_HOLD);
}

void add_pictures_named(Pictures *pictures, uint32_t table, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++) {
        add_pictures(pictures, pointer(table, n));
    }
}

uint32_t picture_list_count(const Pictures *pictures)
{
    return (uint32_t)(pictures->lists.size / 2);
}

void pack_pictures(const char *name, const Pictures *pictures)
{
    pack_bytes(name_with(name, "_lists"), &pictures->lists, 2);
    pack_bytes(name_with(name, "_frames"), &pictures->frames, 4);
    pack_bytes(name_with(name, "_pictures"), &pictures->pictures, 4);
    pack_bytes(name_with(name, "_pieces"), &pictures->pieces, 10);
}

/* Layer, column and row of a cell, from its place in the original's work RAM. */
void put_map_place(Bytes *bytes, int address, bool stacked)
{
    int offset = address - MAPS_START;
    if (offset < 0 || offset >= 3 * LAYER_BYTES || offset & 1) {
        fail("not a cell of a map: %04X", (unsigned)address);
    }
    int screen = offset % LAYER_BYTES / SCREEN_BYTES, cell = offset % SCREEN_BYTES;
    if (stacked) {
        if (screen > 1) {
            fail("not in the two screens of the map: %04X", (unsigned)address);
        }
        screen *= 2;                            /* the second lies below the first */
    }
    put8(bytes, offset / LAYER_BYTES);
    put8(bytes, cell % ROW_BYTES / 2 + (screen & 1) * 32);
    put8(bytes, cell / ROW_BYTES + (screen >> 1) * 32);
}

void put_rom_places(Bytes *bytes, uint32_t place, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++) {
        put_map_place(bytes, rom16(place + n * 2), false);
    }
}

void add_text(Texts *texts, uint32_t place, int how)
{
    put32(&texts->rows, (uint32_t)texts->letters.size);
    put_map_place(&texts->rows, rom16(place), how & STACKED);
    put8(&texts->rows, how & TALL && g_japanese);
    place += 2;
    int letter;
    do {
        letter = rom8(place++);
        put8(&texts->letters, letter);
    } while (letter != 0);
}

void add_texts(Texts *texts, uint32_t table, uint32_t count, int how)
{
    for (uint32_t n = 0; n < count; n++) {
        add_text(texts, pointer(table, n), how);
    }
}

void pack_texts(const char *name, const Texts *texts)
{
    pack_bytes(name, &texts->rows, 8);
    pack_bytes(name_with(name, "_letters"), &texts->letters, 1);
}

/* Windows: a cell of layer 2, and the width and height inside the frame. */
void put_boxes(Bytes *bytes, uint32_t place, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++, place += 4) {
        Bytes cell = { 0 };
        put_map_place(&cell, rom16(place), false);
        if (cell.data[0] != LAYER_2) {
            fail("a window that is not on layer 2: %06X", (unsigned)place);
        }
        put(bytes, cell.data + 1, 2);
        put_rom(bytes, place + 2, 2);
    }
}

void put_hand_layout(Bytes *bytes, uint32_t place)
{
    int stops = rom8(place);
    put8(bytes, stops >> 7);
    put8(bytes, stops & 1);
    put_rom(bytes, place + 1, 4);
}

void pack_hands(const char *layouts, const char *places, const Hand *hands, size_t count)
{
    Bytes layout_rows = { 0 }, place_rows = { 0 };
    for (size_t n = 0; n < count; n++) {
        put_hand_layout(&layout_rows, hands[n].place);
        put_rom(&place_rows, hands[n].place + 5, hands[n].count * 2);
    }
    pack_bytes(layouts, &layout_rows, 6);
    pack_bytes(places, &place_rows, 2);
}

/* A table of line counts and values: a count with bit 7 has that many lines with values of their own. */
void pack_line_runs(const char *name, uint32_t place)
{
    Bytes out = { 0 };
    for (int count; (count = rom8(place++)) != 0;) {
        for (int n = count > 0x80 ? count & 0x7F : 1; n; n--, place += 2) {
            put8(&out, count > 0x80 ? 1 : count);
            put8(&out, 0);
            put_rom(&out, place, 2);
        }
    }
    put_zeros(&out, 4);
    pack_bytes(name, &out, 4);
}

void pack_mask_lines(const char *name, uint32_t place)
{
    Bytes out = { 0 };
    for (; rom8(place); place += 3) {
        put_rom(&out, place, 3);
    }
    put_zeros(&out, 3);
    pack_bytes(name, &out, 3);
}

/* Places of five figures, all in one element. */
static void put_vitals(Bytes *out, uint32_t place)
{
    put_rom_places(out, place, 5);
}

/* ---- portraits, figures and lines ---- */

#define DOTS 64
#define TILE_BYTES 32
#define PORTRAIT_ART 19
#define PORTRAIT_TILES 25
#define PORTRAIT_LOOKS 27
#define OBJECT_TILES 0xD50000   /* the field objects' pictures: object_tiles */
#define FIGURES 22
#define FIRST_FIGURE 0x2000     /* and the sprites' tiles in video memory */
#define FIGURE_SET_TILES 0xB5   /* from one character's pictures to the next */
#define NO_TILE 0xFFFF
#define SHADINGS 3

static int object_tile(uint32_t place)
{
    if (place < OBJECT_TILES || (place - OBJECT_TILES) % TILE_BYTES) {
        fail("not a tile of the people: %06X", (unsigned)place);
    }
    return (int)((place - OBJECT_TILES) / TILE_BYTES);
}

static void pack_portraits(void)
{
    uint32_t numbers = ver(0xC36F00, 0xC37694), offsets = ver(0xC36F1B, 0xC376AF);
    Bytes out = { 0 };
    put_rom_tiles(&out, 0xED1D00, PORTRAIT_ART * PORTRAIT_TILES * TILE_BYTES, 4);
    pack_bytes("portraits", &out, PORTRAIT_TILES * DOTS);
    pack_rom("portrait_palettes", 0xED5860, PORTRAIT_ART, 32);
    for (uint32_t n = 0; n < PORTRAIT_LOOKS; n++) {
        if (rom8(numbers + n) * PORTRAIT_TILES * TILE_BYTES != rom16(offsets + n * 2)) {
            fail("a portrait with another one's colours");
        }
    }
    pack_rom("portrait_of_looks", numbers, PORTRAIT_LOOKS, 1);
}

/* Where the pictures of the 22 standing figures and those of a shop come from, as tiles of object_tiles. */
static void pack_figures(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < FIGURES; n++) {
        uint32_t entry = ver(0xCFF911, 0xCFF8C1) + n * 4;       /* the bank first */
        uint32_t source = (uint32_t)rom8(entry) << 16 | rom16(entry + 2);
        put16(&out, (rom16(ver(0xCFF8E5, 0xCFF895) + n * 2) - FIRST_FIGURE) / 16);
        for (uint32_t row = 0; row < 3; row++) {
            put16(&out, object_tile(source + rom16(ver(0xCFF8DF, 0xCFF88F) + row * 2)));
        }
    }
    pack_bytes("menu_figures", &out, 8);

    out = (Bytes){ 0 };
    for (int figure = 0; figure < 16; figure += 2) {
        for (uint32_t n = 0; n < 32; n++) {
            uint32_t offset = rom16(ver(0xC36E27, 0xC375BB) + rom8(ver(0xC36E07, 0xC3759B) + n) * 2u);
            put16(&out, offset == NO_TILE ? NO_TILE : object_tile(OBJECT_TILES + offset) + figure * FIGURE_SET_TILES);
        }
    }
    pack_bytes("menu_shop_figures", &out, 2);
}

/* Lines and a value, by arrangement: whether layer 2 is taken from (else added to), and how much. */
static void pack_shading(const char *name, uint32_t table, int shift, int mask)
{
    Blocks blocks = { 0 };
    for (uint32_t n = 0; n < SHADINGS; n++) {
        uint32_t place = pointer(table, n);
        for (int count; (count = rom8(place++)) != 0;) {
            for (int left = count > 0x80 ? count & 0x7F : 1; left; left--) {
                put8(&blocks.data, count > 0x80 ? 1 : count);
                put8(&blocks.data, rom8(place++) >> shift & mask);
            }
        }
        put_zeros(&blocks.data, 2);
        block_ends(&blocks);
    }
    pack_blocks(name, &blocks);
}

/* The ending's haze: lines, how thick, and whether these lines have the scene's own colour mathematics instead. */
static void pack_haze(uint32_t place)
{
    Bytes out = { 0 };
    for (; rom8(place); place += 5) {
        const uint8_t *row = rom_at(place, 4);
        put8(&out, row[0]);
        put8(&out, row[3] & 0x1F);
        put8(&out, row[1] & 2 && row[2] & 0x80);
    }
    put_zeros(&out, 3);
    pack_bytes("ending_haze_lines", &out, 3);
}

static void pack_core_hands(void)
{
    /* By the HANDS_ numbers of the game's data/menu_core_tables.h. */
    const Hand hands[] = {
        { ver(0xC3370E, 0xC337D6), 4 }, { ver(0xC33867, 0xC33936), ver(9, 10) }, { ver(0xC3388D, 0xC3395E), 6 },
        { ver(0xC345C5, 0xC346A6), 5 }, { ver(0xC3464A, 0xC3472B), 16 },         { ver(0xC348E6, 0xC34A1B), 4 },
        { 0xC34AE3, 7 },                                                        /* the Japanese version's */
    };
    pack_hands("menu_core_hand_layouts", "menu_core_hand_places", hands, COUNT(hands) - !g_japanese);
}

void convert_menu_core(void)
{
    pack_portraits();
    pack_figures();
    pack_shading("menu_shading_sums", 0xD4CA71, 7, 1);
    pack_shading("menu_shading_greys", 0xD4CA7C, 0, 0x1F);
    pack_core_hands();

    Bytes out = { 0 };
    put_rom_tiles(&out, 0xC47FC0, 4096, 2);
    pack_bytes("menu_letter_tiles", &out, DOTS);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 16; n += 2) {              /* a word a pair of planes, the same in all rows */
        uint8_t tile[TILE_BYTES];
        for (uint32_t at = 0; at < TILE_BYTES; at++) {
            tile[at] = rom8(ver(0xC36B9C, 0xC37330) + (n + at / 16) * 2 + at % 2);
        }
        put_tiles(&out, tile, sizeof tile, 4);
    }
    pack_bytes("menu_plain_tiles", &out, DOTS);
    out = (Bytes){ 0 };
    put_rom_tiles(&out, 0xED5AC0, 5120, 4);
    pack_bytes("menu_sprite_tiles", &out, DOTS);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 28; n++) {
        put8(&out, rom16(ver(0xC3044E, 0xC304D1) + n * 2) - 0x180);
    }
    pack_bytes("menu_frame_tiles", &out, 1);

    pack_rom("menu_text_colours", 0xD8E800, 80, 2);
    pack_rom("menu_second_sprite_colours", 0xD8E8A0, 16, 2);
    pack_rom("menu_last_sprite_colours", 0xD8E8B8, 4, 2);
    pack_rom("menu_hand_colours", 0xD8E8C0, 4, 2);
    pack_rom("owned_word", ver(0xD8E90E, 0xD8E990), ver(9, 17), 1);

    /* hand, hand blinking, arrows, portraits, page mark: the order of PICTURES_ in the game's menu/menu_core.h */
    Pictures pictures = { 0 };
    add_pictures(&pictures, ver(0xC3088D, 0xC30912));
    add_pictures(&pictures, ver(0xC30896, 0xC3091B));
    add_pictures_named(&pictures, ver(0xC309DB, 0xC30A46), 4);
    add_pictures_named(&pictures, ver(0xC30AE9, 0xC30B54), 4);
    add_pictures_named(&pictures, ver(0xD8EC6B, 0xD8ECF5), 2);
    pack_pictures("menu_core_pictures", &pictures);

    pack_line_runs("menu_status_lines", ver(0xC3622A, 0xC36873));
    pack_mask_lines("menu_mask_lines", ver(0xC369FB, 0xC3718F));
    pack_haze(0xD4CC98);

    if (g_japanese) {
        out = (Bytes){ 0 };
        for (uint32_t n = 0; n < 16; n++) {
            const uint8_t *row = rom_at(0xC3AE3A + n * 6, 6);
            int end = word_at(row, 0), begin = word_at(row, 2), cell = word_at(row, 4);
            Bytes place = { 0 };
            put_map_place(&place, 0x8049 + begin, false);
            put16(&out, cell & 0x3FF);
            put(&out, place.data + 1, 2);
            put8(&out, (end - begin) / 2);
            put8(&out, cell >> 10 & 7);
        }
        pack_bytes("small_technique_tile_rows", &out, 6);
    }
}

/* ---- the items and espers, and what the bag's and the skills' screens show ---- */

#define ITEMS 256
#define ITEM 30                 /* bytes of a record */
#define ESPERS 27
#define ESPER 11
#define BLITZES 8
#define BLITZ 12                /* a blitz's record: its presses, and two bytes that are not shown */
#define BLITZ_SIGNS 10

/* A bonus of a nibble: 0 to 7 as it stands, from 8 on that less 8, taken away. */
static int added(int nibble)
{
    return nibble & 8 ? 8 - nibble : nibble;
}

/* An ItemRecord. */
void put_item(Bytes *out, const uint8_t *record)
{
    static const uint8_t AS_THEY_ARE[] = { 9, 10, 11, 12, 13, 14, 15, 20 };
    static const uint8_t LAST[] = { 19, 19, 21, 21, 22, 23, 24, 25, 27 };
    uint32_t evasion = ver(0xC21105, 0xC210FD);
    put8(out, record[0] & 7);
    put8(out, record[0] >> 4 & 1);
    put8(out, record[0] >> 5 & 1);
    put8(out, record[0] >> 6 & 1);
    put(out, record + 1, 4);
    put(out, record + 6, 2);
    put8(out, record[5]);
    put8(out, record[8]);
    for (size_t i = 0; i < COUNT(AS_THEY_ARE); i++) {
        put8(out, record[AS_THEY_ARE[i]]);
    }
    put8(out, added(record[16] & 15));
    put8(out, added(record[16] >> 4));
    put8(out, added(record[17] & 15));
    put8(out, added(record[17] >> 4));
    put8(out, rom16(evasion + (record[26] & 15u) * 2));
    put8(out, rom16(evasion + (record[26] >> 4) * 2u));
    put8(out, record[18] & 0x3F);
    put8(out, record[18] >> 6 & 1);
    put8(out, record[18] >> 7);
    for (size_t i = 0; i < COUNT(LAST); i++) {
        put8(out, record[LAST[i]]);
    }
    put8(out, record[27] & 0x80 ? 0xFF : record[27]);
    put8(out, 0);
    put(out, record + 21, 4);
    put(out, record + 28, 2);
    put_zeros(out, 2);
}

/* What explains a thing: a text's letters and its 0. A code from 0x1C to 0x1F has a letter behind it, which may be 0.
 * Gives the place behind it. */
uint32_t put_explanation(Bytes *out, uint32_t place)
{
    int code;
    do {
        code = rom8(place++);
        put8(out, code);
        if (code >= 0x1C && code <= 0x1F) {
            put8(out, rom8(place++));
        }
    } while (code != 0);
    return place;
}

static void pack_explanations(const char *name, uint32_t count, uint32_t offsets, uint32_t letters)
{
    Blocks blocks = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put_explanation(&blocks.data, letters + rom16(offsets + n * 2));
        block_ends(&blocks);
    }
    pack_blocks(name, &blocks);
}

static void pack_item_lists(void)
{
    pack_rom("arrange_kinds", ver(0xC326F5, 0xC32768), 17, 1);
    pack_rom("skill_kind_commands", ver(0xC34D78, 0xC35438), 7, 1);
    pack_rom("magic_orders", ver(0xC34F49, 0xC35618), 6, 4);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < ESPERS; n++) {
        put8(&out, rom8(0xD1F9B5 + n) - 1);
    }
    pack_bytes("esper_list_order", &out, 1);

    out = (Bytes){ 0 };
    for (uint32_t blitz = 0; blitz < BLITZES; blitz++) {
        for (uint32_t n = 0; n < BLITZ_SIGNS; n++) {
            put_cell(&out, rom16(ver(0xC35C1C, 0xC36274) + rom8(0xC47A40 + blitz * BLITZ + n) * 2u));
        }
    }
    pack_bytes("blitz_signs", &out, 6 * BLITZ_SIGNS);
    pack_rom("rare_item_names", 0xCEFBA0, ver(20, 30), ver(13, 8));
    pack_rom("esper_bonus_names", 0xCFFEAE, 17, ver(9, 8));
}

/* Texts of menu_items_texts, in the order of ItemsText of the game's data/menu_items_screens.h. */
static void here(Texts *texts, uint32_t us, uint32_t japanese, int how)
{
    add_text(texts, ver(us, japanese), how);
}

static void listed(Texts *texts, uint32_t us, uint32_t japanese, uint32_t count, int how)
{
    add_texts(texts, ver(us, japanese), count, how);
}

/* Letters up to the 0 that ends them, and it. */
static void pack_ended(const char *name, uint32_t place)
{
    size_t size = 1;
    while (rom8(place + (uint32_t)size - 1)) {
        size++;
    }
    pack_rom(name, place, size, 1);
}

static void pack_item_texts(void)
{
    static const uint32_t SKILLS[][2] = {
        { 0xC35C48, 0xC362A0 }, { 0xC35C51, 0xC362A8 }, { 0xC35C59, 0xC362AE }, { 0xC35C63, 0xC362B7 },
        { 0xC35C6B, 0xC362C0 }, { 0xC35C72, 0xC362C9 }, { 0xC35C79, 0xC362D0 },
    };
    static const uint32_t ESPER_WORDS[][2] = {
        { 0xC35CB8, 0xC3631B }, { 0xC35CB0, 0xC36312 }, { 0xC35C9F, 0xC36300 }, { 0xC35CA7, 0xC36309 },
        { 0xC35C91, 0xC362EE }, { 0xC35C98, 0xC362F7 }, { 0xC35CEA, 0xC3634C }, { 0xC35CE2, 0xC36343 },
    };
    Texts texts = { 0 };
    here(&texts, 0xC38D16, 0xC394A0, TALL);
    listed(&texts, 0xC38D10, 0xC3949A, 3, TALL);
    here(&texts, 0xC38E4A, 0xC395BF, 0);
    listed(&texts, 0xC38D45, 0xC394CC, 14, 0);
    listed(&texts, 0xC38D61, 0xC394E8, 4, TALL);
    listed(&texts, 0xC38D69, 0xC394F0, 4, TALL);
    here(&texts, 0xC38E1D, 0xC3958A, TALL);
    here(&texts, 0xC38E30, 0xC3959D, 0);
    here(&texts, 0xC38E38, 0xC395A9, 0);
    here(&texts, 0xC38E26, 0xC39591, 0);
    here(&texts, 0xC38D71, 0xC394F8, 0);
    here(&texts, 0xC38E41, 0xC395B5, TALL);
    if (g_japanese) {
        add_text(&texts, 0xC35EE2, TALL);
    } else {
        add_text(&texts, 0xC35889, 0);
        add_text(&texts, 0xC3588E, 0);
    }
    here(&texts, 0xC32948, 0xC329BB, TALL);
    for (size_t i = 0; i < COUNT(SKILLS); i++) {
        here(&texts, SKILLS[i][0], SKILLS[i][1], TALL);
    }
    listed(&texts, 0xC35C81, 0xC362D6, 3, 0);
    here(&texts, 0xC35CD1, 0xC36333, 0);
    here(&texts, 0xC35CD5, 0xC36337, 0);
    if (g_japanese) {
        add_text(&texts, 0xC362DC, 0);
        add_text(&texts, 0xC362E5, 0);
    } else {
        add_text(&texts, 0xC35C87, 0);
    }
    for (size_t i = 0; i < COUNT(ESPER_WORDS); i++) {
        here(&texts, ESPER_WORDS[i][0], ESPER_WORDS[i][1], TALL);
    }
    pack_texts("menu_items_texts", &texts);

    pack_ended("item_users_words", ver(0xC38D34, 0xC394BD));
    pack_ended("esper_worn_words", ver(0xC35CD9, 0xC3633B));
    Bytes out = { 0 };
    put_rom(&out, ver(0xC35CF7, 0xC36357), ver(14, 11));
    put8(&out, 0);
    pack_bytes("esper_bonus_words", &out, 1);
}

/* The hands by ItemsHand, the windows by ItemsBox. */
static void pack_item_screens(void)
{
    static const uint32_t HANDS[][2] = {
        { 0xC37D2B, 0xC384B2 }, { 0xC37D53, 0xC384EE }, { 0xC37D98, 0xC38547 }, { 0xC34B6F, 0xC35232 },
        { 0xC34BA9, 0xC3526C }, { 0xC34BDF, 0xC352B8 }, { 0xC34C03, 0xC352DC }, { 0xC34C27, 0xC352DC },
        { 0xC34C5B, 0xC35314 }, { 0xC3598C, 0xC35FE1 },
    };
    static const uint32_t WINDOWS[][2] = {
        { 0xC37E23, 0xC385D2 }, { 0xC37E27, 0xC385D6 }, { 0xC37E17, 0xC385C6 }, { 0xC37E13, 0xC385C2 },
        { 0xC37E1B, 0xC385CA }, { 0xC37E1F, 0xC385CE }, { 0xC38A3B, 0xC391C5 }, { 0xC38A3F, 0xC391C9 },
        { 0xC38A43, 0xC391CD }, { 0xC3583F, 0xC35E9E }, { 0xC35843, 0xC35EA2 }, { 0xC35847, 0xC35EA6 },
        { 0xC34DA4, 0xC3546A }, { 0xC34DA0, 0xC35466 }, { 0xC34DA8, 0xC3546E }, { 0xC34D9C, 0xC35462 },
        { 0xC34D98, 0xC3545E }, { 0xC34DB0, 0xC35476 }, { 0xC34DAC, 0xC35472 }, { 0xC34DB8, 0xC3547E },
        { 0xC34DB4, 0xC3547A },
    };
    Bytes layouts = { 0 }, places = { 0 }, boxes = { 0 }, out = { 0 };
    for (size_t i = 0; i < COUNT(HANDS); i++) {
        uint32_t place = ver(HANDS[i][0], HANDS[i][1]);
        put_hand_layout(&layouts, place);
        put16(&layouts, (int)(places.size / 2));
        put_rom(&places, place + 5, (size_t)rom8(place + 3) * rom8(place + 4) * 2);
    }
    pack_bytes("menu_items_hands", &layouts, 8);
    pack_bytes("menu_items_hand_places", &places, 2);
    for (size_t i = 0; i < COUNT(WINDOWS); i++) {
        put_boxes(&boxes, ver(WINDOWS[i][0], WINDOWS[i][1]), 1);
    }
    pack_bytes("menu_items_boxes", &boxes, 4);

    put_rom_places(&out, ver(0xC38653, 0xC38DDD), 14);
    pack_bytes("item_user_places", &out, 3);
    out = (Bytes){ 0 };
    put_vitals(&out, ver(0xC34F12, 0xC355E1));
    pack_bytes("skills_vitals", &out, 15);

    pack_line_runs("item_across_lines", ver(0xC37EDA, 0xC38689));
    pack_line_runs("item_list_lines", ver(0xC37EE7, 0xC38696));
    pack_line_runs("item_letter_lines", ver(0xC37F57, 0xC38706));
    pack_line_runs("skill_across_lines", ver(0xC34E72, 0xC35538));
    pack_line_runs("skill_list_lines", ver(0xC34E7F, 0xC35545));
    pack_line_runs("skill_letter_lines", ver(0xC34E26, 0xC354EC));
    pack_rom("list_slides", ver(0xC3815F, 0xC388E0), 3, 12);
}

void convert_menu_items(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < ITEMS; n++) {
        put_item(&out, rom_at(0xD85000 + n * ITEM, ITEM));
    }
    pack_bytes("item_records", &out, 48);
    pack_rom("esper_records", ver(0xD86E00, 0xE6F567), ESPERS, ESPER);

    pack_explanations("item_texts", ITEMS, ver(0xED7AA0, 0xD86E00), 0xED6400);
    pack_explanations("rare_item_texts", ver(20, 30), 0xCEFB60, ver(0xCEFCB0, 0xCEFC90));
    pack_explanations("spell_texts", 54, ver(0xD8CF80, 0xE6F690), 0xD8C9A0);
    pack_explanations("lore_texts", 24, ver(0xED7A70, 0xCFFF3E), ver(0xED77A0, 0xEDFE00));
    pack_explanations("swordtech_texts", 8, 0xCFFFAE, 0xCFFD00);
    pack_explanations("blitz_texts", 8, 0xCFFF9E, 0xCFFC00);
    pack_explanations("esper_texts", ESPERS, 0xCFFE40, ver(0xCF3940, 0xD8CDA0));
    pack_explanations("esper_bonus_texts", 17, ver(0xEDFFD0, 0xCFFF6E), ver(0xEDFE00, 0xD0F600));

    pack_item_lists();
    pack_item_texts();
    pack_item_screens();
}

/* ---- the screens for equipment, relics and the status ---- */

#define LEVELS 98
#define FALLEN_LETTERS 8
#define COMMAND_CHANGES 5
#define FIRST_CHANGE 0x40       /* the bit of the first, then downwards */
#define TITLES 45
#define TITLE_LETTERS 7
#define LETTER_ROWS 16
#define LAYER_3_MAP 0x7849

static void pack_gear_boxes(void)
{
    Bytes out = { 0 };
    put_boxes(&out, ver(0xC3947F, 0xC39C6E), 6);
    put_boxes(&out, ver(0xC3902E, 0xC397D7), 1);
    put_boxes(&out, ver(0xC35F81, 0xC365D7), 1);
    put_boxes(&out, ver(0xC35F79, 0xC365CF), 1);
    put_boxes(&out, ver(0xC35F7D, 0xC365D3), 1);
    put_boxes(&out, ver(0xC35F85, 0xC365DB), 2);
    if (g_japanese) {
        put_boxes(&out, 0xC3C238, 3);
    }
    pack_bytes("menu_gear_boxes", &out, 4);
}

static void pack_gear_texts(void)
{
    static const uint32_t GEAR[][2] = {
        { 0xC3A2BA, 0xC3AAC8 }, { 0xC3A2C3, 0xC3AACE }, { 0xC3A309, 0xC3AB0E }, { 0xC3A311, 0xC3AB14 },
        { 0xC3A2EA, 0xC3AAF1 }, { 0xC3A40F, 0xC3AC33 }, { 0xC3A3EB, 0xC3AC03 }, { 0xC3A3F3, 0xC3AC0E },
        { 0xC3A3FD, 0xC3AC1B }, { 0xC3A405, 0xC3AC26 },
    };
    static const uint32_t KINDS[] = { 0xC3ABD6, 0xC3ABDF, 0xC3ABE8, 0xC3ABF1, 0xC3ABFA };
    Texts texts = { 0 };
    /* equipment and relics: layer 3's map is 32 wide there, and 64 high */
    for (size_t i = 0; i < COUNT(GEAR); i++) {
        here(&texts, GEAR[i][0], GEAR[i][1], TALL | STACKED);
    }
    listed(&texts, 0xC3A2A6, 0xC3AAB4, 4, TALL | STACKED);
    listed(&texts, 0xC3A2AE, 0xC3AABC, 2, TALL | STACKED);
    listed(&texts, 0xC3A2B2, 0xC3AAC0, 2, TALL | STACKED);
    listed(&texts, 0xC3A2B6, 0xC3AAC4, 2, TALL | STACKED);
    listed(&texts, 0xC3A34D, 0xC3AB44, 14, STACKED);
    listed(&texts, 0xC3A369, 0xC3AB60, 4, TALL | STACKED);
    /* the status screen */
    listed(&texts, 0xC3645B, 0xC36A9E, 4, 0);
    listed(&texts, 0xC36455, 0xC36A98, 3, 0);
    listed(&texts, 0xC36437, 0xC36A80, ver(15, 12), 0);
    listed(&texts, 0xC36463, 0xC36AA6, 6, TALL);
    /* the members' panels */
    listed(&texts, 0xC33741, 0xC33809, 12, 0);
    listed(&texts, 0xC33731, 0xC337F9, 8, 0);
    if (g_japanese) {
        for (size_t i = 0; i < COUNT(KINDS); i++) {
            add_text(&texts, KINDS[i], TALL | STACKED);
        }
        add_texts(&texts, 0xC3A9F8, 24, TALL | STACKED);
        add_text(&texts, 0xC3C251, TALL);
        add_text(&texts, 0xC3C244, 0);
    }
    pack_texts("menu_gear_texts", &texts);
    Bytes out = { 0 };
    put_rom(&out, ver(0xC3371B, 0xC337E3), FALLEN_LETTERS);
    put8(&out, 0);
    pack_bytes("text_fallen", &out, 1);
}

static void pack_gear_places(void)
{
    static const uint32_t VITALS[][2] = {
        { 0xC3332D, 0xC333C8 }, { 0xC33379, 0xC33414 }, { 0xC333C5, 0xC33460 }, { 0xC33411, 0xC334AC },
        { 0xC36096, 0xC366EC },
    };
    Bytes out = { 0 };
    for (size_t i = 0; i < COUNT(VITALS); i++) {
        put_vitals(&out, ver(VITALS[i][0], VITALS[i][1]));
    }
    pack_bytes("menu_gear_vitals", &out, 15);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 6; n++) {
        put8(&out, rom8(ver(0xC38FD5, 0xC3977E) + n));
        put8(&out, rom8(ver(0xC38FD5, 0xC3977E) + 6 + n));
    }
    pack_bytes("menu_worn_places", &out, 2);
}

/* The Japanese version's screen for naming a sword technique. */
static void pack_sword_names(void)
{
    pack_rom("character_titles", 0xCF3B40, TITLES, TITLE_LETTERS);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < LETTER_ROWS; n++) {
        int cell = rom16(0xC3C18A + n * 4 + 2);
        Bytes place = { 0 };
        put_map_place(&place, LAYER_3_MAP + rom16(0xC3C18A + n * 4), false);
        put16(&out, cell & 0x3FF);
        put(&out, place.data + 1, 2);
        put8(&out, cell >> 10 & 7);
        put8(&out, 0);
    }
    pack_bytes("sword_letter_rows", &out, 6);
    pack_rom("sword_gauge_pieces", 0xC3C231, 7, 1);
    pack_line_runs("sword_letters_down_lines", 0xC3BDF3);
    pack_line_runs("sword_letters_across_lines", 0xC3BDE6);
}

void convert_menu_gear(void)
{
    pack_rom("level_experience", 0xED8220, LEVELS, 2);
    pack_rom("items_not_chosen", 0xED82E4, 10, 1);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < COMMAND_CHANGES; n++) {
        put8(&out, FIRST_CHANGE >> n);
        put8(&out, rom8(ver(0xC36198, 0xC367EE) + n));
        put8(&out, rom8(ver(0xC36198, 0xC367EE) + n + COMMAND_CHANGES));
    }
    pack_bytes("relic_command_changes", &out, 3);

    const Hand hands[] = {
        { ver(0xC32F85, 0xC33020), 7 }, { ver(0xC33042, 0xC330DD), 4 }, { ver(0xC38E5F, 0xC395D4), 4 },
        { ver(0xC38E7B, 0xC395F0), 4 }, { ver(0xC38EA6, 0xC3961B), 9 }, { ver(0xC38ECC, 0xC39641), 2 },
        { ver(0xC38EE4, 0xC39659), 2 }, { ver(0xC36412, 0xC36A5B), 16 },
        { 0xC3C08E, 6 },                { 0xC3C0AE, 56 },               /* the Japanese version's */
    };
    pack_hands("menu_gear_hand_layouts", "menu_gear_hand_places", hands, COUNT(hands) - (g_japanese ? 0 : 2));
    pack_gear_boxes();
    pack_gear_texts();
    pack_gear_places();

    pack_line_runs("menu_gear_spacing_lines", ver(0xC395D8, 0xC39DC7));
    pack_line_runs("menu_gear_across_lines", ver(0xC39564, 0xC39D53));
    pack_line_runs("menu_gear_list_lines", ver(0xC39571, 0xC39D60));

    Pictures pictures = { 0 };
    add_pictures_named(&pictures, ver(0xD8EC25, 0xD8ECAF), 7);
    if (g_japanese) {
        add_pictures(&pictures, 0xC3C34E);
        add_pictures_named(&pictures, 0xC3C39F, 2);
    }
    pack_pictures("menu_gear_pictures", &pictures);
    if (g_japanese) {
        pack_sword_names();
    }
}

/* ---- shops, the colosseum's screen, names and saved games ---- */

#define SHOPS 128
#define SHOP 9                  /* bytes of a record: kind and price rule, then the goods */
#define MATCHES 256
#define ARENA_PART 0x1000       /* room for each half of the arena's tiles; the map uses none of what stays empty */
#define ARENA_CELLS (32 * 22)
#define ARENA_TILES_LOWER 0x380 /* the menu keeps them that much lower than the battle */
#define ENEMY 5                 /* bytes of an enemy's picture record */
#define RIVAL_BYTES 72          /* RivalPicture */
#define WALKING_FIGURES 23
#define SHOP_FIGURES 14
#define MOVING 9                /* a list of the figure that moves lies behind that of the one that stands */

void put_match(Bytes *out, int rival, int prize, bool secret)
{
    put16(out, rival);
    put16(out, prize);
    put8(out, secret);
    put_zeros(out, 3);
}

static void pack_arena(void)
{
    Bytes tiles = { 0 }, cells = { 0 };
    for (uint32_t place = 0xE7168C; place <= 0xE71692; place += 6) {
        Bytes part = unpack_from(place);
        if (part.size < ARENA_PART) {
            put_zeros(&part, ARENA_PART - part.size);
        }
        put_tiles(&tiles, part.data, part.size, 4);
    }
    pack_bytes("arena_tiles", &tiles, DOTS);
    Bytes laid = unpack(0xE70000 | rom16(0xE7187A));
    if (laid.size < ARENA_CELLS * 2) {
        fail("the arena's map breaks off");
    }
    for (size_t n = 0; n < ARENA_CELLS; n++) {
        put_cell(&cells, (word_at(laid.data, n * 2) - ARENA_TILES_LOWER) & 0xFFFF);
    }
    pack_bytes("arena_map", &cells, 6);
    pack_rom("arena_colours", 0xE70AB0, 48, 2);
}

/* A RivalPicture; its tiles go to the end of `tiles`. */
void put_rival(Bytes *out, uint32_t number, Bytes *tiles)
{
    const uint8_t *record = rom_at(0xD27000 + number * ENEMY, ENEMY);
    bool large = record[2] & 0x80;
    int planes = record[1] & 0x80 ? 3 : 4, side = large ? 16 : 8, count = 0;
    uint32_t shape = record[4] | (uint32_t)(record[2] & 0x40) << 2;
    /* where the shapes of 8 by 8 and of 16 by 16 tiles begin */
    uint32_t bits = (0xD20000u | rom16(large ? 0xD2A822 : 0xD2A820)) + shape * (uint32_t)(side * side / 8);
    put32(out, (uint32_t)(tiles->size / DOTS));
    put8(out, side);
    put8(out, rom8(0xECE800 + number));         /* how it stands: MonsterStand */
    for (uint32_t row = 0; row < 16; row++) {
        int filled = large ? rom8(bits + row * 2) << 8 | rom8(bits + row * 2 + 1) : row < 8 ? rom8(bits + row) : 0;
        int turned = 0;
        for (int column = 0; column < side; column++) {
            int there = filled >> (side - 1 - column) & 1;
            turned |= there << column;
            count += there;
        }
        put16(out, turned);
    }
    put_rom_tiles(tiles, 0xE97000 + 8 * (record[0] | (record[1] & 0x7Fu) << 8), (size_t)(count * planes * 8), planes);
    put_rom(out, 0xD27820 + 16 * ((record[2] & 3u) << 8 | record[3]), 32);
    put_zeros(out, 2);
}

static void pack_shop_texts(void)
{
    /* In the order of ShopsText. */
    static const uint32_t PLACES[][3] = {
        { 0xC3C2FC, 0xC3D257, TALL }, { 0xC3C305, 0xC3D25D, TALL }, { 0xC3C30D, 0xC3D264, TALL },
        { 0xC3C314, 0xC3D26B, TALL }, { 0xC3C31D, 0xC3D275, TALL }, { 0xC3C338, 0xC3D28B, TALL },
        { 0xC3C33D, 0xC3D290, TALL }, { 0xC3C326, 0xC3D27E, TALL }, { 0xC3C36F, 0xC3D2C2, TALL },
        { 0xC3C3A2, 0xC3D300, TALL }, { 0xC3C385, 0xC3D2D8, TALL }, { 0xC3C396, 0xC3D2EE, TALL },
        { 0xC3C3B1, 0xC3D316, TALL }, { 0xC3C3BD, 0xC3D327, TALL }, { 0xC3C3F5, 0xC3D363, TALL },
        { 0xC3C3CE, 0xC3D33D, TALL }, { 0xC3C3E2, 0xC3D351, TALL }, { 0xC3C342, 0xC3D295, TALL },
        { 0xC3C34B, 0xC3D29F, TALL }, { 0xC3C357, 0xC3D2AB, TALL }, { 0xC3C361, 0xC3D2B7, TALL },
        { 0xC3C36B, 0xC3D2BE, 0 },    { 0xC3AD9A, 0xC3B709, TALL }, { 0xC3ADA6, 0xC3B711, TALL },
        { 0xC3B40F, 0xC3BD7C, TALL }, { 0xC3B406, 0xC3BD73, TALL }, { 0xC3B427, 0xC3BD8E, 0 },
        { 0xC34AF1, 0xC34FB3, TALL }, { 0xC31A78, 0xC31AE1, TALL }, { 0xC31A7F, 0xC31AE7, TALL },
        { 0xC31A24, 0xC31A8D, 0 },    { 0xC31A2C, 0xC31A95, 0 },    { 0xC31A34, 0xC31A9D, 0 },      /* empty */
        { 0xC31A3C, 0xC31AA5, 0 },    { 0xC31A43, 0xC31AAC, 0 },    { 0xC31A4A, 0xC31AB3, 0 },      /* time */
        { 0xC31A51, 0xC31ABA, 0 },    { 0xC31A55, 0xC31ABE, 0 },    { 0xC31A59, 0xC31AC2, 0 },      /* the colon */
        { 0xC31A5D, 0xC31AC6, 0 },    { 0xC31A62, 0xC31ACB, 0 },    { 0xC31A67, 0xC31AD0, 0 },      /* level */
        { 0xC31A6C, 0xC31AD5, 0 },    { 0xC31A70, 0xC31AD9, 0 },    { 0xC31A74, 0xC31ADD, 0 },      /* the stroke */
    };
    Texts texts = { 0 };
    for (size_t i = 0; i < COUNT(PLACES); i++) {
        here(&texts, PLACES[i][0], PLACES[i][1], (int)PLACES[i][2]);
    }
    if (!g_japanese) {
        add_text(&texts, 0xC368E3, 0);
    }
    pack_texts("shops_texts", &texts);
}

static void pack_shop_pictures(void)
{
    /* In the order of ShopsPictures. */
    uint32_t figures = ver(0xD8E917, 0xD8E9A1);
    Pictures pictures = { 0 };
    add_pictures_named(&pictures, figures, WALKING_FIGURES);
    for (uint32_t n = 0; n < SHOP_FIGURES; n++) {
        add_pictures(&pictures, pointer(figures, n) + MOVING);
    }
    add_pictures(&pictures, ver(0xD8EBA9, 0xD8EC33));
    for (uint32_t n = 0; n < 4; n++) {
        add_pictures(&pictures, ver(0xD8EBCD, 0xD8EC57) + 12 * n);
    }
    add_pictures(&pictures, ver(0xD8EC87, 0xD8ED11));
    add_pictures(&pictures, ver(0xC3B452, 0xC3C34E));
    if (g_japanese) {
        add_pictures_named(&pictures, 0xC37011, 2);
    }
    pack_pictures("shops_pictures", &pictures);
}

void convert_menu_shops(void)
{
    Bytes out = { 0 }, tiles = { 0 };
    for (uint32_t n = 0; n < SHOPS; n++) {
        const uint8_t *record = rom_at(0xC47AC0 + n * SHOP, SHOP);
        put8(&out, record[0] & 7);
        put8(&out, record[0] >> 3 & 7);
        int left = 0;                           /* the goods but for the shoes; those behind them move up */
        for (int i = 1; i < SHOP; i++) {
            if (record[i] != ITEM_SPRINT_SHOES) {
                put8(&out, record[i]);
                left++;
            }
        }
        for (; left < SHOP - 1; left++) {
            put8(&out, NO_ITEM);
        }
    }
    pack_bytes("shop_records", &out, 10);

    /* The second byte of four is not used by the menu. */
    bool rivals[256] = { false };               /* the monsters that a match leads to */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < MATCHES; n++) {
        const uint8_t *match = rom_at(ver(0xDFB600, 0xD0F200) + n * 4, 4);
        rivals[match[0]] = true;
        put_match(&out, match[0], match[2], match[3] != 0);
    }
    pack_bytes("colosseum_matches", &out, 8);
    pack_arena();
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 256; n++) {
        if (rivals[n]) {
            put_rival(&out, n, &tiles);
        } else {
            put_zeros(&out, RIVAL_BYTES);
        }
    }
    pack_bytes("rival_pictures", &out, RIVAL_BYTES);
    pack_bytes("rival_tiles", &tiles, DOTS);
    pack_rom("name_letters", 0xD8E8C8, ver(70, 200), 1);
    pack_shop_texts();
    pack_shop_pictures();
}

/* ---- the main menu, the settings, the parties and the last battle's order ---- */

/* A row of PARTY_TEXT_: one text, or with a count those of a table of pointers. */
typedef struct TextRow {
    uint32_t us, japanese, count;
    int how;
} TextRow;

/* In the order of PARTY_TEXT_ in the game's data/menu_party_tables.h. */
static const TextRow PARTY_TEXTS[] = {
    /* the main menu */
    { 0xC33723, 0xC337EB, 3, 0 },
    { 0xC33817, 0xC338D6, 0, TALL },
    { 0xC3380B, 0xC338CC, 0, 0 },
    { 0xC33729, 0xC337F1, 4, 0 },
    { 0xC33759, 0xC33821, 2, TALL },
    { 0xC337FD, 0xC338BF, 0, TALL },
    { 0xC3375D, 0xC33825, 4, TALL },
    { 0xC33765, 0xC3382D, 5, TALL },
    /* the settings' first page */
    { 0xC349A1, 0xC34E8F, 0, TALL },
    { 0xC34993, 0xC34E81, 7, TALL },
    { 0xC34903, 0xC34DF5, 2, 0 },
    { 0xC34907, 0xC34DF9, 2, 0 },
    { 0xC349F1, 0xC34ECE, 0, TALL },
    { 0xC34918, 0xC34E07, 0, 0 },
    { 0xC3496E, 0xC34E5C, 0, 0 },
    { 0xC3497C, 0xC34E6A, 0, 0 },
    { 0xC349FA, 0xC34ED6, 0, TALL },
    { 0xC3492D, 0xC34E1A, 0, 0 },
    { 0xC34935, 0xC34E22, 0, 0 },
    { 0xC3493A, 0xC34E27, 0, 0 },
    { 0xC34940, 0xC34E2C, 0, 0 },
    { 0xC34949, 0xC34E33, 0, 0 },
    { 0xC34A03, 0xC34EDE, 0, TALL },
    { 0xC34950, 0xC34E3A, 0, 0 },
    { 0xC34959, 0xC34E40, 0, 0 },
    { 0xC34A0B, 0xC34EE4, 0, TALL },
    { 0xC34A13, 0xC34EED, 0, TALL },
    { 0xC34963, 0xC34E56, 0, 0 },
    /* the second page */
    { 0xC34A1C, 0xC34EF4, 3, TALL | STACKED },
    { 0xC34A22, 0xC34EFA, 3, STACKED },
    { 0xC34A28, 0xC34F00, 6, STACKED },
    { 0xC34AA5, 0xC34F7A, 0, STACKED },
    { 0xC34A93, 0xC34F68, 0, STACKED },
    { 0xC34AC9, 0xC34F9D, 0, STACKED },
    { 0xC3419D, 0xC3427E, 0, STACKED },
    { 0xC34AB3, 0xC34F88, 0, STACKED },
    { 0xC34ABA, 0xC34F8F, 0, TALL | STACKED },
    /* the pads */
    { 0xC34AFB, 0xC34FBA, 0, 0 },
    { 0xC34B08, 0xC34FC9, 0, 0 },
    { 0xC34B11, 0xC34FD4, 0, 0 },
    { 0xC34B1A, 0xC34FDF, 0, 0 },
    { 0xC34B23, 0xC34FEA, 0, 0 },
    { 0xC34B2C, 0xC34FF5, 0, 0 },
    { 0xC34B35, 0xC35000, 0, 0 },
    { 0xC34B3E, 0xC3500B, 0, 0 },
    { 0xC34B47, 0xC35016, 0, 0 },
    /* the parties and the last battle's order */
    { 0xC37AAE, 0xC3823D, 0, TALL },
    { 0xC37A95, 0xC38229, 0, TALL },
    { 0xC37AB7, 0xC38244, 0, TALL },
    { 0xC37ACE, 0xC38258, 0, TALL },
    { 0xC379C9, 0xC3815D, 3, 0 },
    { 0xC379DE, 0xC38172, 0, 0 },
    { 0xC379E2, 0xC38176, 0, 0 },
    { 0xC3AC84, 0xC3B5F4, 3, TALL },
    /* the buttons, of the Japanese version only */
    { 0, 0xC34E48, 0, 0 },
    { 0, 0xC34E4F, 0, 0 },
    { 0, 0xC35021, 8, TALL },
    { 0, 0xC35031, 7, 0 },
    { 0, 0xC3503F, 7 * 6, TALL },
};

static void pack_party_texts(void)
{
    Texts texts = { 0 };
    for (size_t i = 0; i < COUNT(PARTY_TEXTS); i++) {
        const TextRow *row = &PARTY_TEXTS[i];
        uint32_t place = ver(row->us, row->japanese);
        if (!place) {
            continue;
        }
        if (row->count) {
            add_texts(&texts, place, row->count, row->how);
        } else {
            add_text(&texts, place, row->how);
        }
    }
    pack_texts("party_texts", &texts);
}

/* The three kinds of magic: their names, and how each order has them, from the top. */
static void pack_magic_orders(void)
{
    uint32_t letters = ver(10, 4);
    Bytes names = { 0 }, orders = { 0 };
    for (uint32_t n = 0; n < 3; n++) {
        put_rom(&names, ver(0xC34AD3, 0xC34FA7) + n * letters, letters);
        put8(&names, 0);
    }
    pack_bytes("magic_kind_names", &names, letters + 1);
    for (uint32_t n = 0; n < 6; n++) {
        for (uint32_t line = 0; line < 3; line++) {
            put8(&orders, (int)(rom8(ver(0xC340D2, 0xC341B3) + 4 * n + line) / letters));
        }
    }
    pack_bytes("config_magic_orders", &orders, 3);
}

/* Pairs of an old column and the new one, as the new ones by the old. */
static void pack_by_column(const char *name, uint32_t place, uint32_t columns)
{
    Bytes out = { 0 };
    put_zeros(&out, columns);
    for (uint32_t n = 0; n < columns; n++) {
        uint32_t old = rom8(place + n * 2);
        if (old >= columns) {
            fail("%s: a column that is not there", name);
        }
        out.data[old] = rom8(place + n * 2 + 1);
    }
    pack_bytes(name, &out, 1);
}

static void pack_places(const char *name, uint32_t across, uint32_t down, uint32_t count)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put8(&out, rom8(across + n));
        put8(&out, rom8(down + n));
    }
    pack_bytes(name, &out, 2);
}

void convert_menu_party(void)
{
    pack_party_texts();
    pack_magic_orders();
    pack_rom("config_bar_colours", 0xD8E880, 16, 2);
    Bytes out = { 0 };
    for (uint32_t design = 0; design < 8; design++) {   /* the first colour of a design's 16 is not used */
        put_rom(&out, 0xED1C02 + 32 * design, 14);
    }
    pack_bytes("window_first_colours", &out, 14);
    Pictures pictures = { 0 };
    add_pictures_named(&pictures, ver(0xC339C7, 0xC33A9B), 2);
    pack_pictures("party_pictures", &pictures);

    /* the order of PARTY_BOX_ */
    out = (Bytes){ 0 };
    put_boxes(&out, ver(0xC331BB, 0xC33256), 7);
    put_boxes(&out, ver(0xC339E2, 0xC33AB6), 2);
    put_boxes(&out, ver(0xC348F3, 0xC34A28), 1);
    put_boxes(&out, ver(0xC37598, 0xC37D2C), 8);
    put_boxes(&out, ver(0xC3AB49, 0xC3B4B9), 1);
    if (g_japanese) {
        put_boxes(&out, 0xC34A7C, 2);
    }
    pack_bytes("party_boxes", &out, 4);

    /* the order of PARTY_HANDS_ */
    const Hand hands[] = {
        { ver(0xC374BE, 0xC37C52), 16 }, { ver(0xC374E3, 0xC37C77), 4 },  { ver(0xC374F0, 0xC37C84), 8 },
        { ver(0xC37505, 0xC37C99), 12 }, { ver(0xC3AC63, 0xC3B5D3), 14 },
    };
    pack_hands("party_hand_layouts", "party_hand_places", hands, COUNT(hands));

    pack_line_runs("main_menu_lines", ver(0xC336C2, 0xC3378A));
    pack_line_runs("group_vitals_lines", ver(0xC375E4, 0xC37D78));
    pack_mask_lines("config_mask_lines", ver(0xC33A7A, 0xC33B4E));
    pack_mask_lines("pads_mask_lines", ver(0xC348C7, 0xC349FC));
    if (g_japanese) {
        pack_line_runs("buttons_lines", 0xC34AA3);
    }

    pack_by_column("group_columns_down", ver(0xC37466, 0xC37BFA), 8);
    pack_by_column("group_columns_up", ver(0xC37476, 0xC37C0A), 6);
    pack_places("group_pool_figures", ver(0xC376CA, 0xC37E5E), ver(0xC376DA, 0xC37E6E), 16);
    pack_places("group_figures", ver(0xC378E3, 0xC38077), ver(0xC378E7, 0xC3807B), 4);
    out = (Bytes){ 0 };
    put_vitals(&out, ver(0xC379E6, 0xC3817A));
    pack_bytes("group_vitals_places", &out, 15);
}
