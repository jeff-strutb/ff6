/* convert_btlgfx.c: what a battle looks like: its animations, figures, enemies, windows and words (the game's
 * src/data/btlgfx_*_tables.h). */
#include "bonus_parts.h"

#define DOTS 64                 /* a decoded tile */
#define TILE 32                 /* bytes of one of 16 colours */
#define ANIMATION_BYTES 14      /* an animation's record: the cartridge's tables name one by the byte it begins at */
#define NONE 0xFFFF

static void pack_names(const char *name, uint32_t us, uint32_t japanese, uint32_t count, int us_letters,
                       int japanese_letters)
{
    pack_rom(name, ver(us, japanese), count, g_japanese ? (size_t)japanese_letters : (size_t)us_letters);
}

/* Two tables of bytes side by side. */
static void put_pairs(Bytes *out, uint32_t first, uint32_t second, uint32_t count)
{
    for (uint32_t n = 0; n < count; n++) {
        put8(out, rom8(first + n));
        put8(out, rom8(second + n));
    }
}

/* ---- animations ---- */

#define RECORDS 406
#define WEAPONS 93
#define WEAPONS_SECOND 35
#define WEAPON_BYTES 8
#define HEADERS 0xD4D000        /* of each animation's pictures; the frames' places lie behind them */
#define HEADER_BYTES 6
#define SCRIPTS 0xD00000
#define SCRIPT_BYTES 0xCF50
#define LISTS_4 0xC000          /* in bank D2: lists of tiles, a word each: of 8 colours from 0 on, of 4 from here */
#define LIST_BYTES 64           /* from one list's number to the next */
#define ART 0xD30000            /* tiles of 24 bytes */
#define ART_4 0x7000            /* and of 16, in bank D8 */
#define LONGEST_LIST 160        /* tiles that are taken from a list at most */
#define MOST_PARTS 256          /* a frame that fills its map */
#define FRAME_LIST 84           /* bytes of a frame's sprites where the original builds them */
#define MOST_FRAMES 0x10000

/* An AnimationRecord: its animations' numbers, and for each whether its script starts. */
void put_animation(Bytes *out, const uint8_t *record)
{
    int extra = word_at(record, 11);
    for (size_t part = 0; part < 3; part++) {
        int number = word_at(record, part * 2);
        put16(out, number == NONE ? NONE : number & 0x7FFF);
    }
    put16(out, extra == NONE ? NONE : extra & 0x7FFF);
    for (size_t part = 0; part < 3; part++) {
        put8(out, word_at(record, part * 2) < 0x8000);
    }
    put8(out, extra != NONE && extra >= 0x8000);
    put(out, record + 6, 4);
    put8(out, record[10] & 0x7F);
    put8(out, record[10] >> 7);
    put8(out, record[13]);
    put8(out, 0);
}

/* A WeaponAnimation. In the second table a hit from 0x60 on is an animation 0x200 further. */
void put_weapon(Bytes *out, const uint8_t *record, bool second)
{
    put16(out, record[3] + (second && record[3] >= 0x60 ? 0x200 : 0));
    put16(out, record[0]);
    put16(out, record[1]);
    put8(out, record[2]);
    put8(out, record[4]);
    put8(out, record[5] & 0x7F);
    put8(out, record[5] >> 7);
    put8(out, record[6]);
    put8(out, 0);
}

static void pack_weapons(const char *name, uint32_t place, uint32_t count, bool second)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        put_weapon(&out, rom_at(place + n * WEAPON_BYTES, WEAPON_BYTES), second);
    }
    pack_bytes(name, &out, 12);
}

static int list_tile(TileLists *lists, uint32_t place, int planes)
{
    int fresh = (int)(lists->art.size / DOTS);
    int number = *found_number(&lists->tiles, place, fresh);
    if (number == fresh) {
        put_rom_tiles(&lists->art, place, (size_t)planes * 8, planes);
    }
    return number;
}

/* Where in the uses the list begins. */
int list_start(TileLists *lists, uint32_t number, bool four_colours)
{
    uint32_t place = 0xD20000 | ((number * LIST_BYTES + (four_colours ? LISTS_4 : 0)) & 0xFFFF);
    int fresh = (int)(lists->uses.size / 4);
    int start = *found_number(&lists->starts, place, fresh);
    if (start == fresh) {
        for (uint32_t n = 0; n < LONGEST_LIST; n++) {
            uint32_t word = rom16(place + n * 2);
            put16(&lists->uses,
                  four_colours ? list_tile(lists, 0xD80000 | (((word & 0x3FFF) * 16 + ART_4) & 0xFFFF), 2)
                               : list_tile(lists, ART + (word & 0x1FFF) * 24, 3));
            put8(&lists->uses, word >> 14 & 1);
            put8(&lists->uses, word >> 15);
        }
    }
    return start;
}

/* A frame's parts, two bytes each: place, then tile and mirroring. They end at the next frame's or at 0xFFFF. */
void put_frame_parts(Bytes *parts, uint32_t bank, uint32_t start, uint32_t end)
{
    for (int count = 0; start != end; start += 2) {
        int place = rom8(bank + start), tile = rom8(bank + start + 1);
        if (place == 0xFF && tile == 0xFF) {
            break;
        }
        if (++count > MOST_PARTS) {
            fail("the frame at %04X has no end", (unsigned)start);
        }
        put8(parts, place >> 4);
        put8(parts, place & 15);
        put8(parts, (tile & 0x38) << 2 | (tile & 7) << 1);
        put8(parts, tile >> 6 & 1);
        put8(parts, tile >> 7);
    }
}

