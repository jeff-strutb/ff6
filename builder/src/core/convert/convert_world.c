/* convert_world.c: the world maps, flying and riding over them, and their scenes (src/data/world_*_tables.h). */
#include "parts.h"

#define TILE 64                 /* bytes of a struct Tile */
#define CELL 6                  /* bytes of a Cell */

/* ---- flying and riding ---- */

/* Each picture is a count, then for each part its place across and down and the two bytes of a sprite. */
static void pack_world_pictures(void)
{
    Bytes shapes = { 0 }, parts = { 0 };
    for (uint32_t n = 0; n < 108; n++) {
        uint32_t place = ver(0xEE5816, 0xEE5810) + rom16(ver(0xEE573E, 0xEE5738) + n * 2);
        uint32_t count = rom8(place);
        put16(&shapes, (int)(parts.size / 8));
        put16(&shapes, (int)count);
        for (uint32_t part = 0; part < count; part++) {
            int sprite = rom16(place + 3 + part * 4);
            put_rom(&parts, place + 1 + part * 4, 2);
            put16(&parts, sprite & 0x1FF);
            put8(&parts, sprite >> 9 & 7);
            put8(&parts, sprite >> 12 & 3);
            put8(&parts, sprite >> 14 & 1);
            put8(&parts, sprite >> 15);
        }
    }
    pack_bytes("world_picture_shapes", &shapes, 4);
    pack_bytes("world_picture_parts", &parts, 8);
}

static void pack_airship(void)
{
    /* The table has a row for flying straight on, one for turning right and one for turning left, from 1, 5 and 9 on;
     * in each are level flight, climbing and sinking. */
    static const uint8_t TURNING[] = { 5, 1, 9 }, CLIMBING[] = { 2, 0, 1 };
    Bytes out = { 0 };
    for (int turning = 0; turning < 3; turning++) {
        for (int climbing = 0; climbing < 3; climbing++) {
            put8(&out, rom8(ver(0xEE4566, 0xEE4560) + TURNING[turning] + CLIMBING[climbing]));
        }
    }
    pack_bytes("world_airship_attitudes", &out, 3);

    /* Rows of six that lie one after the other, the last stage of one being the rest of the next. */
    out = (Bytes){ 0 };
    for (uint32_t height = 0; height < 7; height++) {
        put_rom(&out, ver(0xEE5196, 0xEE5190) + height * 6, 7);
    }
    pack_bytes("world_spray_pictures", &out, 7);
    pack_rom("beam_puff_pictures", ver(0xEE51A8, 0xEE51A2), 7, 1);
    pack_rom("lone_flyer_pictures", ver(0xEE5350, 0xEE534A), 4, 1);
    pack_rom("world_flier_colours", rom24(0xEEB23C), 16, 2);
    pack_rom("pad_cross_degrees", ver(0xEE6D2F, 0xEE6D29), 11, 2);

    out = (Bytes){ 0 };
    for (uint32_t row = 0; row < 32; row++) {
        put_rom(&out, ver(0xEE98F1, 0xEE98E8) + row * 7, 7);
        put8(&out, 0);
    }
    pack_bytes("boarding_view_steps", &out, 8);
    pack_rom("world_dust_clouds_start", ver(0xEE8066, 0xEE8060), 6, 6);
}

/* The start of another bank of data, which the shaken flight takes for chance: a byte for each second frame. */
static void pack_chance(void)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 271; n++) {
        int byte = rom8(0xE00000 + n * 2) & 3;
        put8(&out, (byte < 2 ? byte : 2) - 1);
    }
    pack_bytes("flight_shakes", &out, 1);
}

void convert_world_flight(void)
{
    /* 256 for each of the two worlds, already as GROUND_ bits. */
    pack_rom("world_tile_kinds", ver(0xEE9B14, 0xEE9B0B), 2, 512);
    pack_world_pictures();
    pack_airship();
    pack_chance();
    /* The sine of 0 to 90 degrees, and the cosine of a half turn, which goes on from it. */
    pack_rom("world_sine_table", 0xEFFEF1, 271, 1);
    /* Counted from the start of the event script. */
    static const uint32_t SCRIPTS[] = { 0xEEB269, 0xEEB26C, 0xEEB278, 0xEEB27B };
    Bytes scripts = { 0 };
    for (size_t i = 0; i < COUNT(SCRIPTS); i++) {
        put32(&scripts, rom24(SCRIPTS[i]));
    }
    pack_bytes("world_flight_scripts", &scripts, 16);
}

