/* convert_field.c: the field: its maps, objects, events and main loop (the game's src/data/field_*_tables.h). */
#include <string.h>

#include "bonus_parts.h"

/* ---- the maps ---- */

#define MAPS 415
#define MAP_NUMBER 0x1FF
#define LAYOUTS 350

#define PROPERTIES 0xED8F00
#define PROPERTY_BYTES 33
#define TILE_EXITS 0xDFBB00
#define LONG_EXITS 0xEDF480
#define CHEST_STARTS 0xED82F4
#define CHESTS 0xED8634
#define OBJECTS 0xC41A10
#define ENTRANCE_SCRIPTS 0xD1FA00
#define EVENT_SCRIPTS 0xCA0000
#define SCRIPT_END 0xFE
#define FIRST_OBJECT_FLAG 0x300

void put_properties(Bytes *out, const uint8_t *record)
{
    /* width and height of layers 1, 2 and 3, two bits each */
    const int sizes[3][2] = {
        { record[23] >> 6, record[23] >> 4 & 3 },
        { record[23] >> 2 & 3, record[23] & 3 },
        { record[24] >> 6, record[24] >> 4 & 3 },
    };
    const uint8_t *masks = rom_at(0xC0177A, 4);
    const int starts[3][2] = { { 0, 0 }, { record[18], record[19] }, { record[20], record[21] } };

    for (int layer = 0; layer < 3; layer++) {
        put16(out, (int)bits_at(record + 13, layer * 10, 10));
        put8(out, masks[sizes[layer][0]]);
        put8(out, masks[sizes[layer][1]]);
        put8(out, starts[layer][0]);
        put8(out, starts[layer][1]);
    }
    int flags = record[1];
    put8(out, record[30]);
    put8(out, record[31]);
    put8(out, record[0] & 0x7F);
    put8(out, record[2] & 0x7F);
    put8(out, flags & 3);
    put8(out, record[6] & 3);
    put8(out, record[4]);
    for (int layer = 0; layer < 4; layer++) {
        put8(out, (int)bits_at(record + 7, layer * 7, 7));
    }
    put8(out, (int)bits_at(record + 7, 28, 6));         /* goes on into the byte of the tile sets */
    put8(out, (int)bits_at(record + 11, 2, 7));
    put8(out, (int)bits_at(record + 11, 9, 7));
    put8(out, record[17]);
    put8(out, record[22]);
    put8(out, record[25]);
    put8(out, record[26]);
    put8(out, record[27] & 0x1F);
    put8(out, record[27] >> 5);
    put8(out, record[28]);
    put8(out, record[32]);
    put8(out, record[27] != 0);
    put8(out, record[5] >> 7);
    put8(out, record[2] >> 7);
    put8(out, flags >> 4 & 1);
    put8(out, flags >> 3 & 1);
    put8(out, flags >> 2 & 1);
    put8(out, flags >> 5 & 1);
    put8(out, flags >> 7);
}

/* A map's name with the zero that ends it. In the Japanese version a code under 0x20 has a second byte. */
void put_title(Blocks *titles, uint32_t number)
{
    uint32_t place = ver(0xCEF100, 0xE684C0) + rom16(0xE68400 + number * 2);
    int code;
    do {
        code = rom8(place++);
        put8(&titles->data, code);
        if (g_japanese && code != 0 && code < 0x20) {
            put8(&titles->data, rom8(place++));
        }
    } while (code != 0);
    block_ends(titles);
}

static void pack_titles(void)
{
    Blocks titles = { 0 };
    for (uint32_t n = 0; n < 73; n++) {
        put_title(&titles, n);
    }
    pack_blocks("map_titles", &titles);
}

/* Offsets in the event scripts; 0, where the script rests, for the maps whose script is only an end. */
static void pack_entrance_scripts(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < MAPS; n++) {
        uint32_t offset = rom24(ENTRANCE_SCRIPTS + n * 3);
        put32(&out, rom8(EVENT_SCRIPTS + offset) == SCRIPT_END ? 0 : offset);
    }
    pack_bytes("map_entrance_scripts", &out, 4);
}

/* Two layers' own speeds, signed and in sixteenths of a dot, then their shares. */
static void pack_movements(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 24; n++) {
        for (uint32_t layer = 0; layer < 4; layer += 2) {
            uint32_t place = 0xC0FE40 + n * 8 + layer;
            put16(&out, rom8s(place) * 16);
            put16(&out, rom8s(place + 1) * 16);
            put_rom(&out, place + 4, 2);
        }
    }
    pack_bytes("layer_movements", &out, 12);
}