/* Each animation's pictures and script, and the frames. */
static void pack_animation_pictures(const Bytes *records)
{
    uint32_t count = ver(650, 649), last = 0;
    bool *owned = memory(MOST_FRAMES + 64);     /* frames of some animation; the others are read as empty */
    bool *on_layer_3 = memory(0x10000);
    TileLists lists = { 0 };
    Bytes pictures = { 0 };
    for (size_t at = 0; at < records->size; at += 20) {
        on_layer_3[word_at(records->data, at + 4)] = true;
    }
    for (uint32_t n = 0; n < count; n++) {
        const uint8_t *header = rom_at(HEADERS + n * HEADER_BYTES, HEADER_BYTES);
        uint32_t number = header[1] | (uint32_t)(header[0] >> 6 & 1) << 8, first = word_at(header, 2);
        int frames = header[0] & 0x3F;
        put32(&pictures, (uint32_t)list_start(&lists, number, header[0] >> 7));
        /* On layer 3 the list is always one of 4 colours, whatever the head says. */
        put32(&pictures, on_layer_3[n] ? (uint32_t)list_start(&lists, number, true) : 0);
        put16(&pictures, rom16(0xD1EAD8 + n * 2));
        put16(&pictures, (int)first);
        put8(&pictures, frames);
        put(&pictures, header + 4, 2);
        put8(&pictures, 0);
        for (int frame = 0; frame < frames; frame++) {
            owned[first + (uint32_t)frame] = true;
            last = first + (uint32_t)frame > last ? first + (uint32_t)frame : last;
        }
    }
    pack_bytes("anim_pictures", &pictures, 16);
    pack_bytes("anim_tile_list", &lists.uses, 4);
    pack_bytes("anim_tiles", &lists.art, DOTS);
    pack_rom("anim_scripts", SCRIPTS, SCRIPT_BYTES, 1);

    Bytes starts = { 0 }, parts = { 0 };
    uint32_t places = HEADERS + count * HEADER_BYTES;
    put32(&starts, 0);
    for (uint32_t n = 0; n <= last; n++) {
        if (owned[n]) {
            put_frame_parts(&parts, 0xD10000, rom16(places + n * 2), rom16(places + n * 2 + 2));
        }
        put32(&starts, (uint32_t)(parts.size / 5));
    }
    pack_bytes("anim_frame_starts", &starts, 4);
    pack_bytes("anim_frame_parts", &parts, 5);
}

void convert_btlgfx_anim_player(void)
{
    Bytes records = { 0 };
    for (uint32_t n = 0; n < RECORDS; n++) {
        put_animation(&records, rom_at(ver(0xD07FB2, 0xD07F8F) + n * ANIMATION_BYTES, ANIMATION_BYTES));
    }
    pack_bytes("animation_records", &records, 20);
    pack_weapons("weapon_animations", 0xECE400, WEAPONS, false);
    pack_weapons("weapon_animations_second", 0xECE6E8, WEAPONS_SECOND, true);
    pack_animation_pictures(&records);

    int plain = (int)ver(0xCE3F, 0xCE0F), mirrored = (int)ver(0xD8BF, 0xD88F);
    Bytes shared = { 0 };
    for (uint32_t n = 0; n < 7; n++) {
        const uint8_t *row = rom_at(ver(0xC1A053, 0xC1A004) + n * 6, 6);
        put(&shared, row, 2);
        put8(&shared, (word_at(row, 2) - plain) / FRAME_LIST);
        put8(&shared, (word_at(row, 4) - mirrored) / FRAME_LIST);
    }
    pack_bytes("shared_frames", &shared, 4);
    pack_rom("short_colours", ver(0xC2B07D, 0xC2B01D), 7, 16);
}

/* Poses and pictures that animation scripts pick. */
void convert_btlgfx_anim_slots(void)
{
    pack_rom("way_poses", ver(0xC2C237, 0xC2C1D9), 2, 8);
    pack_rom("way_poses_b", ver(0xC2C1A3, 0xC2C145), 2, 8);
    pack_rom("die_face_pictures", ver(0xC1CB12, 0xC1CAC3), 8, 1);
}

/* ---- lines, light, angles and colours of the animations ---- */

#define ROWS 224                /* of the screen */
#define PATTERNS 12
#define MEASURE_STEPS 32

/* The line of its table that each row takes. The cartridge has runs: how many rows, and the line's place in work
 * memory, with the top bit for a run in which each row has the next line. The later patterns, for the slot machine's
 * layer 3, are not needed: it has no layer 3 on the rows where they differ. */
static void put_scroll_pattern(Bytes *out, uint32_t place, int layer_lines)
{
    int rows = 0;
    for (int count; (count = rom8(place)) != 0; place += 3) {
        int line = (rom16(place + 1) - layer_lines) / 4;
        for (int n = 0; n < (count & 0x7F); n++, rows++) {
            int from = count > 0x80 ? line + n : line;
            if (from < 0 || from >= ROWS) {
                fail("not a pattern of scrolls: %06X", (unsigned)place);
            }
            put8(out, from);
        }
    }
    if (rows != ROWS) {
        fail("not a pattern of scrolls: %06X", (unsigned)place);
    }
}

void convert_btlgfx_anim_screen(void)
{
    static const int LAYER_LINES[] = { 0x43F5, 0x4775, 0x4AF5 };        /* each layer's scrolls, four bytes a line */
    static const uint8_t PATTERN_LAYERS[PATTERNS] = { 0, 1, 2, 0, 1, 2, 0, 2, 0, 0, 1, 1 };
    Bytes out = { 0 };
    for (uint32_t n = 0; n < PATTERNS; n++) {
        put_scroll_pattern(&out, 0xC20000u + rom16(ver(0xC2D150, 0xC2D0F2) + n * 2), LAYER_LINES[PATTERN_LAYERS[n]]);
    }
    pack_bytes("scroll_patterns", &out, ROWS);
    pack_rom("bend_line_counts", ver(0xC2D39F, 0xC2D341), 54, 1);

    pack_rom("colour_wave_strengths", ver(0xC1D299, 0xC1D24A), 32, 1);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 16; n++) {
        for (int part = 5; part < 8; part++) {
            put8(&out, rom8(ver(0xC1D2B9, 0xC1D26A) + n) >> part & 1);
        }
    }
    pack_bytes("colour_wave_colours", &out, 8 * 3);

    pack_rom("line_angles", ver(0xC2C945, 0xC2C8E7), 1024 / MEASURE_STEPS, MEASURE_STEPS);
    /* Each distance is told as a step from the one before it in its row. */
    Bytes steps = unpack(ver(0xC2CD45, 0xC2CCE7));
    if (steps.size < 1024) {
        fail("the distances of lines break off");
    }
    out = (Bytes){ 0 };
    for (int n = 0, distance = 0; n < 1024; n++) {
        distance = (n % MEASURE_STEPS ? distance : 0) + steps.data[n];
        put16(&out, distance);
    }
    pack_bytes("line_distances", &out, MEASURE_STEPS * 2);
    pack_rom("sine_words", 0xC2FC6D, 256, 2);

    pack_rom("random_anim_palettes", ver(0xC1CF74, 0xC1CF25), 8, 1);
    pack_rom("random_palette_numbers", ver(0xC2BBF2, 0xC2BB94), 8, 1);
    pack_rom("animation_colours", 0xD26000, 256, 16);
    pack_rom("enemy_palette_colours", 0xD27820, 768, 16);
    pack_rom("running_enemy_palettes", ver(0xC2D499, 0xC2D43B), 5, 32);
}

/* ---- what the battle commands look like ---- */