/* ---- scripts, scenes and underwater rides ---- */

#define HALF 32                 /* rows in a line of the trench's tables */
#define PICTURES 29             /* of the tunnel ride */
#define SIZES 12
#define MIRRORED 12             /* the first ones, whose mirror images take the place of the last ones */

#define GROUND_SQUARES 0x400
#define GROUND_DOTS 0x2000
#define GROUND_GROUPS 0x80

/* A world's ground: the four tiles of each of 256 squares, then 256 tiles of two dots a byte, the lower half first,
 * then the tiles' groups of sixteen colours, two tiles a byte. Puts the tiles with whole colours. */
static void put_ground_tiles(Bytes *out, const Bytes *ground)
{
    if (ground->size < GROUND_SQUARES + GROUND_DOTS + GROUND_GROUPS) {
        fail("a set of ground tiles is %u bytes long", (unsigned)ground->size);
    }
    const uint8_t *dots = ground->data + GROUND_SQUARES, *groups = dots + GROUND_DOTS;
    for (int tile = 0; tile < 256; tile++) {
        int group = (groups[tile / 2] >> (tile & 1 ? 4 : 0) & 15) << 4;
        for (int i = 0; i < 32; i++) {
            put8(out, group | (dots[tile * 32 + i] & 15));
            put8(out, group | dots[tile * 32 + i] >> 4);
        }
    }
}

/* Every picture in its twelve sizes. Each is a byte with its palette and then two dots a byte, the upper half first; an
 * odd last dot has a byte of its own. */
static void pack_tunnel_pictures(void)
{
    static const uint8_t SIDES[SIZES] = { 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3 };
    static uint8_t dots[PICTURES][SIZES][16 * 16];
    Bytes data = unpack_from(0xEEB215);
    size_t at = 0;
    for (int picture = 0; picture < PICTURES; picture++) {
        for (int size = 0; size < SIZES; size++) {
            size_t count = (size_t)SIDES[size] * SIDES[size];
            if (at + 1 + (count + 1) / 2 > data.size) {
                fail("the tunnel's pictures break off");
            }
            int palette = data.data[at++];
            for (size_t i = 0; i < count; i++) {
                int dot = i & 1 ? data.data[at + i / 2] & 15 : data.data[at + i / 2] >> 4;
                dots[picture][size][i] = (uint8_t)(dot ? dot | palette : 0);
            }
            at += (count + 1) / 2;
        }
    }
    for (int picture = 0; picture < MIRRORED; picture++) {
        for (int size = 0; size < SIZES; size++) {
            int side = SIDES[size];
            for (int i = 0; i < side * side; i++) {
                dots[PICTURES - MIRRORED + picture][size][i]
                    = dots[picture][size][i / side * side + side - 1 - i % side];
            }
        }
    }
    Blocks blocks = { 0 };
    for (int picture = 0; picture < PICTURES; picture++) {
        for (int size = 0; size < SIZES; size++) {
            put(&blocks.data, dots[picture][size], (size_t)SIDES[size] * SIDES[size]);
            block_ends(&blocks);
        }
    }
    pack_blocks("tunnel_pictures", &blocks);
}

static void pack_unpacked_tiles(const char *name, Bytes data)
{
    Bytes out = { 0 };
    put_tiles(&out, data.data, data.size, 4);
    pack_bytes(name, &out, TILE);
}

static void pack_trench(void)
{
    pack_rom("trench_course", ver(0xEE2EF2, 0xEE2EEC), 52, 5);
    Bytes out = { 0 };
    for (uint32_t at = 0; at < 13 * HALF; at += HALF) {
        put_rom(&out, ver(0xEE2692, 0xEE268C) + at, HALF);
        put_rom(&out, ver(0xEE2832, 0xEE282C) + at, HALF);
    }
    pack_bytes("trench_bends_down", &out, 2 * HALF);
    pack_rom("trench_bend_parts", ver(0xEE2A12, 0xEE2A0C), 1, HALF);
    pack_rom("trench_bends_across", ver(0xEE2A32, 0xEE2A2C), 3, HALF);
    pack_rom("trench_shape_lines", ver(0xEE2A92, 0xEE2A8C), 5, HALF);

    /* Dots of the tunnel's rows: across, down, and the picture, which the cartridge has as a place in a table of 24
     * bytes each. */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 20 * 12; n++) {
        const uint8_t *dot = rom_at(ver(0xEE2B32, 0xEE2B2C) + n * 4, 4);
        put(&out, dot, 2);
        put8(&out, word_at(dot, 2) / 24);
    }
    pack_bytes("trench_shapes", &out, 12 * 3);
    pack_rom("trench_row_scales", ver(0xEE29D1, 0xEE29CB), 40, 1);
    pack_rom("trench_bend_scales", ver(0xEE29F9, 0xEE29F3), 25, 1);
}