/* The offsets of each map's entries, and of the end, as numbers of entries of `size` bytes. Gives the end's. */
static uint32_t pack_runs(const char *name, uint32_t offsets, int first, int size)
{
    Bytes starts = { 0 };
    int start = 0;
    for (uint32_t n = 0; n <= MAPS; n++) {
        int offset = rom16(offsets + n * 2) - first;
        if (offset < 0 || offset % size) {
            fail("%s: an offset lies inside an entry", name);
        }
        start = offset / size;
        put16(&starts, start);
    }
    pack_bytes(name, &starts, 2);
    return (uint32_t)start;
}

static void put_destination(Bytes *out, const uint8_t *entry)
{
    put16(out, word_at(entry, 0) & MAP_NUMBER);
    put8(out, entry[1] & 0xFE);
    put8(out, entry[2]);
    put8(out, entry[3]);
    put8(out, 0);
}

void put_long_exit(Bytes *out, const uint8_t *entry)
{
    put(out, entry, 2);
    put8(out, entry[2] & 0x7F);
    put8(out, entry[2] >> 7);
    put_destination(out, entry + 3);
}

static void pack_exits(void)
{
    uint32_t first = rom16(TILE_EXITS);
    uint32_t count = pack_runs("tile_exit_starts", TILE_EXITS, (int)first, 6);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        const uint8_t *entry = rom_at(TILE_EXITS + first + n * 6, 6);
        put(&out, entry, 2);
        put_destination(&out, entry + 2);
    }
    pack_bytes("tile_exits", &out, 8);

    first = rom16(LONG_EXITS);
    count = pack_runs("long_exit_starts", LONG_EXITS, (int)first, 7);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < count; n++) {
        put_long_exit(&out, rom_at(LONG_EXITS + first + n * 7, 7));
    }
    pack_bytes("long_exits", &out, 10);
}

void put_chest(Bytes *out, const uint8_t *chest)
{
    int high = chest[3], kind = high & 0x80 ? 1 : high & 0x40 ? 2 : high & 0x20 ? 3 : 0;
    bool shoes = kind == 2 && chest[4] == ITEM_SPRINT_SHOES;
    put(out, chest, 2);
    put16(out, word_at(chest, 2) & 0x1FF);
    put8(out, shoes ? 1 : kind);
    put8(out, shoes ? SHOES_MONEY : chest[4]);
}

static void pack_chests(void)
{
    uint32_t count = pack_runs("chest_starts", CHEST_STARTS, 0, 5);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put_chest(&out, rom_at(CHESTS + n * 5, 5));
    }
    pack_bytes("chests", &out, 6);

    static const uint32_t PATCHES[] = { 0xC04D0C, 0xC04E06, 0xC04E0A, 0xC04E0E };
    out = (Bytes){ 0 };
    for (size_t i = 0; i < COUNT(PATCHES); i++) {
        size_t size = (size_t)rom8(PATCHES[i]) * rom8(PATCHES[i] + 1);
        size = size < 6 ? size : 6;
        put_rom(&out, PATCHES[i], 2 + size);
        put_zeros(&out, 6 - size);
    }
    pack_bytes("tile_patches", &out, 8);
}

void put_map_object(Bytes *out, const uint8_t *record)
{
    int vehicle = record[7] >> 6;
    int marked = record[4] >> 7;        /* a vehicle with its rider, or without a vehicle the special kind */
    /* of the special kind only, in place of the event */
    int down = record[2] & 1, rides = record[2] >> 1 & 1;
    int shift = (record[1] >> 5) * (rides ? 16 : 2);
    int layer = record[7] >> 4 & 3;

    put32(out, bits_at(record, 0, 18));
    put16(out, FIRST_OBJECT_FLAG + (int)bits_at(record + 2, 6, 10));
    put8(out, record[4] & 0x7F);
    put8(out, record[5] & 0x3F);
    put8(out, record[6]);
    put8(out, record[2] >> 2 & 7);
    put8(out, record[5] >> 6);
    put8(out, record[7] & 0x0F);
    put8(out, record[8] & 3);
    put8(out, layer < 2 ? layer : 2);
    put8(out, vehicle);
    put8(out, record[8] >> 3 & 3);
    put8(out, record[8] >> 5);
    put8(out, marked && vehicle != 0);
    put8(out, marked && vehicle == 0);
    put8(out, record[2] >> 5 & 1);
    put8(out, record[8] >> 2 & 1);
    put8(out, record[0] & 0x7F);
    put8(out, record[0] >> 7);
    put8(out, rides);
    put8(out, record[1] & 0x1F);
    put8(out, down ? 0 : shift);
    put8(out, down ? shift : 0);
    put8(out, 0);
}