/* Places in the list of animation records as numbers of records. */
static void pack_record_numbers(const char *name, uint32_t place, uint32_t count)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        int record = rom16(place + n * 2);
        if (record != NONE && record % ANIMATION_BYTES) {
            fail("no record begins there: %04X", (unsigned)record);
        }
        put16(&out, record == NONE ? NONE : record / ANIMATION_BYTES);
    }
    pack_bytes(name, &out, 2);
}

/* An ItemLook. */
void put_item_look(Bytes *out, int look)
{
    put8(out, look >> 7);
    put8(out, look & 0x0F);
    put8(out, look >> 4 & 7);
}

void convert_btlgfx_acts(void)
{
    /* commands */
    pack_rom("command_poses", ver(0xC2E49A, 0xC2E45C), 42, 1);
    pack_record_numbers("command_animations", ver(0xC2B4BE, 0xC2B45E), 58);
    pack_record_numbers("casting_glows", ver(0xC1918B, 0xC19141), 3);
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 56; n++) {
        put8(&out, rom8(ver(0xC2E462, 0xC2E424) + n) != 0);
    }
    pack_bytes("background_kept_by_dance", &out, 1);

    /* items: in the cartridge each look lies one place on, and the first is the empty hand */
    pack_record_numbers("item_animations", 0xD10000, 32);
    out = (Bytes){ 0 };
    for (uint32_t item = 0; item < 256; item++) {
        put_item_look(&out, rom8(0xD10040 + ((item + 1) & 0xFF)));
    }
    pack_bytes("item_looks", &out, 3);

    /* figures */
    out = (Bytes){ 0 };
    for (uint32_t row = 0; row < 7; row++) {
        for (uint32_t column = 0; column < 3; column++) {
            put8(&out, rom8(ver(0xC1B748, 0xC1B6F9) + 7 * column + row));
        }
    }
    pack_bytes("parries", &out, 3);
    pack_rom("protector_steps", ver(0xC1BE9E, 0xC1BE4F), 2, 12);
    pack_rom("row_steps_back", 0xC2A86F, 4, 4);
    pack_rom("row_steps_front", 0xC2A87F, 4, 4);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t choice = rom8(0xECE800 + n);
        put8(&out, choice == 0);
        put8(&out, choice ? rom8(ver(0xC11584, 0xC1155C) + choice - 1) : 0);
    }
    pack_bytes("arena_places", &out, 2);

    /* numbers */
    pack_rom("number_jump", ver(0xC2CF93, 0xC2CF35), 64, 1);
}

/* ---- colours, numbers and pictures of the attacks' screen effects ---- */

#define PLANE_TILES 63
#define PLANE_CELLS (32 * 32)
#define LAYER_COLOURS 48        /* where the 16 colours of a picture on layer 1 are among the 256 */

/* A PlanePicture. A turned picture has all 256 colours, so each dot gets its place among them. */
static void put_plane_picture(Bytes *out, const Bytes *art, const Bytes *maps, size_t tiles_at, size_t map_at)
{
    if (tiles_at + PLANE_TILES * TILE > art->size || map_at + PLANE_CELLS > maps->size) {
        fail("a plane picture is not whole");
    }
    size_t first = out->size;
    put_tiles(out, art->data + tiles_at, PLANE_TILES * TILE, 4);
    for (size_t at = first; at < out->size; at++) {
        out->data[at] = (uint8_t)(out->data[at] ? out->data[at] + LAYER_COLOURS : 0);
    }
    put(out, maps->data + map_at, PLANE_CELLS);
}

void convert_btlgfx_effects(void)
{
    /* colours */
    pack_rom("fade_greys", ver(0xC1414B, 0xC14111), 8, 2);
    pack_rom("fade_text_colours", ver(0xC14163, 0xC14129), 12, 2);
    pack_rom("look_colours", 0xED6300, 6, 32);

    /* screen effects */
    pack_rom("chosen_esper_pictures", ver(0xC2EA9D, 0xC2EA5F), 5, 2);
    Bytes out = { 0 };
    put_pairs(&out, ver(0xC2F654, 0xC2F60F), ver(0xC2F65B, 0xC2F616), 7);
    pack_bytes("trail_shares", &out, 2);

    /* S. Cross, Overcast, H-Bomb */
    Bytes art = unpack(0xD8D000), maps = unpack(0xD8DAF2);
    out = (Bytes){ 0 };
    put_plane_picture(&out, &art, &maps, 0x800, 0x000);
    put_plane_picture(&out, &art, &maps, 0x000, 0x400);
    put_plane_picture(&out, &art, &maps, 0x1000, 0x800);
    pack_bytes("plane_pictures", &out, PLANE_TILES * DOTS + PLANE_CELLS);
}

/* ---- the enemies' pictures ---- */

#define PICTURES 416
#define SIDE 16
#define LAYOUTS 13
#define MONSTERS 6
#define STAGES 24

/* A shape's sixteen rows, a bit for each tile, bit 0 the leftmost. */
static void shape_rows(int rows[SIDE], uint32_t number, bool large)
{
    uint32_t base = 0xD20000u + rom16(large ? 0xD2A822 : 0xD2A820) + number * (large ? 32 : 8);
    for (uint32_t row = 0; row < SIDE; row++) {
        int bits = large ? rom8(base + row * 2) << 8 | rom8(base + row * 2 + 1) : row < 8 ? rom8(base + row) << 8 : 0;
        rows[row] = 0;
        for (int column = 0; column < SIDE; column++) {
            rows[row] |= (bits >> (SIDE - 1 - column) & 1) << column;
        }
    }
}

/* An EnemyPicture from its entry. Pictures with the same tiles share them. `apart`: where its tiles lie when that is
 * not among the others, or 0. `later`: how much further its colours are than the entry says. */
void put_enemy_picture(EnemyPictures *pictures, const uint8_t *entry, uint32_t apart, int later)
{
    uint32_t first = word_at(entry, 0);
    int planes = first & 0x8000 ? 3 : 4, rows[SIDE], height = 0, width = 0, used = 0, count = 0;
    shape_rows(rows, (uint32_t)(entry[2] & 0x40) << 2 | entry[4], entry[2] & 0x80);
    while (height < SIDE && rows[height]) {
        used |= rows[height++];
    }
    while (used >> width) {
        width++;
    }
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < SIDE; column++) {
            count += rows[row] >> column & 1;
        }
    }
    Bytes own = { 0 };
    put_rom_tiles(&own, apart ? apart : 0xE97000 + (first & 0x7FFF) * 8, (size_t)(count * planes * 8), planes);
    int fresh = pictures->first_tile + (int)(pictures->art.size / DOTS);
    int place = *found(&pictures->places, own.data, own.size, fresh);
    if (place == fresh) {
        put(&pictures->art, own.data, own.size);
    }
    put32(&pictures->records, (uint32_t)place);
    put16(&pictures->records, ((entry[2] << 8 | entry[3]) & 0x3FF) + later);
    put8(&pictures->records, width);
    put8(&pictures->records, height);
    for (int row = 0; row < SIDE; row++) {
        put16(&pictures->records, rows[row]);
    }
}