void convert_world_rides(void)
{
    pack_rom("random_table", 0xC0FD00, 256, 1);
    pack_rom("event_battle_groups", 0xCF5000, 256, 4);
    pack_rom("world_color_sets", 0xD2EC00, 4, 256);
    pack_unpacked_tiles("world_party_sprites_1", unpack_from(0xEEB20C));
    pack_unpacked_tiles("world_party_sprites_2", unpack_from(0xEEB251));
    pack_unpacked_tiles("world_more_sprites", unpack_from(0xEEB245));

    Bytes ground = unpack_from(0xEEB22A), dots = { 0 };
    put_ground_tiles(&dots, &ground);
    Bytes map = unpack_from(0xEEB227), colours = unpack(0xD8E6BA);
    pack_bytes("sea_floor_map", &map, 128);
    pack("sea_floor_squares", ground.data, GROUND_SQUARES, 4);
    pack_bytes("sea_floor_tiles", &dots, TILE);
    pack_bytes("sea_floor_colours", &colours, 2);
    pack_rom("sea_floor_songs", ver(0xEE8397, 0xEE8391), 2, 1);

    pack_rom("blast_records", 0xEE100E, 9, 12);
    pack_unpacked_tiles("beam_scene_tiles", unpack(0xD8DFB8));
    Bytes words = unpack(0xD8E5BF), cells = { 0 };
    for (size_t at = 0; at + 1 < words.size; at += 2) {
        put_cell(&cells, word_at(words.data, at));
    }
    pack_bytes("beam_scene_map", &cells, 32 * CELL);
    pack_rom("beam_scene_colours", rom24(0xEEB236), 16, 2);
    pack_rom("far_flight_colours", rom24(0xEEB254), 128, 2);

    pack_trench();
    pack_tunnel_pictures();
    pack_rom("tunnel_colours", rom24(0xEEB21B), 256, 2);
    pack_rom("tunnel_song", ver(0xEE8395, 0xEE838F), 1, 1);
}

/* ---- the ground ---- */

#define TRIGGER_MAPS 416
#define TRIGGER_BYTES 5
#define WORLDS 2
#define SKY_CELLS (2 * 32 * 32)

/* The packed tiles that the pointer at a place leads to, decoded. A last tile cut short is filled up. */
static void pack_art(const char *name, uint32_t pointer)
{
    Bytes data = unpack_from(pointer);
    put_zeros(&data, (32 - data.size % 32) % 32);
    pack_unpacked_tiles(name, data);
}

/* The sky above the horizon: its tiles, and its map of two halves of 32 by 32 cells. */
static void pack_sky(void)
{
    Bytes words = unpack_from(0xEEB209), cells = { 0 };
    if (words.size < SKY_CELLS * 2) {
        fail("the map of the sky is %u bytes long", (unsigned)words.size);
    }
    for (size_t i = 0; i < SKY_CELLS; i++) {
        put_cell(&cells, word_at(words.data, i * 2));
    }
    pack_art("world_sky_art", 0xEEB206);
    pack_bytes("world_sky_cells", &cells, CELL);
}

/* The lists of tiles that start scripts: a word for each map, then five bytes an entry. */
static void pack_triggers(void)
{
    uint32_t table = 0xC40000, first = 2 * (TRIGGER_MAPS + 1), end = first;
    Bytes starts = { 0 }, rows = { 0 };
    for (uint32_t n = 0; n <= TRIGGER_MAPS; n++) {
        end = rom16(table + n * 2);
        if (end < first || (end - first) % TRIGGER_BYTES) {
            fail("a list of triggers does not start at an entry");
        }
        put16(&starts, (int)((end - first) / TRIGGER_BYTES));
    }
    pack_bytes("map_trigger_starts", &starts, 2);
    for (uint32_t at = table + first; at < table + end; at += TRIGGER_BYTES) {
        put32(&rows, rom24(at + 2));
        put_rom(&rows, at, 2);
        put_zeros(&rows, 2);
    }
    pack_bytes("map_triggers", &rows, 8);
}