static void pack_objects(void)
{
    uint32_t first = rom16(OBJECTS);
    uint32_t count = pack_runs("map_object_starts", OBJECTS, (int)first, 9);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put_map_object(&out, rom_at(OBJECTS + first + n * 9, 9));
    }
    pack_bytes("map_objects", &out, 28);
    pack_rom("object_shown_flags_new_game", 0xC0E0A0, 128, 1);
}

static void pack_layers(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 42; n++) {
        Bytes block = unpack_sized(0xD9A800 + rom16(0xD9CD10 + n * 2), 512);
        put(&out, block.data, block.size);
    }
    pack_bytes("map_tile_properties", &out, 512);

    /* a set can go on into the next 64 KB of the cartridge */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 82; n++) {
        put_rom_tiles(&out, 0xDFDB00 + rom24(0xDFDA00 + n * 3), 0x2000, 4);
    }
    pack_bytes("map_graphics", &out, 256 * 64);

    /* a tile set is four times 256 cells, a corner of all the tiles after the other, the low bytes before the high
     * ones */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 75; n++) {
        Bytes block = unpack_sized(0xDE0000 + rom24(0xDFBA00 + n * 3), 2048);
        for (int tile = 0; tile < 256; tile++) {
            for (int corner = 0; corner < 4; corner++) {
                int at = corner * 256 + tile;
                put_cell(&out, block.data[at] | block.data[1024 + at] << 8);
            }
        }
    }
    pack_bytes("map_tile_sets", &out, 256 * 4 * 6);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 18; n++) {
        Bytes block = unpack_sized(0xE68780 + rom24(0xE6CD60 + n * 3), 0x1040);
        for (int i = 0; i < 64; i++) {
            put8(&out, block.data[i] >> 2 & 7);
        }
        put_tiles(&out, block.data + 64, block.size - 64, 2);
    }
    pack_bytes("layer3_graphics", &out, 64 + 256 * 64);

    pack_rom("map_palettes", 0xEDC480, 48, 256);
}

/* Each set has sixteen groups, eight that move and eight that do not. The still ones of set 18 are missing, the table
 * ends before them; they are empty. */
static void pack_moving_tiles(void)
{
    enum { EMPTY = 0x10000 };
    uint32_t starts = ver(0xC091D5, 0xC0910A);
    uint32_t table = ver(0xC091FF, 0xC09134), end = ver(0xC0979F, 0xC096D4);
    Found places = { 0 };               /* of the pictures, each once */
    Bytes sets = { 0 }, pictures = { 0 };
    int count = 0;

    for (uint32_t set = 0; set < 20; set++) {
        for (uint32_t group = 0; group < 16; group++) {
            uint32_t place = table + rom16(starts + set * 2) + group * 10;
            if (group < 8) {
                put_rom(&sets, place, 2);
            }
            for (uint32_t frame = 0; frame < (group < 8 ? 4 : 1); frame++) {
                uint32_t offset = group < 8 || place < end ? rom16(place + 2 + frame * 2) : EMPTY;
                int picture = *found_number(&places, offset, count);
                if (picture == count) {
                    static const uint8_t NOTHING[128];
                    put_tiles(&pictures, offset == EMPTY ? NOTHING : rom_at(0xE60000 + offset, 128), 128, 4);
                    count++;
                }
                put16(&sets, picture);
            }
        }
    }
    pack_bytes("moving_tile_sets", &sets, 96);
    pack_bytes("moving_tile_pictures", &pictures, 256);

    Bytes rows = { 0 };
    for (uint32_t n = 0; n < 6; n++) {
        const uint8_t *row = rom_at(ver(0xC097AD, 0xC096E2) + rom16(end + n * 2), 20);
        put(&rows, row, 2);
        for (size_t i = 1; i < 10; i++) {
            if (word_at(row, i * 2) % 16) {
                fail("a phase of layer 3 does not begin at a tile");
            }
            put16(&rows, word_at(row, i * 2) / 16);
        }
    }
    pack_bytes("layer3_animations", &rows, 20);

    Bytes tiles = { 0 };
    for (uint32_t n = 0; n < 6; n++) {
        Bytes block = unpack_sized(0xE6CDC0 + rom24(0xE6CDA0 + n * 3), 0x1000);
        put_tiles(&tiles, block.data, block.size, 2);
    }
    pack_bytes("layer3_animation_tiles", &tiles, 256 * 64);
}