static void pack_enemy_pictures(void)
{
    EnemyPictures pictures = { 0 };
    for (uint32_t number = 0; number < PICTURES; number++) {
        put_enemy_picture(&pictures, rom_at(0xD27000 + number * 5, 5), 0, 0);
    }
    pack_bytes("enemy_pictures", &pictures.records, 40);
    pack_bytes("enemy_picture_tiles", &pictures.art, DOTS);
}

/* Each layout's six rooms: where in the 16 by 16 tiles, how large, and which blocks of 4 by 4 are shown. */
static void pack_enemy_rooms(void)
{
    Bytes out = { 0 };
    for (uint32_t layout = 0; layout < LAYOUTS; layout++) {
        for (uint32_t enemy = 0; enemy < MONSTERS; enemy++) {
            uint32_t entry = 0xC20000u | (rom16(ver(0xC2D01A, 0xC2CFBC) + layout * 2) + enemy * 4);
            uint32_t stream = ver(0xC2C4A4, 0xC2C446) + (layout * MONSTERS + enemy) * 2;
            int offset = rom16(entry), blocks = 0;
            for (uint32_t at = 0xC20000u | (rom16(stream) + 2u); !(rom8(at) & 0x80); at++) {
                blocks |= 1 << (rom8(at) & 15);
            }
            put8(&out, offset / 32 % SIDE);
            put8(&out, offset / 32 / SIDE);
            put_rom(&out, entry + 2, 2);
            put16(&out, blocks);
        }
    }
    pack_bytes("enemy_rooms", &out, 6 * MONSTERS);
}

/* The bits of a dot's number that go in each step, as tiles. Of a line's two masks one is for bits 0 and 2 of its dots
 * and the other for 1 and 3; what is not set in it goes. Each step begins a line further into the masks. */
static void pack_crumble_patterns(void)
{
    Bytes out = { 0 };
    for (uint32_t stage = 0; stage < STAGES; stage++) {
        for (uint32_t line = 0; line < 8; line++) {
            const uint8_t *masks = rom_at(0xC2A8D2 + (stage + line) * 2, 2);
            for (int dot = 7; dot >= 0; dot--) {
                put8(&out, (masks[0] >> dot & 1 ? 0 : 5) | (masks[1] >> dot & 1 ? 0 : 10));
            }
        }
    }
    pack_bytes("crumble_patterns", &out, DOTS);
}

/* ---- how they come and go ---- */

#define SOUND_ONLY 9            /* the effect that is a sound and has no script */

/* EnemyMotions. A script is an animation between making ready and playing, or nothing at all. */
static void pack_motions(const char *name, uint32_t places, int count, int without)
{
    Bytes out = { 0 };
    for (int n = 0; n < count; n++) {
        uint32_t place = 0xC20000u | rom16(places + (uint32_t)n * 2);
        const uint8_t *script = rom_at(place, 6);
        int animation = word_at(script, 2);
        if (n == without) {
            put_zeros(&out, 4);
        } else if (script[0] >= 0xFE) {
            put8(&out, 0);
            put8(&out, script[0] == 0xFE);
            put16(&out, 0);
        } else if (script[0] != 0 || script[1] < 3 || script[1] > 5 || script[4] != 1 || script[5] < 0xFE
                   || animation % ANIMATION_BYTES) {
            fail("enemies move by a script of another kind at %06X", (unsigned)place);
        } else {
            put8(&out, script[1] - 2);          /* MotionOn */
            put8(&out, script[5] == 0xFE);
            put16(&out, animation / ANIMATION_BYTES);
        }
    }
    pack_bytes(name, &out, 4);
}

/* ---- backgrounds ---- */

#define BACKGROUNDS 56
#define TILE_SETS_PACKED_FROM 0xE7
#define NOTHING 0xFF
#define ENEMYS_BACKGROUND 50

static Bytes tile_set(uint32_t number)
{
    uint32_t place = rom24(0xE71650 + number * 3);
    if (place >> 16 >= TILE_SETS_PACKED_FROM) {
        return unpack(place);
    }
    Bytes out = { 0 };
    put_rom(&out, place, 0x2000);
    return out;
}

static Bytes background_map(uint32_t number)
{
    Bytes map = unpack(0xE70000 | rom16(0xE71848 + number * 2));
    if (map.size < 0x800) {
        fail("a background's map breaks off");
    }
    return map;
}

static void pack_backgrounds(void)
{
    struct { int first, count; } places[0x80] = { 0 };
    Bytes art = { 0 }, out = { 0 };
    uint32_t maps = 0, sets = 0;
    for (uint32_t n = 0; n < BACKGROUNDS; n++) {
        const uint8_t *record = rom_at(0xE70000 + n * 6, 6);
        for (int i = 0; i < 3; i++) {
            int number = record[i], count = number & 0x80 ? 256 : 128;
            if (number == NOTHING || places[number & 0x7F].count >= count) {
                continue;
            }
            Bytes set = tile_set((uint32_t)number & 0x7F);
            size_t size = (size_t)count * TILE;
            places[number & 0x7F].first = (int)(art.size / DOTS);
            places[number & 0x7F].count = count;
            if (set.size < size) {
                put_zeros(&set, size - set.size);
            }
            put_tiles(&art, set.data, size, 4);
        }
        maps = record[3] >= maps ? record[3] + 1u : maps;
        maps = record[4] >= maps ? record[4] + 1u : maps;
        sets = (record[5] & 0x7Fu) >= sets ? (record[5] & 0x7Fu) + 1 : sets;
    }
    /* Where a set is and how many tiles of it are loaded; what is not in it is empty. */
    for (uint32_t n = 0; n < BACKGROUNDS; n++) {
        const uint8_t *record = rom_at(0xE70000 + n * 6, 6);
        for (int i = 0; i < 3; i++) {
            bool none = record[i] == NOTHING;
            put16(&out, none ? 0 : places[record[i] & 0x7F].first);
            put16(&out, none ? 0 : record[i] & 0x80 ? 256 : 128);
        }
        put(&out, record + 3, 2);
        put8(&out, record[5] & 0x7F);
        put8(&out, record[5] >> 7);
    }
    pack_bytes("battle_backgrounds", &out, 16);
    pack_bytes("background_tiles", &art, DOTS);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < maps; n++) {
        Bytes map = background_map(n);
        for (size_t at = 0; at < 0x800; at += 2) {
            put_cell(&out, word_at(map.data, at));
        }
    }
    pack_bytes("background_maps", &out, 32 * 32 * 6);
    pack_rom("background_colours", 0xE70150, sets, 96);
    pack_rom("animation_background_colours", ver(0xC2E288, 0xC2E24A), 2, 96);
}