/* For each world pairs of an event flag and a piece of map: its corner, its size in one byte, its squares. The pieces
 * of both worlds are counted from the first world's list. */
static void pack_map_changes(void)
{
    uint32_t lists = 0xEEB260;
    Bytes starts = { 0 }, rows = { 0 }, pieces = { 0 };
    put16(&starts, 0);
    for (uint32_t world = 0; world < WORLDS; world++) {
        for (uint32_t at = rom24(lists + world * 3); at < rom24(lists + world * 3 + 3); at += 4) {
            uint32_t piece = rom24(lists) + rom16(at + 2);
            const uint8_t *corner = rom_at(piece, 3);
            int width = corner[2] >> 4, height = corner[2] & 15;
            if (width == 0 || height == 0 || corner[0] + width > 256 || corner[1] + height > 256) {
                fail("a piece of map does not lie on the map: %06X", (unsigned)piece);
            }
            put32(&rows, (uint32_t)pieces.size);
            put16(&rows, rom16(at) & 0x7FFF);
            put(&rows, corner, 2);
            put8(&rows, width);
            put8(&rows, height);
            put_zeros(&rows, 2);
            put_rom(&pieces, piece + 3, (size_t)(width * height));
        }
        put16(&starts, (int)(rows.size / 12));
    }
    pack_bytes("world_map_change_starts", &starts, 2);
    pack_bytes("world_map_changes", &rows, 12);
    pack_bytes("world_map_change_squares", &pieces, 1);
}

void convert_world_ground(void)
{
    static const uint32_t SETS[WORLDS] = { 0xEEB212, 0xEEB21E }, MAPS[WORLDS] = { 0xEEB20F, 0xEEB224 };
    Bytes sets = { 0 }, maps = { 0 };
    pack_triggers();
    pack_rom("object_colour_sets", 0xE68000, 32, 32);
    for (int world = 0; world < WORLDS; world++) {
        Bytes ground = unpack_from(SETS[world]);
        put(&sets, ground.data, GROUND_SQUARES);
        put_ground_tiles(&sets, &ground);
        Bytes map = unpack_sized(rom24(MAPS[world]), 256 * 256);
        put(&maps, map.data, map.size);
    }
    pack_bytes("world_ground_sets", &sets, GROUND_SQUARES + 256 * TILE);
    pack_bytes("world_maps", &maps, 256 * 256);
    pack_map_changes();
    pack_art("world_common_sprites", 0xEEB242);
    pack_art("world_chocobo_sprites", 0xEEB230);
    pack_art("world_more_chocobo_sprites", 0xEEB248);
    pack_art("world_sprites_1", 0xEEB24B);
    pack_art("world_sprites_2", 0xEEB24E);
    pack_sky();

    Bytes out = { 0 };
    put_rom(&out, ver(0xEE8391, 0xEE838B), 4);          /* walking */
    put_rom(&out, ver(0xEE8389, 0xEE8383), 4);          /* the airship */
    put_rom(&out, ver(0xEE838D, 0xEE8387), 4);          /* a chocobo */
    pack_bytes("world_songs", &out, 4);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 3; n++) {
        put32(&out, rom24(0xEEB26F + n * 3));
    }
    pack_bytes("world_ground_scripts", &out, 12);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 128; n++) {
        put8(&out, rom8(ver(0xEE4852, 0xEE484C) + n) != 0);
        put8(&out, rom8(ver(0xEE48D2, 0xEE48CC) + n) != 0);
    }
    pack_bytes("world_pose_halves", &out, 2);
    pack_rom("world_walk_poses", ver(0xEE4842, 0xEE483C), 4, 4);
    pack_rom("world_line_of_distance", ver(0xEE4952, 0xEE494C), 178, 1);
    pack_rom("world_leap_airship_pictures", ver(0xEE4DE3, 0xEE4DDD), 5, 1);

    /* the size of the coarse pixels less one is in the upper half of the byte */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 41; n++) {
        put8(&out, (rom8(0xEE1907 + n) >> 4) + 1);
    }
    pack_bytes("trench_battle_mosaic", &out, 1);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 68; n += 2) {
        put16(&out, rom8(ver(0xEE224E, 0xEE2248) + n) << 8);
        put8(&out, rom8(ver(0xEE224E, 0xEE2248) + n + 1));
        put8(&out, 0);
    }
    pack_bytes("walk_battle_zoom", &out, 4);
}