/* The places and lengths in the table count bytes of colours, the lengths two too few. */
static void pack_moving_colours(void)
{
    Bytes rows = { 0 };
    for (uint32_t n = 0; n < 20; n++) {
        const uint8_t *row = rom_at(ver(0xC09825, 0xC0975A) + n * 6, 6);
        put8(&rows, row[0] < 0x80 ? row[0] >> 4 : 4);
        put8(&rows, row[0] & 0x0F);
        put8(&rows, row[1]);
        put8(&rows, row[2] / 2);
        put8(&rows, row[3] / 2 + 1);
        put8(&rows, word_at(row, 4) / 2);
    }
    pack_bytes("palette_cycles", &rows, 12);
    pack_rom("palette_cycle_colours", 0xE6F200, 256, 2);
    pack_rom("palette_glow_shares", ver(0xC08DF2, 0xC08D27), 18, 1);
}

void put_overlay(Bytes *out, uint32_t number)
{
    Bytes block = unpack_sized(0xC0F500 + rom16(0xC0F4A0 + number * 2), 272);
    put(out, block.data, 16);
    for (int i = 16; i < 272; i++) {
        int cover = block.data[i];
        put8(out, cover == 0xFF ? 0 : 0xC0 + (cover & 0x3F));
        put8(out, cover == 0xFF ? 0 : cover >> 6 & 1);
        put8(out, cover == 0xFF ? 0 : cover >> 7);
    }
}

/* Four places in a store of tiles of one bit a dot. */
void put_overlay_picture(Bytes *out, uint32_t number)
{
    for (uint32_t n = 0; n < 4; n++) {
        put_rom_tiles(out, 0xC0E2A0 + rom16(0xC0EEA0 + (number * 4 + n) * 2), 8, 1);
    }
}

static void pack_overlays(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 44; n++) {
        put_overlay(&out, n);
    }
    pack_bytes("map_overlays", &out, 784);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 256; n++) {
        put_overlay_picture(&out, n);
    }
    pack_bytes("overlay_pictures", &out, 256);

    /* three bytes a piece: across, down, tile */
    pack_rom("overlay_stair_pieces", ver(0xC0C9ED, 0xC0C91F), 5, 9);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 5; n++) {
        put_rom(&out, ver(0xC0CC7D, 0xC0CBAF) + rom8(ver(0xC0CC73, 0xC0CBA5) + n), 6);
    }
    pack_bytes("overlay_move_pieces", &out, 6);
}

void convert_field_map(void)
{
    Blocks layouts = { 0 };
    for (uint32_t n = 0; n < LAYOUTS; n++) {
        Bytes block = unpack(0xD9D1B0 + rom24(0xD9CD90 + n * 3));
        put(&layouts.data, block.data, block.size);
        block_ends(&layouts);
    }
    pack_blocks("map_layouts", &layouts);

    Bytes records = { 0 };
    for (uint32_t n = 0; n < MAPS; n++) {
        put_properties(&records, rom_at(PROPERTIES + n * PROPERTY_BYTES, PROPERTY_BYTES));
    }
    pack_bytes("map_property_records", &records, 48);
    pack_titles();
    pack_entrance_scripts();
    pack_movements();
    pack_exits();
    pack_chests();
    pack_objects();
    pack_layers();
    pack_moving_tiles();
    pack_moving_colours();
    pack_overlays();
}

/* ---- the map objects' pictures and movement, and what the characters' levels bring ---- */

#define PICTURES 0xD50000       /* of people and things, set after set, then the tiles all maps share */
#define PICTURES_END 0xD84C00
#define TILE_BYTES 32
#define PICTURE_SETS 165
#define POSES 64                /* each also mirrored */
#define MIRRORED 0x40           /* in a half's attributes */
#define START_BYTES 22
#define PIECE_BYTES 6           /* VehiclePiece */

/* A 16 by 16 piece from the cartridge's sprite word: tile, palette, priority, flipped across, flipped down. */
static void put_piece(Bytes *out, int word)
{
    put16(out, word & 0x1FF);
    put8(out, word >> 9 & 7);
    put8(out, word >> 12 & 3);
    put8(out, word >> 14 & 1);
    put8(out, word >> 15 & 1);
}

/* So many times the four quarters of a vehicle, each from a table of its own: upper left and right, lower left and
 * right. */
static void pack_quarters(const char *name, const uint32_t places[4], uint32_t count, size_t element)
{
    Bytes out = { 0 };
    for (uint32_t i = 0; i < count; i++) {
        for (int quarter = 0; quarter < 4; quarter++) {
            put_piece(&out, rom16(places[quarter] + i * 2));
        }
    }
    pack_bytes(name, &out, element);
}