/* The enemy that is drawn with a background's tiles, in the order in which its map names them. */
static void pack_background_enemy(void)
{
    const uint8_t *record = rom_at(0xE70000 + ENEMYS_BACKGROUND * 6, 6);
    Bytes first = tile_set(record[0] & 0x7F), third = tile_set(record[2] & 0x7F), map = background_map(record[3]);
    Bytes out = { 0 };
    for (size_t n = 0; n < SIDE * SIDE; n++) {
        int tile = word_at(map.data, n * 2) & 0x1FF;
        const Bytes *set = tile >= 0x100 ? &third : &first;
        int at = tile >= 0x100 ? (tile & 0xFF) - 0x80 : tile;
        if (at < 0 || (size_t)(at + 1) * TILE > set->size) {
            fail("a background's enemy has a tile that is not there");
        }
        put_tiles(&out, set->data + at * TILE, TILE, 4);
    }
    pack_bytes("background_enemy_tiles", &out, DOTS);
}

/* ---- scenes ---- */

#define SCENES 33
#define LOOKS 24

/* SceneStepKind */
enum {
    SCENE_END, SCENE_MESSAGE, SCENE_DIALOGUE, SCENE_OPEN_DIALOGUE, SCENE_CLOSE_DIALOGUE, SCENE_READY, SCENE_PLAY,
    SCENE_MEMBER_ANIMATION, SCENE_ENEMY_ANIMATION, SCENE_PARTY_ANIMATION, SCENE_ATTACK, SCENE_SHOW_CHARACTER,
    SCENE_LIST_CHARACTER
};

/* A SceneStep. */
static void put_step(Bytes *steps, int kind, int group, int who, int goes, int aim, int number)
{
    put8(steps, kind);
    put8(steps, group);
    put8(steps, who);
    put8(steps, goes);
    put8(steps, aim);
    put8(steps, 0);
    put16(steps, number);
}

static void put_scene(Bytes *steps, uint32_t place, Found *looks, Bytes *look_rows)
{
    static const uint8_t PLAIN[] = { SCENE_READY, SCENE_PLAY, SCENE_CLOSE_DIALOGUE, SCENE_OPEN_DIALOGUE };
    for (;;) {
        const uint8_t *step = rom_at(place, 4);
        int code = step[0], word = word_at(step, 2);
        place += 1;
        if (code == NOTHING) {
            put_step(steps, SCENE_END, 0, 0, 0, 0, 0);
            return;
        }
        if (code <= 1) {
            put_step(steps, SCENE_MESSAGE + code, 0, 0, 0, 0, step[1]);
            place += 1;
        } else if (code >= 3 && code <= 12) {
            put_step(steps, code <= 6 ? SCENE_MEMBER_ANIMATION : SCENE_ENEMY_ANIMATION, code - 3, step[1], 0, 0, word);
            place += 3;
        } else if (code == 13) {
            int attack = rom16(ver(0xC1FE0C, 0xC1FDA7) + step[1] * 2u) / ANIMATION_BYTES;
            put_step(steps, SCENE_ATTACK, 0, step[2], 0, step[3], attack);
            place += 3;
        } else if (code >= 14 && code <= 17) {
            put_step(steps, PLAIN[code - 14], 0, 0, 0, 0, 0);
        } else if (code == 18) {
            int fresh = (int)(look_rows->size / (LOOKS * 2));
            int number = *found(looks, rom_at(place, LOOKS * 2), LOOKS * 2, fresh);
            if (number == fresh) {
                put_rom(look_rows, place, LOOKS * 2);
            }
            put_step(steps, SCENE_PARTY_ANIMATION, 0, 0, 0, 0, number);
            place += LOOKS * 2;
        } else if (code == 19 || code == 20) {
            put_step(steps, code == 19 ? SCENE_SHOW_CHARACTER : SCENE_LIST_CHARACTER, 0, step[1] & 0x7F, step[1] >> 7,
                     0, 0);
            place += 1;
        } else if (code != 2) {
            fail("a scene has the command %d at %06X", code, (unsigned)place);
        }
    }
}

static void pack_scenes(void)
{
    Bytes starts = { 0 }, steps = { 0 }, look_rows = { 0 };
    Found looks = { 0 };
    for (uint32_t n = 0; n < SCENES; n++) {
        put16(&starts, (int)(steps.size / 8));
        put_scene(&steps, 0xD00000u | rom16(0xD09800 + n * 2), &looks, &look_rows);
    }
    pack_bytes("battle_scenes", &starts, 2);
    pack_bytes("scene_steps", &steps, 8);
    pack_bytes("scene_party_scripts", &look_rows, LOOKS * 2);
}

void convert_btlgfx_enemies(void)
{
    pack_enemy_pictures();
    pack_rom("monster_foot_offsets", 0xCF3600, 384, 1);
    pack_background_enemy();
    pack_rom("fallen_enemy_colours", ver(0xC2B05D, 0xC2AFFD), 16, 2);
    pack_enemy_rooms();
    pack_crumble_patterns();
    Bytes tremble = { 0 };
    for (uint32_t n = 0; n < 8; n++) {
        put8(&tremble, rom16(ver(0xC2B13E, 0xC2B0DE) + n * 2));
    }
    pack_bytes("crumble_tremble", &tremble, 1);

    pack_motions("enemies_leave", ver(0xC2E4EB, 0xC2E4AD), 18, -1);
    pack_motions("enemies_come", ver(0xC2E50F, 0xC2E4D1), 18, -1);
    pack_motions("enemy_effects", ver(0xC2E5D3, 0xC2E595), 14, SOUND_ONLY);
    pack_rom("flicker_waits_old", ver(0xC2E84C, 0xC2E80E), 32, 1);
    pack_rom("flicker_waits_new", ver(0xC2E86C, 0xC2E82E), 32, 1);

    pack_backgrounds();
    pack_scenes();
}

/* ---- where the figures of a battle stand and how the party looks ---- */

#define FORMATIONS 576
#define FORMATION_BYTES 15
#define PARTY_BATTLES 24
#define PARTY_BATTLE_BYTES 24
#define GUEST_BYTES 5
#define LOOK_TILES 256
#define POSE_TILES 8
#define NO_TILE 0xFFFF
#define SHARED_TILES 256

/* A BattleFormation. The marks are the first byte's low half and the second one's top two bits. */
void put_battle_formation(Bytes *out, const uint8_t *record)
{
    put8(out, record[0] >> 4);
    put8(out, record[1] & 0x3F);
    put8(out, (record[0] << 2 | record[1] >> 6) & 0x3F);
    for (int n = 8; n < 14; n++) {
        put8(out, (record[n] & 0xF0) >> 1);
        put8(out, (record[n] & 0x0F) << 3);
    }
}

/* A PartyGuest: the character with two marks, picture, script, half the place across from 0x80. */
static void put_guest(Bytes *out, const uint8_t *entry)
{
    int who = entry[0];
    bool placed = entry[3] != NOTHING;
    put8(out, who == NOTHING ? NOTHING : who & 0x3F);
    put8(out, who == NOTHING ? 0 : who >> 7);
    put8(out, who == NOTHING ? 0 : who >> 6 & 1);
    put(out, entry + 1, 2);
    put8(out, placed);
    put16(out, placed ? entry[3] * 2 + 0x80 : 0);
    put16(out, placed ? entry[4] * 2 : 0);
}

static void put_party_battle(Bytes *out, const uint8_t *record)
{
    put8(out, record[0] >> 7);
    put8(out, record[0] & 1);
    put(out, record + 1, 3);
    put8(out, 0);
    for (int n = 0; n < 4; n++) {
        put_guest(out, record + 4 + n * GUEST_BYTES);
    }
}

/* SpriteParts: across and down, and a sprite's tile, colours and mirroring; so many to an element. */
static void pack_parts(const char *name, uint32_t place, uint32_t count, size_t together)
{
    Bytes out = { 0 };
    for (uint32_t n = 0; n < count; n++) {
        const uint8_t *entry = rom_at(place + n * 4, 4);
        int look = entry[3];
        put(&out, entry, 2);
        put16(&out, entry[2] | (look & 1) << 8);
        put8(&out, look >> 1 & 7);
        put8(&out, look >> 6 & 1);
        put8(&out, look >> 7);
        put8(&out, 0);
    }
    pack_bytes(name, &out, 8 * together);
}

/* All poses of all looks, eight tiles to a pose. Where it has none there is an empty one. The lower two tiles of two
 * poses are turned round, dots and all. */
static void pack_looks(void)
{
    static const int TURNED[] = { 3 * POSE_TILES + 6, 3 * POSE_TILES + 7, 16 * POSE_TILES + 6, 16 * POSE_TILES + 7 };
    Bytes out = { 0 };
    for (uint32_t look = 0; look < LOOKS; look++) {
        uint32_t place = rom24(ver(0xC2CE43, 0xC2CDE5) + look * 3);
        size_t first = out.size;
        for (uint32_t tile = 0; tile < LOOK_TILES; tile++) {
            uint32_t at = rom16(ver(0xC2C745, 0xC2C6E7) + tile * 2);
            if (at == NO_TILE) {
                put_zeros(&out, DOTS);
            } else {
                put_rom_tiles(&out, place + at, TILE, 4);
            }
        }
        for (size_t i = 0; i < COUNT(TURNED); i++) {
            uint8_t *dots = out.data + first + TURNED[i] * DOTS;
            for (int row = 0; row < 8; row++, dots += 8) {
                for (int left = 0; left < 4; left++) {
                    uint8_t dot = dots[left];
                    dots[left] = dots[7 - left];
                    dots[7 - left] = dot;
                }
            }
        }
    }
    pack_bytes("look_poses", &out, 32 * POSE_TILES * DOTS);
}

/* The five pictures of the armour, four tiles by four, whose rows lie apart in the cartridge. */
static void pack_armour(void)
{
    static const uint32_t APART[] = { 0, 0x200, 0x80, 0x280 };
    Bytes out = { 0 };
    for (uint32_t n = 0; n < 5; n++) {
        uint32_t entry = ver(0xC2CF5F, 0xC2CF01) + n * 4;
        for (size_t row = 0; row < COUNT(APART); row++) {
            put_rom_tiles(&out, (uint32_t)rom8(entry + 2) << 16 | (rom16(entry) + APART[row]), 4 * TILE, 4);
        }
    }
    pack_bytes("armour_pictures", &out, 16 * DOTS);
}

void convert_btlgfx_party(void)
{
    /* who stands where */
    Bytes out = { 0 };
    for (uint32_t n = 0; n < FORMATIONS; n++) {
        put_battle_formation(&out, rom_at(0xCF6200 + n * FORMATION_BYTES, FORMATION_BYTES));
    }
    pack_bytes("battle_formations", &out, 15);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < PARTY_BATTLES; n++) {
        put_party_battle(&out, rom_at(ver(0xD0FD00, 0xD0F800) + n * PARTY_BATTLE_BYTES, PARTY_BATTLE_BYTES));
    }
    pack_bytes("party_battles", &out, 46);
    pack_rom("member_lines", ver(0xC2CF03, 0xC2CEA5), 5, 4);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 4 * 4; n++) {
        put8(&out, rom8(ver(0xC2E43E, 0xC2E400) + n) >> 6 & 1);
    }
    pack_bytes("member_mirrored", &out, 4);
    pack_rom("member_faces_right", ver(0xC2E44E, 0xC2E410), 4, 4);
    pack_rom("member_ground_places", ver(0xC2CF17, 0xC2CEB9), 4, 8);
    pack_rom("back_row_steps", ver(0xC2CEE3, 0xC2CE85), 4, 8);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 16; n++) {
        put8(&out, rom8(ver(0xC11420, 0xC113F8) + n) != 0);
    }
    pack_bytes("opening_scene_first", &out, 1);
    pack_rom("battle_songs", ver(0xC2BF3B, 0xC2BEDD), 8, 1);
    pack_rom("shake_steps", ver(0xC10D4B, 0xC10D2E), 17, 1);

    /* the members' pictures */
    pack_looks();
    pack_rom("look_colour_set", ver(0xC2CE2B, 0xC2CDCD), LOOKS, 1);
    pack_rom("member_pose_rows", ver(0xC2C6A9, 0xC2C64B), 39, 4);
    pack_parts("member_layouts", ver(0xC2CEA3, 0xC2CE45), 16, 4);
    pack_parts("sign_parts", ver(0xC2E3DA, 0xC2E39C), 14, 7);
    pack_rom("sign_mirror_shift", ver(0xC2E3CA, 0xC2E38C), 8, 2);
    pack_rom("float_heights", ver(0xC2E3A2, 0xC2E364), 8, 1);
    Bytes shared = unpack(0xD2E000);            /* the block of tiles every battle has */
    out = (Bytes){ 0 };
    put_tiles(&out, shared.data, shared.size < SHARED_TILES * TILE ? shared.size : SHARED_TILES * TILE, 4);
    pack_bytes("shared_battle_tiles", &out, DOTS);

    /* the armour */
    pack_armour();
    pack_rom("armour_steps", ver(0xC2CF73, 0xC2CF15), 4, 4);
    pack_parts("armour_sprites", ver(0xC2CF83, 0xC2CF25), 4, 1);

    /* colours */
    pack_rom("party_shared_colours", ver(0xC2C689, 0xC2C62B), 4, 8);
    pack_rom("spare_palette_colours", ver(0xC2CFD4, 0xC2CF76), 12, 2);
    pack_rom("petrify_colours", ver(0xC2CFEC, 0xC2CF8E), 11, 2);
    pack_rom("freeze_colours", ver(0xC2D004, 0xC2CFA6), 11, 2);
    pack_rom("status_skin_colours", ver(0xC2E3AE, 0xC2E370), 3, 4);
    pack_rom("glow_colours", ver(0xC2E3BA, 0xC2E37C), 8, 2);
    pack_rom("glow_member_step", ver(0xC2E3AA, 0xC2E36C), 4, 1);

    /* the eight Blitzes, twelve bytes each: ten presses, one byte of no use, and twice how many they are */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 8; n++) {
        put_rom(&out, 0xC47A40 + 12 * n, 10);
        put8(&out, rom8(0xC47A40 + 12 * n + 11) / 2);
    }
    pack_bytes("blitzes", &out, 11);
    pack_rom("blitz_buttons", ver(0xC16F67, 0xC16F0B), 15, 2);
}