/* Four steps: the sway across and down and the bob, then the swaying piece, the upper and the lower one. */
static void pack_chocobo_steps(const char *name, const uint32_t places[6])
{
    Bytes out = { 0 };
    for (uint32_t i = 0; i < 4; i++) {
        for (int figure = 0; figure < 3; figure++) {
            put8(&out, rom16s(places[figure] + i * 2));
        }
        put8(&out, 0);
        for (int piece = 3; piece < 6; piece++) {
            put_piece(&out, rom16(places[piece] + i * 2));
        }
    }
    pack_bytes(name, &out, 4 + 3 * PIECE_BYTES);
}

static void pack_object_pictures(void)
{
    Bytes out = { 0 };
    put_rom_tiles(&out, PICTURES, PICTURES_END - PICTURES, 4);
    pack_bytes("object_tiles", &out, 64);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < PICTURE_SETS; n++) {
        uint32_t low = rom16(ver(0xC0D0F2, 0xC0D024) + n * 2);
        uint32_t bank = rom8(ver(0xC0D23C, 0xC0D16E) + n * 2);
        put16(&out, (int)(((bank << 16 | low) - PICTURES) >> 5));
    }
    pack_bytes("object_picture_sets", &out, 2);

    out = (Bytes){ 0 };
    for (uint32_t pose = 0; pose < POSES * 2; pose++) {
        uint32_t offsets = ver(0xC0CE3A, 0xC0CD6C) + pose % POSES * 12;
        for (uint32_t i = 0; i < 6; i++) {
            put16(&out, rom16(offsets + i * 2) / TILE_BYTES);
        }
        put8(&out, (rom8(ver(0xC0CD3A, 0xC0CC6C) + pose) & MIRRORED) != 0);
        put8(&out, (rom8(ver(0xC0CDBA, 0xC0CCEC) + pose) & MIRRORED) != 0);
    }
    pack_bytes("poses", &out, 14);

    pack_rom("walk_pictures", 0xC0581D, 4, 4);
    pack_rom("vehicle_pictures", 0xC0580D, 4, 4);
    pack_rom("standing_pictures", 0xC0582D, 4, 1);
    pack_rom("clock_pictures", 0xC05831, 8, 1);
    pack_rom("portrait_tile_order", 0xC051DA, 25, 1);
}

static void pack_vehicles(void)
{
    static const uint32_t ARMOR[] = { 0xC05EB6, 0xC05ED6, 0xC05EF6, 0xC05F16 };
    static const uint32_t RAFT[] = { 0xC0609A, 0xC060A2, 0xC060AA, 0xC060B2 };
    static const uint32_t RIGHT[] = { 0xC063D5, 0xC063CD, 0xC063E5, 0xC063DD };
    static const uint32_t LEFT[] = { 0xC064CD, 0xC064D5, 0xC064DD, 0xC064E5 };
    static const uint32_t BEHIND[] = { 0xC061E0, 0xC061E8, 0xC061F0, 0xC061F8, 0xC06208, 0xC06210 };
    static const uint32_t FRONT[] = { 0xC062B9, 0xC062C1, 0xC062C9, 0xC062D1, 0xC062E1, 0xC062E9 };

    pack_quarters("armor_pictures", ARMOR, 16, 16 * PIECE_BYTES);
    pack_quarters("raft_pictures", RAFT, 4, 4 * PIECE_BYTES);
    pack_quarters("chocobo_right_pictures", RIGHT, 4, 4 * PIECE_BYTES);
    pack_quarters("chocobo_left_pictures", LEFT, 4, 4 * PIECE_BYTES);
    Bytes bob = { 0 };
    for (uint32_t i = 0; i < 4; i++) {
        put8(&bob, rom16s(0xC063C5 + i * 2));
    }
    pack_bytes("chocobo_side_bob", &bob, 1);
    pack_chocobo_steps("chocobo_behind_steps", BEHIND);
    pack_chocobo_steps("chocobo_front_steps", FRONT);
}

static void pack_movement(void)
{
    Bytes out = { 0 };
    for (uint32_t i = 0; i < 16; i++) {
        int across = rom16(0xC07ED4 + i * 2), down = rom16(0xC07F14 + i * 2);
        put8(&out, rom16(0xC07EF4 + i * 2) ? -across : across);
        put8(&out, rom16(0xC07F34 + i * 2) ? -down : down);
        put8(&out, rom8(0xC07F54 + i));
    }
    pack_bytes("direction_moves", &out, 3);
    pack_rom("object_speed_factors", 0xC07ECA, 10, 1);
    pack_rom("jump_curves", 0xC059AD, 2, 64);
}