/* ---- the names, row texts, reels and places of the menus ---- */

#define ROW_CODES 24            /* room for the longest row */
#define FIRST_LETTER 0x20
#define CODE_COLOURS 4          /* its operand says how the letters after it look */

typedef struct Table {
    const char *name;
    uint32_t us, japanese, count;
} Table;

/* A row's letters and codes up to its end, colours as palettes. Every code in these rows has one operand. */
static void pack_row_text(const char *name, uint32_t place)
{
    Bytes out = { 0 };
    int code;
    do {
        code = rom8(place++);
        put8(&out, code);
        if (code != 0 && code < FIRST_LETTER) {
            int operand = rom8(place++);
            put8(&out, code == CODE_COLOURS ? operand >> 2 & 7 : operand);
        }
    } while (code != 0);
    if (out.size < ROW_CODES) {
        put_zeros(&out, ROW_CODES - out.size);
    }
    pack_bytes(name, &out, 1);
}

void convert_btlgfx_menus(void)
{
    /* The Japanese rows of three spells, of two lores and of two items lie elsewhere than the rows they stand for. */
    static const Table ROW_TEXTS[] = {
        { "spell_row_text", 0xC2E036, 0xC2DFD8, 0 },     { "lore_row_text", 0xC2E045, 0xC2DFED, 0 },
        { "magitek_row_text", 0xC2E04D, 0xC2DFFB, 0 },   { "dance_row_text", 0xC2E05A, 0xC2E008, 0 },
        { "rage_row_text", 0xC2E067, 0xC2E015, 0 },      { "item_row_text", 0xC2E074, 0xC2E022, 0 },
        { "item_pair_row_text", 0xC14BA9, 0xC2E022, 0 }, { "esper_row_text", 0xC2E083, 0xC2E035, 0 },
    };
    static const Table HAND_PLACES[] = {
        { "control_hand_places", 0xC17A33, 0xC179D7, 4 },
        { "command_hand_places", 0xC17A3B, 0xC179D7, 4 },
        { "cross_hand_places", 0xC17A43, 0xC179DF, 4 },
    };
    static const Table NUMBERS[] = {
        { "spell_hand_columns", 0xC1827D, 0xC18219, 3 },    { "hand_menu_columns", 0xC18280, 0xC1821C, 2 },
        { "tools_hand_columns", 0xC18282, 0xC1821C, 2 },    { "item_menu_columns", 0xC18284, 0xC1821C, 2 },
        { "rage_hand_columns", 0xC18286, 0xC1821E, 2 },     { "dance_hand_columns", 0xC18284, 0xC1821E, 2 },
        { "lore_hand_columns", 0xC18288, 0xC18220, 2 },     { "list_hand_rows", 0xC1828A, 0xC18222, 4 },
        { "magitek_targeting", 0xC19101, 0xC190B7, 8 },     { "magitek_attacks_full", 0xC19109, 0xC190BF, 8 },
        { "magitek_attacks_short", 0xC19111, 0xC190C7, 8 }, { "slot_luck_masks", 0xC17EDE, 0xC17E7A, 6 },
    };

    pack_names("esper_names", 0xE6F6E1, 0xED750E, 27, 8, 8);
    pack_names("dance_names", 0xE6FF9D, 0xED7C51, 8, 12, 8);
    pack_names("monster_names", 0xCFC050, 0xCFC800, 416, 10, 8);
    for (size_t i = 0; i < COUNT(ROW_TEXTS); i++) {
        pack_row_text(ROW_TEXTS[i].name, ver(ROW_TEXTS[i].us, ROW_TEXTS[i].japanese));
    }
    pack_rom("menu_step_lists", ver(0xC2E348, 0xC2E30A), 19, 4);
    for (size_t i = 0; i < COUNT(HAND_PLACES); i++) {
        pack_rom(HAND_PLACES[i].name, ver(HAND_PLACES[i].us, HAND_PLACES[i].japanese), HAND_PLACES[i].count, 2);
    }
    for (size_t i = 0; i < COUNT(NUMBERS); i++) {
        pack_rom(NUMBERS[i].name, ver(NUMBERS[i].us, NUMBERS[i].japanese), NUMBERS[i].count, 1);
    }

    Bytes out = { 0 };
    for (uint32_t n = 0; n < 3 * 16; n++) {
        put8(&out, rom16(0xC2A800 + n * 2));
    }
    pack_bytes("slot_reels", &out, 16);
    out = (Bytes){ 0 };
    put_rom_cells(&out, ver(0xC14958, 0xC14913), 6);
    pack_bytes("slot_picture_cells", &out, 6);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 7 * ver(3, 2); n++) {
        put_cell(&out, rom8(ver(0xC14A34, 0xC149E1) + n) | rom8(ver(0xC14A49, 0xC149EF) + n) << 8);
    }
    pack_bytes("label_cells", &out, 7 * 6);

    pack_rom("gauge_tiles", ver(0xC168A9, 0xC168C4), 32, 4);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 15; n++) {
        put8(&out, rom8(0xC2A860 + n) >> 2 & 7);
    }
    pack_bytes("tech_figure_colors", &out, 1);
    out = (Bytes){ 0 };
    put_rom_tiles(&out, 0xC47FC0, 256 * 16, 2);
    pack_bytes("small_letters", &out, DOTS);
}