static void pack_characters(void)
{
    uint32_t changes = ver(0xC0A228, 0xC0A15D);
    Bytes out = { 0 };
    for (uint32_t number = 0; number < 64; number++) {
        const uint8_t *start = rom_at(0xED7CA0 + number * START_BYTES, START_BYTES);
        put(&out, start, 19);
        for (int relic = 19; relic < 21; relic++) {
            put8(&out, start[relic] == ITEM_SPRINT_SHOES ? NO_ITEM : start[relic]);
        }
        put8(&out, start[21] & 3);
        put8(&out, start[21] >> 4 & 1);
        put8(&out, rom8(changes + (start[21] >> 2 & 3)));
    }
    pack_bytes("character_starts", &out, 24);
    pack_rom("character_names", 0xC478C0, 64, 6);
    pack_rom("level_hp_gains", 0xE6F4A0, 98, 1);
    pack_rom("level_mp_gains", 0xE6F502, 98, 1);
    pack_rom("sword_skill_levels", 0xE6F490, 8, 1);
    pack_rom("blitz_levels", 0xE6F498, 8, 1);
    pack_rom("celes_spell_levels", 0xECE3E0, 16, 2);
}

void convert_field_objects(void)
{
    pack_object_pictures();
    pack_vehicles();
    pack_movement();
    pack_characters();
}

/* ---- the event scripts, the messages and their letters ---- */

#define SCRIPTS_SIZE 0x2E600    /* up to the messages' offsets */
#define MESSAGES 3084
#define CODES 0x20              /* script bytes below it are not letters */

/* A code's second byte may be zero too and does not end a message. */
static bool has_second_byte(int code)
{
    return code == 0x11 || code == 0x14 || (code >= 0x16 && code <= 0x18) || (code >= 0x1C && code <= 0x1F);
}

/* The two messages that speak of the Sprint Shoes, without what they say of them: the second page of the one, and the
 * first line of the other's. `from` is where the message begins, and it ends the bytes. */
static void leave_shoes_out(Bytes *bytes, size_t from, uint32_t number)
{
    enum { NEW_LINE = 0x01, NEW_PAGE = 0x13, DOUBLES_MY_SPEED = 184, RELICS_EXPLAINED = 1746 };
    if (number != DOUBLES_MY_SPEED && number != RELICS_EXPLAINED) {
        return;
    }
    size_t page = from, line;
    while (page < bytes->size && bytes->data[page] != NEW_PAGE) {
        page++;
    }
    for (line = page; line < bytes->size && bytes->data[line] != NEW_LINE; line++) {
    }
    if (number == DOUBLES_MY_SPEED && page < bytes->size) {
        bytes->data[page] = 0;
        bytes->size = page + 1;
    } else if (number == RELICS_EXPLAINED && line < bytes->size) {
        memmove(bytes->data + page + 1, bytes->data + line + 1, bytes->size - line - 1);
        bytes->size -= line - page;
    } else {
        fail("message %u is not as expected", (unsigned)number);
    }
}

void put_message(Bytes *out, uint32_t place)
{
    int code;
    do {
        code = rom8(place++);
        put8(out, code);
        if (has_second_byte(code)) {
            put8(out, rom8(place++));
        }
    } while (code != 0);
}

static void pack_messages(void)
{
    uint32_t second_bank_first = rom16(0xCCE600);
    Blocks messages = { 0 };
    for (uint32_t n = 0; n < MESSAGES; n++) {
        uint32_t place = (n < second_bank_first ? 0xCD0000 : 0xCE0000) + rom16(0xCCE602 + n * 2);
        size_t from = messages.data.size;
        put_message(&messages.data, place);
        leave_shoes_out(&messages.data, from, n);
        block_ends(&messages);
    }
    pack_blocks("dialog_messages", &messages);
}

/* Eleven rows of sixteen dots a letter, of which the first four are always empty and left out. */
static void pack_letters(void)
{
    Bytes out = { 0 };
    uint32_t rows = ver(0x100, 0x500) * 11;
    for (uint32_t n = 0; n < rows; n++) {
        /* the letters' widths lie in the place of the codes, or nothing */
        int row = n < CODES * 11 ? 0 : rom16(ver(0xC48E00, 0xC49200) + n * 2);
        for (int dot = 11; dot >= 0; dot--) {
            put8(&out, row >> dot & 1);
        }
    }
    pack_bytes("dialog_font", &out, 11 * 12);
}

/* Letters up to a zero; one of another page has the page's code before it. */
static void pack_phrases(void)
{
    Blocks phrases = { 0 };
    for (uint32_t n = 0; n < 24; n++) {
        uint32_t place = 0xC00000u + rom16(0xC08BB0 + n * 2);
        int code;
        while ((code = rom8(place++)) != 0) {
            put8(&phrases.data, code);
            if (code < CODES) {
                put8(&phrases.data, rom8(place++));
            }
        }
        block_ends(&phrases);
    }
    pack_blocks("dialog_phrases", &phrases);
}