/* ---- names and the words of the windows ---- */

#define BLANK 0xFF
#define CODE_BLANKS 5

/* A window's text of nothing but letters and runs of blanks, filled up with blanks. */
static void pack_word(const char *name, uint32_t place, size_t letters)
{
    Bytes out = { 0 };
    for (int byte; (byte = rom8(place++)) != 0;) {
        int count = 1;
        if (byte == CODE_BLANKS) {
            count = rom8(place++);
            byte = BLANK;
        } else if (byte < FIRST_LETTER) {
            fail("a code in a word at %06X", (unsigned)place);
        }
        while (count--) {
            put8(&out, byte);
        }
    }
    if (out.size > letters) {
        fail("a word too long at %06X", (unsigned)place);
    }
    while (out.size < letters) {
        put8(&out, BLANK);
    }
    pack_bytes(name, &out, 1);
}

void convert_btlgfx_targets(void)
{
    pack_names("item_names", 0xD2B300, 0xE6F700, 256, 13, 9);
    pack_names("spell_names", 0xE6F567, 0xED7400, 54, 7, 5);
    pack_names("attack_names", 0xE6F7B9, 0xED75E6, 175, 10, 8);
    pack_names("command_names", 0xD8CEA0, 0xECE300, 32, 7, 6);
    pack_names("state_names", 0xC2ADE1, 0xC2ADE1, 32, 10, 7);
    pack_names("summon_act_names", 0xE6FE8F, 0xED7B5E, 27, 10, 9);
    if (!g_japanese) {
        pack_rom("item_kind_names", 0xD26F00, 32, 7);
        pack_rom("swordtech_act_names", 0xCF3C40, 8, 12);
    }
    pack_word("word_row", ver(0xC2E165, 0xC2E117), 7);
    pack_word("word_defend", ver(0xC2E16B, 0xC2E11F), 7);
    pack_word("hands_heading", ver(0xC2E172, 0xC2E127), ver(31, 22));

    Bytes out = { 0 };
    for (uint32_t n = 0; n < 6; n++) {
        const uint8_t *look = rom_at(ver(0xC1B531, 0xC1B4E2) + n * 2, 2);
        put16(&out, look[0]);
        put8(&out, look[1] >> 6 & 1);
        put8(&out, look[1] >> 7);
    }
    pack_bytes("list_mark_looks", &out, 8);
}

/* ---- looks, motion and messages of the windows ---- */

#define WINDOW_LOOKS 8
#define TEXTS 256
#define NEW_LINE 1
#define LINE_BYTES 4            /* a line's scroll: the cartridge counts lines so */

/* Codes of a message with a byte behind them: a character, a pause, a command, an item, an attack, a kind of name, and
 * the four pages of Japanese letters. */
static bool code_has_operand(int code)
{
    return code == 0x02 || code == 0x06 || code == 0x0C || code == 0x0E || code == 0x0F || code == 0x12
        || (code >= 0x1C && code <= 0x1F);
}

static bool text_begins(const uint8_t *offsets, uint32_t offset)
{
    for (size_t n = 0; n < TEXTS; n++) {
        if (word_at(offsets, n * 2) == offset) {
            return true;
        }
    }
    return false;
}

/* A message of a list, up to its end; an operand may be 0 too. One that lacks its end stops where another begins. */
void put_battle_text(Bytes *out, uint32_t list, uint32_t bank, uint32_t number)
{
    const uint8_t *offsets = rom_at(list, TEXTS * 2);
    uint32_t first = word_at(offsets, number * 2), offset = first;
    size_t start = out->size;
    int code;
    do {
        if (offset != first && text_begins(offsets, offset)) {
            while (out->size > start && out->data[out->size - 1] == NEW_LINE) {
                out->size--;
            }
            put8(out, 0);
            return;
        }
        code = rom8(bank + offset++);
        put8(out, code);
        if (code_has_operand(code)) {
            put8(out, rom8(bank + offset++));
        }
    } while (code != 0);
}

static void pack_texts_of(const char *name, uint32_t list, uint32_t bank)
{
    Blocks texts = { 0 };
    for (uint32_t n = 0; n < TEXTS; n++) {
        put_battle_text(&texts.data, list, bank, n);
        block_ends(&texts);
    }
    pack_blocks(name, &texts);
}

void convert_btlgfx_windows(void)
{
    pack_names("lore_names", 0xE6F9FD, 0xED77B6, 24, 10, 8);
    pack_names("magitek_names", 0xE6F9AD, 0xED7776, 8, 10, 8);
    pack_names("enemy_attack_names", 0xCFD0D0, 0xCFD400, 384, 10, 8);

    pack_texts_of("battle_messages", ver(0xD1F7A0, 0xCF3940), 0xD10000);
    pack_texts_of("enemy_texts", ver(0xCFDFE0, 0xCFE000), 0xCF0000);
    pack_texts_of("scene_texts", ver(0xD0D000, 0xD0FC00), 0xD00000);
    pack_rom("message_frames", ver(0xC1986F, 0xC19820), 8, 1);

    Bytes out = { 0 };
    for (uint32_t n = 0; n < WINDOW_LOOKS; n++) {
        put_rom_tiles(&out, rom24(ver(0xC13FDD, 0xC13FA3) + n * 3), 28 * TILE, 4);
    }
    pack_bytes("window_look_tiles", &out, 28 * DOTS);
    out = (Bytes){ 0 };
    put_rom_tiles(&out, 0xD2F000, 0x800, 4);
    pack_bytes("window_sign_tiles", &out, DOTS);
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 21; n++) {
        put_rom_tiles(&out, 0xC47FC0 + rom8(ver(0xC13FC8, 0xC14141) + n) * 16u, 16, 2);
    }
    pack_bytes("window_letter_tiles", &out, DOTS);
    pack_rom("letter_colours", 0xED62C0, 16, 2);
    pack_rom("text_block_colours", 0xED62E8, 12, 2);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 28; n++) {
        uint32_t lines = ver(0xC2DE32, 0xC2DDD4) + n * 4;
        put8(&out, rom16(lines) / LINE_BYTES);
        put8(&out, rom16(lines + 2));
        put_rom(&out, ver(0xC2DEA2, 0xC2DE44) + n * 4, 4);
    }
    pack_bytes("scroll_motions", &out, 6);
}