/* The hand: four empty rows, then twelve, each with its shadow a dot to the right in the second plane. */
static void pack_cursor(void)
{
    uint8_t art[32] = { 0 };
    for (uint32_t i = 0; i < 12; i++) {
        int row = rom8(ver(0xC08832, 0xC08767) + i);
        art[8 + i * 2] = (uint8_t)row;
        art[9 + i * 2] = (uint8_t)(row >> 1);
    }
    Bytes out = { 0 };
    put_tiles(&out, art, sizeof art, 2);
    pack_bytes("choice_cursor", &out, 64);
}

static void pack_tints(void)
{
    Bytes out = { 0 };
    for (uint32_t i = 0; i < 4; i++) {
        put8(&out, rom16(ver(0xC0A76C, 0xC0A6A1) + i * 2));
        put8(&out, rom16(ver(0xC0A77C, 0xC0A6B1) + i * 2) >> 5);
        put8(&out, rom16(ver(0xC0A774, 0xC0A6A9) + i * 2) >> 2);        /* as in a colour's upper byte */
    }
    pack_bytes("tint_strengths", &out, 3);
}

void convert_field_events(void)
{
    /* What the game itself writes out behind a call of a map's entrance script: event flag 0x1CF cleared, a frame's
     * rest, and the return. */
    static const uint8_t ENTRANCE_OVER[] = { 0xD3, 0xCF, 0xFD, 0xFE };
    Bytes script = { 0 };
    put_rom(&script, EVENT_SCRIPTS, SCRIPTS_SIZE);
    put(&script, ENTRANCE_OVER, sizeof ENTRANCE_OVER);
    pack_bytes("event_script", &script, 1);
    pack_messages();
    pack_letters();
    pack_rom("letter_widths", 0xC48FC0, ver(0x100, 0x500), 1);
    if (g_japanese) {
        pack_phrases();
    } else {
        pack_rom("letter_pairs", 0xC0DFA0, 128, 2);
    }
    pack_cursor();
    pack_tints();
    pack_rom("shade_masks", ver(0xC0AABB, 0xC0A9F0), 8, 2);
    pack_rom("event_hp_amounts", ver(0xC0AED8, 0xC0AE0D), 8, 2);
}

/* ---- the main loop and the screen ---- */

#define STRENGTH 0x1F   /* the strength in a byte of fixed colour; in these tables always of all three parts, a grey */

/* How one layer uses the two windows: the cartridge has the inverting bit below the enabling one. */
static int window_use(int nibble)
{
    return (nibble >> 1 & 1) | (nibble & 1) << 1 | (nibble >> 3 & 1) << 2 | (nibble >> 2 & 1) << 3;
}

/* Lines of the dialogue window by step of its opening, 1 band to 9, 72 lines each. The cartridge has them one after
 * the other, from the widest step down. */
static void pack_by_step(const char *name, uint32_t place, int widest, int mask)
{
    uint8_t rows[5][72] = { 0 };
    for (int step = widest; step >= 0; step--) {
        for (int line = 0; line < (2 * step + 1) * 8; line++) {
            rows[step][line] = (uint8_t)(rom8(place++) & mask);
        }
    }
    Bytes out = { 0 };
    put(&out, rows, sizeof rows);
    pack_bytes(name, &out, 72);
}

static void pack_encounters(void)
{
    pack_rom("encounter_groups", 0xCF4800, 256, 8);

    Bytes out = { 0 };
    for (uint32_t n = 0; n < 8; n++) {
        put8(&out, rom8(ver(0xC0C27F, 0xC0C1B1) + n));
        put8(&out, rom8(ver(0xC0C27F, 0xC0C1B1) + 8 + n));
        put8(&out, rom8(ver(0xC0C28F, 0xC0C1C1) + n));
        put8(&out, rom8(ver(0xC0C297, 0xC0C1C9) + n));
    }
    pack_bytes("world_grounds", &out, 4);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 2 * 64; n++) {
        put_rom(&out, 0xCF5400 + n * 4, 4);
        for (int ground = 0; ground < 4; ground++) {
            put8(&out, rom8(0xCF5800 + n) >> 2 * ground & 3);
        }
    }
    pack_bytes("world_encounter_squares", &out, 64 * 8);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 512; n++) {
        put8(&out, rom8(0xCF5600 + n));
        put8(&out, rom8(0xCF5880 + (n >> 2)) >> 2 * (n & 3) & 3);
    }
    pack_bytes("map_encounters", &out, 2);

    pack_rom("world_encounter_rates", ver(0xC0C29F, 0xC0C1D1), 4, 8);
    pack_rom("map_encounter_rates", ver(0xC0C2BF, 0xC0C1F1), 4, 8);
}

static void pack_new_game(void)
{
    Bytes out = { 0 };
    int word = rom16(0xC00004);
    put16(&out, word & 0x1FF);
    put8(&out, word >> 8 & 0xFE);
    put_rom(&out, 0xC00006, 2);
    put8(&out, 0);
    pack_bytes("first_map", &out, 6);
    pack_rom("starting_rages", 0xC47AA0, 32, 1);
    pack_rom("starting_lores", 0xE6F564, 3, 1);
    pack_rom("starting_technique_names", ver(0xCF3C40, 0xD1F9D0), 8, 6);
    pack_rom("starting_window_colours", 0xED1C02, 7, 2);
}

static void pack_effects(void)
{
    /* a row: layers 1 and 2, layers 3 and 4, sprites and the colour window, half a byte each; the fourth byte is
     * unused */
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 4; n++) {
        for (uint32_t layer = 0; layer < 6; layer++) {
            put8(&out, window_use(rom8(0xC0067D + n * 4 + layer / 2) >> 4 * (layer & 1) & 0xF));
        }
    }
    pack_bytes("light_windows", &out, 6);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 21; n++) {
        const uint8_t *row = rom_at(0xC0FE00 + n * 3, 3);
        put8(&out, row[0] & 0x3F);
        put8(&out, row[0] >> 7);
        put8(&out, row[0] >> 6 & 1);
        put(&out, row + 1, 2);
    }
    pack_bytes("map_screens", &out, 5);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 30; n++) {
        put8(&out, (rom8(0xC00E82 + n) >> 4) + 1);
    }
    pack_bytes("mosaic_flash", &out, 1);
    pack_rom("shake_masks", 0xC00F45, 4, 1);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 4; n++) {
        if (!(rom8(0xC01143 + n) & 0x80)) {
            fail("a tint that does not grow");
        }
        put8(&out, rom8(0xC01143 + n) & 0x7F);
    }
    pack_bytes("tint_speeds", &out, 1);
    pack_rom("wave_sway", 0xC04567, 32, 2);
    pack_rom("layer3_wave_sway", 0xC045E7, 16, 2);
    pack_rom("sine_table", 0xC2FE6D, 256, 1);
}

/* The low bytes of a table of words. */
static void pack_low_bytes(const char *name, uint32_t place, uint32_t count)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put8(&out, rom16(place + n * 2));
    }
    pack_bytes(name, &out, 1);
}

static void pack_window(void)
{
    /* 28 tiles of 32 bytes for each of the eight designs, one after the other */
    Bytes out = { 0 };
    put_rom_tiles(&out, 0xED0000, 8 * 28 * 32, 4);
    pack_bytes("window_graphics", &out, 28 * 64);

    /* every cell of the frame has palette 7 and priority, and its tile counts from 512 on */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 9 * 32; n++) {
        put_cell(&out, rom8(0xC03701 + n) | 0x3E00);
    }
    pack_bytes("window_frame_cells", &out, 32 * 6);
    pack_rom("dialog_line_cells", 0xC036C1, 64, 1);

    pack_by_step("window_shades", 0xC03CD7, 4, STRENGTH);
    pack_by_step("window_squeeze", 0xC04236, 3, 0xFF);          /* the full window has none */
    pack_low_bytes("window_text_scroll", 0xC04116, 72);
    pack_low_bytes("title_text_scroll", 0xC041F2, 32);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 16; n++) {
        put8(&out, rom8(0xC03CC7 + n) & STRENGTH);
    }
    pack_bytes("soft_edge_shades", &out, 1);
}

static void pack_timer(void)
{
    static const uint8_t DOTS[] = { 0, 1, 3, 2 };       /* the timer has the letters' colours 2 and 3 swapped */
    Bytes out = { 0 };
    put_rom_tiles(&out, ver(0xC48B00, 0xC484F0), 10 * 16, 2);
    put_rom_tiles(&out, ver(0xC48BD0, 0xC48CB0), 16, 2);
    for (size_t i = 0; i < out.size; i++) {
        out.data[i] = DOTS[out.data[i]];
    }
    pack_bytes("timer_digits", &out, 64);
}

void convert_field_frame(void)
{
    pack_encounters();
    pack_new_game();
    pack_effects();
    pack_window();
    pack_timer();
}
