/* convert_ending.c: the ending and the cutscenes (the game's src/data/ending_*_tables.h and cutscene_tables.h). */
#include "menu_parts.h"

#include <string.h>

#define TILE 64                 /* bytes of a tile, a byte a dot */
#define CELL 6                  /* and of a map cell */
#define ROW 32                  /* cells of a row of a map */

/* So many bytes of unpacked data from a place on, or the end. */
static const uint8_t *part_of(const Bytes *data, size_t first, size_t size)
{
    if (first > data->size || size > data->size - first) {
        fail("unpacked data breaks off");
    }
    return data->data + first;
}

/* ---- the ending's credits, names and figures ----
 *
 * The original draws the credits' words into sprites while a scene opens; here each word is a picture already. */

#define BANK 0xC20000u          /* the credits' lists, texts and cards */
#define CAST 14
#define SWAYERS 6
#define HEADING 0x0B            /* a letter's look: palettes 5 and 4, tiles from 0x100 on */
#define NAME 0x09
#define LARGE 0x80              /* in a piece's place across: 16 dots */
#define LETTER 8                /* dots from one to the next */
#define CREDIT_SCENES 7
#define MOST_CARDS 7

typedef struct CreditPlace {
    uint16_t us, japanese;      /* 0 in both: there is none */
    uint8_t us_count, japanese_count;
} CreditPlace;

/* A scene's headings and names, and its cards' lines. */
typedef struct CreditScene {
    CreditPlace headings, names, cards[MOST_CARDS];
} CreditScene;

static const CreditScene CREDIT_LISTS[CREDIT_SCENES] = {
    { { 0x9DC0, 0x9DA4, 1, 1 }, { 0x9C44, 0x9C30, 2, 2 },               /* producer */
      { { 0x9894, 0x988C, 3, 3 } } },
    { { 0x9DC4, 0x9DA8, 10, 10 }, { 0x9C4C, 0x9C38, 24, 24 },           /* director */
      { { 0x98A0, 0x9898, 5, 5 }, { 0x98B4, 0x98AC, 6, 6 }, { 0x98CC, 0x98C4, 6, 6 }, { 0x98E4, 0x98DC, 6, 6 },
        { 0x98FC, 0x98F4, 3, 3 }, { 0x9908, 0x9900, 4, 4 }, { 0x9918, 0x9910, 6, 6 } } },
    { { 0x9DEC, 0x9DD0, 6, 6 }, { 0x9CAC, 0x9C98, 16, 16 },             /* planners */
      { { 0x9930, 0x9928, 8, 8 }, { 0x9950, 0x9948, 6, 6 }, { 0x9968, 0x9960, 6, 6 }, { 0x9980, 0x9978, 4, 4 } } },
    { { 0x9E04, 0x9DE8, 8, 8 }, { 0x9CEC, 0x9CD8, 25, 25 },             /* designers */
      { { 0x9990, 0x9988, 4, 4 }, { 0x99A0, 0x9998, 5, 5 }, { 0x99B4, 0x99AC, 9, 9 }, { 0x99D8, 0x99D0, 9, 9 },
        { 0x99FC, 0x99F4, 9, 9 }, { 0x9A20, 0x9A18, 5, 5 }, { 0x9A34, 0x9A2C, 5, 5 } } },
    { { 0x9E24, 0x9E08, 9, 8 }, { 0x9D50, 0x9D3C, 28, 26 },             /* engineers */
      { { 0x9A48, 0x9A40, 4, 4 }, { 0x9A58, 0x9A50, 6, 6 }, { 0x9A70, 0x9A68, 6, 6 }, { 0x9A88, 0x9A80, 9, 6 },
        { 0x9AAC, 0x9A98, 6, 6 }, { 0x9AC4, 0x9AB0, 6, 6 }, { 0x9ADC, 0x9AC8, 6, 6 } } },
    { { 0x9E48, 0x9E28, 57, 58 }, { 0, 0, 0, 0 },  /* thanks */
      { { 0x9AF4, 0x9AE0, 10, 10 }, { 0x9B1C, 0x9B08, 10, 10 }, { 0x9B44, 0x9B30, 9, 9 }, { 0x9B68, 0x9B54, 8, 8 },
        { 0x9B88, 0x9B74, 6, 6 }, { 0x9BA0, 0x9B8C, 5, 5 }, { 0x9BB4, 0x9BA0, 9, 10 } } },
    { { 0x9F2C, 0x9F10, 27, 26 }, { 0, 0, 0, 0 },  /* the last names */
      { { 0x9BD8, 0x9BC8, 6, 6 }, { 0x9BF0, 0x9BE0, 6, 6 }, { 0x9C08, 0, 5, 0 }, { 0x9C1C, 0x9BF8, 5, 7 },
        { 0x9C30, 0x9C14, 5, 7 } } },
};

/* The picture of a text that ends with a 0: a piece for each letter. The game's longest has 15, so that the place
 * across never comes near the bit for the size. */
static void add_word(Pictures *pictures, uint32_t text, int look)
{
    Bytes picture = { 0 };
    put8(&picture, 0);
    for (int n = 0, letter; (letter = rom8(text++)) != 0; n++) {
        put8(&picture, n * LETTER | (look == NAME ? LARGE : 0));
        put8(&picture, 0);
        put8(&picture, letter);
        put8(&picture, look);
        picture.data[0]++;
    }
    add_picture(pictures, picture.data, FRAME_HOLD);
}

/* The words' pictures behind the other lists; then the cards' lines and the cards. */
static void add_credits(Pictures *pictures, Bytes *lines, Bytes *cards)
{
    for (int scene = 0; scene < CREDIT_SCENES; scene++) {
        const CreditScene *lists = &CREDIT_LISTS[scene];
        Found made = { 0 };     /* by the place in work RAM where the original builds a word: which scene's matters */
        for (int kind = 0; kind < 2; kind++) {
            const CreditPlace *words = kind ? &lists->names : &lists->headings;
            uint32_t entry = BANK | ver(words->us, words->japanese);
            for (uint32_t n = 0; n < ver(words->us_count, words->japanese_count); n++, entry += 4) {
                int number = (int)picture_list_count(pictures);
                *found_number(&made, rom16(entry + 2), number) = number;
                add_word(pictures, BANK | rom16(entry), kind ? NAME : HEADING);
            }
        }
        for (int card = 0; card < MOST_CARDS; card++) {
            const CreditPlace *line = &lists->cards[card];
            uint32_t count = ver(line->us_count, line->japanese_count), entry = BANK | ver(line->us, line->japanese);
            if (!count) {
                continue;
            }
            put16(cards, (int)(lines->size / 4));
            put16(cards, (int)count);
            for (uint32_t n = 0; n < count; n++, entry += 4) {
                int number = *found_number(&made, rom16(entry), -1);
                if (number < 0) {
                    fail("a card of the credits has a word that is not there");
                }
                put16(lines, number);
                put_rom(lines, entry + 2, 2);
            }
        }
    }
}

/* In the order of the LIST_ numbers of the game's ending_figures_tables.h, up to LIST_SWAYERS. */
static const uint32_t FIGURE_LISTS[][2] = {
    { 0xCFF56E, 0xCFF51E }, { 0xC292FA, 0xC292F2 }, { 0xCFF647, 0xCFF5F7 }, { 0xC29497, 0xC2948F },  /* to Shadow */
    { 0xCFF450, 0xCFF400 }, { 0xCFF5B4, 0xCFF564 }, { 0xCFF515, 0xCFF4C5 },  /* to Mog */
    { 0xCFF458, 0xCFF408 }, { 0xCFF47C, 0xCFF42C }, { 0xCFF473, 0xCFF423 },  /* small ones */
    { 0xCFF47F, 0xCFF42F }, { 0xCFF485, 0xCFF435 }, { 0xCFF48B, 0xCFF43B }, { 0xCFF491, 0xCFF441 },
    { 0xCFF5FA, 0xCFF5AA }, { 0xD8EC93, 0xD8ED1D },  /* Cyan, Edgar */
    { 0xCFF8AB, 0xCFF85B }, { 0xC28E38, 0xC28E28 },  /* title, "as" */
    { 0xC28D0B, 0xC28CFB }, { 0xCFF772, 0xCFF722 }, { 0xCFF74F, 0xCFF6FF },  /* to the flyer */
    { 0xC28D3E, 0xC28D2E }, { 0xC28D91, 0xC28D81 },  /* the pair */
};

/* As their names in ending_figures_tables.h. */
static const uint32_t FIGURE_COLOURS[][2] = {
    { 0xC29754, 0xC2974C }, { 0xC2974C, 0xC29744 }, { 0xC29744, 0xC2973C }, { 0xC2973C, 0xC29734 },
    { 0xC297F4, 0xC297EC }, { 0xC29794, 0xC2978C }, { 0xC297B4, 0xC297AC }, { 0xC297D4, 0xC297CC },
    { 0xC29834, 0xC2982C }, { 0xC29814, 0xC2980C }, { 0xC2957C, 0xC29574 }, { 0xC29774, 0xC2976C },
};

void convert_ending_figures(void)
{
    static const uint32_t SWAYER_TABLES[][2] = {
        { 0xCFF7B5, 0xCFF765 }, { 0xCFF7CD, 0xCFF77D }, { 0xCFF7E5, 0xCFF795 },
    };
    Pictures pictures = { 0 };
    for (size_t i = 0; i < COUNT(FIGURE_LISTS); i++) {
        add_pictures(&pictures, ver(FIGURE_LISTS[i][0], FIGURE_LISTS[i][1]));
    }

    /* The original adds the middle of the sway in twice. */
    Bytes out = { 0 };
    for (size_t i = 0; i < COUNT(SWAYER_TABLES); i++) {
        for (uint32_t n = 0; n < SWAYERS; n++) {
            uint32_t entry = ver(SWAYER_TABLES[i][0], SWAYER_TABLES[i][1]) + n * 4;
            add_pictures(&pictures, 0xCF0000u | rom16(entry));
            put8(&out, rom8(entry + 2) * 2);
            put8(&out, rom8(entry + 3));
        }
    }
    pack_bytes("ending_swayers", &out, 2 * SWAYERS);
    /* They begin at bytes of the program itself, by the places of their tasks: every second from the 32nd on. */
    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < SWAYERS; n++) {
        put8(&out, rom8(ver(0xC3CB68, 0xC3DAE3) + 32 + n * 2));
    }
    pack_bytes("ending_swayer_angles", &out, 1);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 2 * CAST; n++) {
        uint32_t entry = ver(0xC28DE4, 0xC28DD4) + n * 3;
        add_pictures(&pictures, BANK | rom16(entry));
        put8(&out, rom8(entry + 2));
    }
    pack_bytes("ending_full_name_across", &out, 2);

    Bytes lines = { 0 }, cards = { 0 };
    add_credits(&pictures, &lines, &cards);
    pack_pictures("ending_figures_pictures", &pictures);
    pack_bytes("ending_credit_lines", &lines, 4);
    pack_bytes("ending_credit_cards", &cards, 4);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 7; n++) {                  /* the fourth of each is not used */
        put_rom(&out, ver(0xC3CE6E, 0xC3DDEC) + n * 8, 6);
    }
    pack_bytes("ending_flyer_legs", &out, 6);
    pack_rom("ending_hop_steps", ver(0xCFF55E, 0xCFF50E), 16, 1);
    out = (Bytes){ 0 };
    for (size_t i = 0; i < COUNT(FIGURE_COLOURS); i++) {
        put_rom(&out, ver(FIGURE_COLOURS[i][0], FIGURE_COLOURS[i][1]), 32);
    }
    pack_bytes("ending_figures_colours", &out, 32);
}

/* ---- the ending's scenes and THE END ---- */

#define GROUND_TILES 256
#define BLOCK 32
#define HALF_WIDTH 128
#define HALF_HEIGHT 64
#define PIECES 6
#define PIECE_WIDTH 14
#define PIECE_HEIGHT 6
#define PIECES_FIRST 0x4BC8

/* `size` bytes of an unpacked block as `count` tiles, the last filled up with empty dots. */
static void put_art(Bytes *out, const Bytes *data, size_t first, size_t size, size_t count, int planes)
{
    size_t whole = count * (size_t)planes * 8;
    if (first > data->size) {
        fail("unpacked data breaks off");
    }
    size = size < data->size - first ? size : data->size - first;
    if (size > whole) {
        fail("%u bytes are more than %u tiles", (unsigned)size, (unsigned)count);
    }
    Bytes art = { 0 };
    put(&art, data->data + first, size);
    put_zeros(&art, whole - size);
    put_tiles(out, art.data, whole, planes);
}

static void pack_art(const char *name, const Bytes *data, size_t first, size_t size, size_t count, int planes)
{
    Bytes out = { 0 };
    put_art(&out, data, first, size, count, planes);
    pack_bytes(name, &out, TILE);
}

/* The ground's tiles with 256 colours: a dot that is not see-through gets its tile's sixteen. */
static void put_ground_art(Bytes *out, const Bytes *data, size_t first, size_t count, uint32_t palettes)
{
    size_t start = out->size;
    put_art(out, data, first, count * 32, GROUND_TILES, 4);
    for (size_t dot = 0; dot < count * TILE; dot++) {
        if (out->data[start + dot]) {
            out->data[start + dot] |= (uint8_t)(rom8(palettes + (uint32_t)(dot / TILE)) << 4);
        }
    }
}

/* Half a ground: eight blocks of 32 by 32 tiles, each taken from its place in the numbers and put at its place. */
static void put_ground_map(Bytes *out, const Bytes *data, size_t first, uint32_t layout)
{
    size_t start = out->size;
    put_zeros(out, HALF_WIDTH * HALF_HEIGHT);
    for (uint32_t n = 0; n < 8; n++) {
        size_t source = rom16(layout + n * 4), place = rom16(layout + n * 4 + 2) / 2;   /* they were every other byte */
        if (place + (BLOCK - 1) * HALF_WIDTH + BLOCK > HALF_WIDTH * HALF_HEIGHT) {
            fail("a block lies outside of the ground");
        }
        for (size_t row = 0; row < BLOCK; row++) {
            memcpy(out->data + start + place + row * HALF_WIDTH, part_of(data, first + source + row * BLOCK, BLOCK),
                   BLOCK);
        }
    }
}

static void pack_ending_ground(const Bytes *data)
{
    /* by EndingGround */
    static const struct { uint32_t first, us, japanese; } MAPS[] = {
        { 0x3C1A, 0xCFFB09, 0xCFFAB9 }, { 0x3C1A, 0xCFFAA9, 0xCFFA59 }, { 0x441A, 0xCFFAE9, 0xCFFA99 },
        { 0x1D3A, 0xCFFAE9, 0xCFFA99 }, { 0x6CFA, 0xCFFAC9, 0xCFFA79 }, { 0x6CFA, 0xCFFAA9, 0xCFFA59 },
    };
    Bytes out = { 0 };
    put_ground_art(&out, data, 0x2D3A, 119, ver(0xCFF969, 0xCFF919));
    put_ground_art(&out, data, 0x541A, 199, ver(0xCFF9E1, 0xCFF991));
    pack_bytes("ending_ground_art", &out, GROUND_TILES * TILE);
    out = (Bytes){ 0 };
    for (size_t i = 0; i < COUNT(MAPS); i++) {
        put_ground_map(&out, data, MAPS[i].first, ver(MAPS[i].us, MAPS[i].japanese));
    }
    pack_bytes("ending_ground_maps", &out, HALF_WIDTH * HALF_HEIGHT);
    pack_rom("ending_sines", 0xC2FC6D, 256, 2);
}

/* The letters of the names and credits, of 4 colours. The last few of the 144 are not in the block: they are empty. */
static void pack_ending_letters(void)
{
    Bytes data = unpack(ver(0xC4BA00, 0xCEB500)), out = { 0 };
    pack_art("ending_letter_art", &data, 0, data.size, 144, 2);
    for (uint32_t n = 0; n < 64; n++) {
        put_art(&out, &data, rom8(ver(0xC29854, 0xC2984C) + n) * 16u, 16, 1, 2);
        put_zeros(&out, TILE);
    }
    pack_bytes("credit_spread_art", &out, TILE);
    out = (Bytes){ 0 };
    put_rom_tiles(&out, ver(0xC487C0, 0xC481C0), 32 * 16, 2);
    if (!g_japanese) {
        Bytes more = { 0 };
        put_rom_tiles(&more, 0xC48C10, 16, 2);
        put_rom_tiles(&more, 0xC48FB0, 16, 2);
        memcpy(out.data + 26 * TILE, more.data, 2 * TILE);
    }
    pack_bytes("ending_small_art", &out, TILE);
}

/* What is sent of each packed set; some end in the middle of a tile. */
static void pack_ending_figure_art(void)
{
    Bytes common = unpack(ver(0xC4F6FB, 0xCEF1FB)), second = unpack(0xD99D4B), gau = unpack(0xD9A4E5);
    Bytes shadow = unpack(ver(0xC4F477, 0xCEEF77));
    pack_art("ending_common_figures", &common, 0, 0xDF0, 112, 4);
    pack_art("ending_second_figures", &second, 0, 0x800, 64, 4);
    pack_art("ending_gau_figures", &gau, 0, 0xC0, 12, 2);
    pack_art("ending_shadow_figures", &shadow, 0, 0x380, 28, 4);
}

/* The camera's moves: the pad's word as it is, its numbers are the game's too. */
static int move_of(uint32_t place)
{
    return rom16(place);
}

/* An entry names width and height, where the piece lies (from 0x4000 of the block on) and where it goes. */
static int piece_of(uint32_t place)
{
    const uint8_t *entry = rom_at((place & 0xFF0000) | rom16(place), 8);
    int from = 0x4000 + word_at(entry, 4) - PIECES_FIRST;
    int down = from / (PIECE_HEIGHT * ROW * 2), across = from % (PIECE_HEIGHT * ROW * 2) / (PIECE_WIDTH * 2);
    if (word_at(entry, 0) != PIECE_WIDTH * 2 || word_at(entry, 2) != PIECE_HEIGHT || word_at(entry, 6) != 0x3AD9
        || from < 0 || down >= PIECES / 2 || across > 1
        || from != down * PIECE_HEIGHT * ROW * 2 + across * PIECE_WIDTH * 2) {
        fail("a piece of another size or place: %06X", (unsigned)place);
    }
    return down * 2 + across;
}

/* MenuFrame lists: a word made into the frame's number by number_of, and how long it stays. */
static void pack_frame_lists(const char *name, const uint32_t (*lists)[2], size_t count, int (*number_of)(uint32_t))
{
    Bytes starts = { 0 }, rows = { 0 };
    for (size_t n = 0; n < count; n++) {
        uint32_t place = ver(lists[n][0], lists[n][1]);
        int length;
        put16(&starts, (int)(rows.size / 4));
        do {
            length = rom8(place + 2);
            put16(&rows, number_of(place));
            put8(&rows, length);
            put8(&rows, 0);
            place += 3;
        } while (length < FRAME_HOLD);
    }
    pack_bytes(name_with(name, "_lists"), &starts, 2);
    pack_bytes(name_with(name, "_frames"), &rows, 4);
}

static void put_cells(Bytes *out, const Bytes *data, size_t first, size_t count, int added)
{
    const uint8_t *words = part_of(data, first, count * 2);
    for (size_t n = 0; n < count; n++) {
        put_cell(out, (word_at(words, n * 2) + added) & 0xFFFF);
    }
}

static void pack_flat_scenes(void)
{
    /* by PIECES_ */
    static const uint32_t LISTS[][2] = {
        { 0xC28B72, 0xC28B62 }, { 0xC28B63, 0xC28B53 }, { 0xC28B45, 0xC28B35 }, { 0xC28B54, 0xC28B44 },
    };
    static const struct { const char *name; size_t first, rows; } MAPS[] = {
        { "ending_flat_cells", 0x38A0, 30 }, { "ending_part_cells", 0x4020, 17 }, { "ending_behind_cells", 0x4448, 30 },
    };
    Bytes data = unpack(ver(0xC4C008, 0xCEBB08)), out = { 0 };
    put_tiles(&out, part_of(&data, 0, 453 * 32), 453 * 32, 4);
    pack_bytes("ending_flat_art", &out, TILE);
    for (size_t i = 0; i < COUNT(MAPS); i++) {
        out = (Bytes){ 0 };
        put_cells(&out, &data, MAPS[i].first, MAPS[i].rows * ROW, 0);
        pack_bytes(MAPS[i].name, &out, ROW * CELL);
    }

    /* The part that moves: three rows of two pieces, behind the maps. */
    out = (Bytes){ 0 };
    for (size_t n = 0; n < PIECES; n++) {
        size_t source = PIECES_FIRST + PIECE_HEIGHT * ROW * 2 * (n / 2) + PIECE_WIDTH * 2 * (n % 2);
        for (size_t row = 0; row < PIECE_HEIGHT; row++) {
            put_cells(&out, &data, source + row * ROW * 2, PIECE_WIDTH, 0);
        }
    }
    pack_bytes("ending_pieces", &out, PIECE_WIDTH * PIECE_HEIGHT * CELL);
    pack_frame_lists("ending_map_lists", LISTS, COUNT(LISTS), piece_of);
}

/* By ENDING_SET_. All but the last lie eight bytes further on in the American version. */
static void pack_ending_colours(void)
{
    static const uint32_t PLACES[] = {
        0xC2953C, 0xC2955C, 0xC2959C, 0xC295BC, 0xC295DC, 0xC295FC, 0xC2961C, 0xC2963C,
        0xC2965C, 0xC2967C, 0xC2969C, 0xC296DC, 0xC296FC, 0xC29754, 0xC2974C, 0xC29774,
    };
    Bytes out = { 0 };
    for (size_t i = 0; i < COUNT(PLACES); i++) {
        put_rom(&out, ver(PLACES[i], PLACES[i] - 8), 32);
    }
    put_rom(&out, ver(0xC310D4, 0xC3113F), 32);
    pack_bytes("ending_colours", &out, 32);
}

void convert_ending_scenes(void)
{
    /* by SCENE_ */
    static const uint32_t SCENES[][2] = {
        { 0xC28CDC, 0xC28CCC }, { 0xC28CF0, 0xC28CE0 }, { 0xCFF809, 0xCFF7B9 }, { 0xCFF7FD, 0xCFF7AD },
        { 0xC28BB1, 0xC28BA1 }, { 0xC28BEC, 0xC28BDC }, { 0xC28C25, 0xC28C15 }, { 0xC28C60, 0xC28C50 },
    };
    /* in the order of MOVES_ */
    static const uint32_t MOVES[][2] = {
        { 0xC28A70, 0xC28A60 }, { 0xC28AD9, 0xC28AC9 }, { 0xC28AFA, 0xC28AEA }, { 0xC28B36, 0xC28B26 },
        { 0xC28B39, 0xC28B29 }, { 0xC28B3C, 0xC28B2C }, { 0xC28B42, 0xC28B32 },
    };
    Bytes data = unpack(0xD9568F);      /* sprites, ground tiles and ground maps, one behind the other */
    pack_ending_ground(&data);
    pack_art("ending_sprite_art", &data, 0, 0x17BA, 190, 4);
    pack_art("ending_extra_art", &data, 0x17BA, 0x580, 44, 4);
    pack_ending_letters();
    pack_ending_figure_art();
    Pictures pictures = { 0 };
    for (size_t i = 0; i < COUNT(SCENES); i++) {
        add_pictures(&pictures, ver(SCENES[i][0], SCENES[i][1]));
    }
    pack_pictures("ending_scene_pictures", &pictures);
    pack_frame_lists("ending_moves", MOVES, COUNT(MOVES), move_of);
    pack_flat_scenes();
    pack_ending_colours();

    Bytes out = { 0 };
    put_rom_tiles(&out, 0xE96300, 0xD00, 4);
    put_rom_tiles(&out, 0xC9FE00, 0x100, 4);
    pack_bytes("the_end_art", &out, TILE);
    pack_rom("the_end_colours", 0xC9FF00, 128, 2);
}

/* ---- the cutscenes ----
 *
 * The cutscene program lies packed in the cartridge. Its own tables are found in it unpacked, by the places they have
 * where it runs, from PROGRAM on. */

#define PROGRAM 0x5000
#define SCREEN (32 * 32)        /* cells */
#define LINES 224
#define LETTERS 55              /* tiles of the credits' letters; past them it is empty */

static Bytes s_program, s_shared;

/* Places in the program, in the order of enum CutscenePalette. */
static const uint16_t PALETTES[][2] = {
    { 0x7465, 0x73F1 }, { 0x7445, 0x73D1 },  /* black, white */
    { 0x7B43, 0x7B05 }, { 0x7B63, 0x7B25 }, { 0x7B83, 0x7B45 }, { 0x7BA3, 0x7B65 }, { 0x7BC3, 0x7B85 }, /* the title */
    { 0x7C23, 0x7BE5 }, { 0x7BE3, 0x7BA5 }, { 0x7C03, 0x7BC5 },  /* clouds */
    { 0x5659, 0x560D }, { 0x5679, 0x562D }, { 0x5699, 0x564D }, { 0x56B9, 0x566D }, { 0x56D9, 0x568D }, /* lightning */
    { 0x7C43, 0x7C05 }, { 0x6498, 0x6443 },  /* flicker */
    { 0x6470, 0x641B }, { 0x6490, 0x643B }, { 0x6410, 0x63BB }, { 0x6430, 0x63DB }, { 0x6450, 0x63FB },
    { 0x6400, 0x63AB }, { 0x6CD2, 0x6C5E },  /* the shrinking picture */
    { 0x717D, 0x7109 }, { 0x71BD, 0x7149 }, { 0x71DD, 0x7169 }, { 0x719D, 0x7129 },     /* the split */
    { 0x5135, 0x7AE5 },  /* one for each version */
};

static const uint8_t *program_at(uint32_t place, size_t size)
{
    return part_of(&s_program, place - PROGRAM, size);
}

static int program8(uint32_t place)
{
    return *program_at(place, 1);
}

static int program16(uint32_t place)
{
    return word_at(program_at(place, 2), 0);
}

static void put_word_cells(Bytes *out, size_t first, size_t size, int added)
{
    put_cells(out, &s_shared, first, size / 2, added);
}

/* So many bytes of the shared block as tiles, a last one cut short filled up. */
static void pack_shared_tiles(const char *name, size_t first, size_t size, int planes)
{
    size_t tile = (size_t)planes * 8;
    pack_art(name, &s_shared, first, size, (size + tile - 1) / tile, planes);
}

/* The title's big picture: four screens in two rows of two. The second has the logo, in the fourth is nothing. */
static void put_title_row(Bytes *out, int screen, size_t row)
{
    int empty = (int)ver(0x0777, 0x0787);       /* one dark tile */
    size_t logo = ver(0x200, 0x140) / 2;
    for (size_t column = 0; column < ROW; column++) {
        size_t cell = row * ROW + column;
        if (screen == 0) {
            put_word_cells(out, 0x1BC0 + cell * 2, 2, 0);
        } else if (screen == 2) {
            put_word_cells(out, 0x2BC0 + cell * 2, 2, 0);
        } else if (screen == 1 && cell >= 8 * ROW && cell < 8 * ROW + logo) {
            put_word_cells(out, ver(0x8BE0, 0x8B60) + (cell - 8 * ROW) * 2, 2, (int)ver(0x0777, 0x0780));
        } else {
            put_cell(out, empty);
        }
    }
}

static void pack_title(void)
{
    Bytes out = { 0 };
    for (int half = 0; half < 2; half++) {
        for (size_t row = 0; row < SCREEN / ROW; row++) {
            put_title_row(&out, half * 2, row);
            put_title_row(&out, half * 2 + 1, row);
        }
    }
    pack_bytes("title_picture_map", &out, 64 * CELL);
    out = (Bytes){ 0 };
    put_word_cells(&out, 0x23C0, 31 * 64, 0);
    pack_bytes("title_next_rows", &out, 32 * CELL);

    uint8_t art[1024 * 32] = { 0 };
    size_t size = ver(0x1110, 0x0C00);
    memcpy(art, rom_at(0xDFDB00 + rom24(0xDFDA00 + 75 * 3), 0x2000), 0x2000);
    memcpy(art + 0x2000, part_of(&s_shared, 0x33C0, 0x4200), 0x4200);
    memcpy(art + ver(0x377, 0x380) * 32, part_of(&s_shared, ver(0x8DE0, 0x8CE0), size), size);
    out = (Bytes){ 0 };
    put_tiles(&out, art, sizeof art, 4);
    pack_bytes("title_picture_tiles", &out, TILE);

    size = ver(0x200, 0x1C0);
    out = (Bytes){ 0 };
    put_word_cells(&out, 0x7930, size, 0x1400);
    pack_bytes("title_near_cells", &out, 32 * CELL);
    pack_shared_tiles("title_near_art", ver(0x7B30, 0x7AF0), 0x6B0, 2);
    out = (Bytes){ 0 };
    put_word_cells(&out, ver(0x81E0, 0x81A0), size, 0);
    pack_bytes("title_far_cells", &out, 32 * CELL);
    pack_shared_tiles("title_far_art", ver(0x83E0, 0x8360), 0x800, 4);
    pack_shared_tiles("title_sprite_art", ver(0x9EF0, 0x98E0), ver(0x0FB8, 0x1160), 4);
    if (g_japanese) {
        out = (Bytes){ 0 };
        put_word_cells(&out, 0x8CA0, 0x40, 0x0780);
        pack_bytes("title_revealed_cells", &out, CELL);
    }
}

static void pack_march_ground(void)
{
    /* every tile has a group of 16 colours, and a dot of colour 0 stays see-through */
    static const struct { uint32_t number, skipped; } SETS[] = { { 34, 0 }, { 31, 0x800 }, { 32, 0 } };
    Bytes art = { 0 }, out = { 0 };
    for (size_t i = 0; i < COUNT(SETS); i++) {
        put_rom(&art, 0xDFDB00 + rom24(0xDFDA00 + SETS[i].number * 3) + SETS[i].skipped, 0x800);
    }
    put(&art, part_of(&s_shared, 0x0940, 0x400), 0x400);
    put_art(&out, &art, 0, art.size, 256, 4);
    const uint8_t *groups = program_at(ver(0x64B8, 0x6463), 256);
    for (size_t dot = 0; dot < out.size; dot++) {
        if (out.data[dot]) {
            out.data[dot] |= (uint8_t)((groups[dot / TILE] & 3) << 4);
        }
    }
    pack_bytes("march_ground_art", &out, TILE);

    /* its map: eight pieces of 32 by 32, four across and two down, and all of that twice, one above the other */
    uint8_t half[HALF_HEIGHT * HALF_WIDTH] = { 0 };
    for (uint32_t n = 0; n < 8; n++) {
        uint32_t entry = ver(0x62FB, 0x62A6) + n * 4;
        size_t source = (size_t)program16(entry), target = (size_t)program16(entry + 2) / 2;
        if (target + 31 * HALF_WIDTH + 32 > sizeof half) {
            fail("a piece lies outside of the march's ground");
        }
        for (size_t row = 0; row < 32; row++) {
            memcpy(half + target + row * HALF_WIDTH, part_of(&s_shared, 0x0BC0 + source + row * 32, 32), 32);
        }
    }
    out = (Bytes){ 0 };
    for (size_t n = 0; n < 2 * sizeof half; n++) {
        put16(&out, half[n % sizeof half]);
        put_zeros(&out, 4);
    }
    pack_bytes("march_ground_cells", &out, HALF_WIDTH * CELL);
}

static void pack_march(void)
{
    pack_march_ground();

    /* the sky: its first 17 rows are one tile, and no row past the 27th comes into view. Its tiles start at 0x200 */
    Bytes out = { 0 };
    for (int n = 0; n < 17 * 32; n++) {
        put_cell(&out, 0x3E87 - 0x200);
    }
    put_word_cells(&out, 0x23C0 + 17 * 64, 10 * 64, 0x2000 - 0x200);
    pack_bytes("march_sky_cells", &out, 32 * CELL);
    pack_shared_tiles("march_sky_art", 0x53C0, 0x2200, 4);
    pack_shared_tiles("march_sprite_art", 0, 0x0940, 4);
    pack_shared_tiles("credits_art", 0x75C0, 0x370, 2);

    /* what is taken away from each line: runs of lines with a shade, the same for red, green and blue */
    out = (Bytes){ 0 };
    int shade = 0;
    for (uint32_t run = ver(0x5C23, 0x5BD7); program8(run); run += 2) {
        int value = program8(run + 1), level = value & 31;
        shade = (value & 0x20 ? level : 0) | (value & 0x40 ? level : 0) << 5 | (value & 0x80 ? level : 0) << 10;
        for (int n = 0; n < program8(run); n++) {
            put16(&out, shade);
        }
    }
    while (out.size < LINES * 2) {
        put16(&out, shade);
    }
    out.size = LINES * 2;
    pack_bytes("march_shades", &out, 2);

    out = (Bytes){ 0 };
    for (uint32_t n = 0; n < 6; n++) {
        put(&out, program_at(ver(0x5B45, 0x5AF9) + n * 4 + 2, 2), 2);
    }
    pack_bytes("walker_pieces", &out, 2);
}

/* The pages of the credits: letters with their column and row. `numbers` gets the number of each page by its place. */
static void pack_credits(Found *numbers)
{
    Bytes pages = { 0 }, letters = { 0 };
    int frames;
    for (uint32_t entry = ver(0x5D47, 0x5CFB); frames = program8(entry + 2), true; entry += 3) {
        uint32_t place = (uint32_t)program16(entry);
        int fresh = (int)(pages.size / 8);
        if (*found_number(numbers, place, fresh) == fresh) {
            int row = (program16(place) - 0x4400) / 2, cell = row;
            int look = program8(place + 2);
            const uint8_t *shifts = program_at(ver(0x5F07, 0x5EB2) + (uint32_t)program8(place + 3) * 4, 4);
            size_t first = letters.size / 8;
            int tile;
            for (uint32_t at = place + 4; (tile = program8(at)) != 0; at++) {
                if (tile >= FRAME_HOLD) {
                    row += tile == FRAME_HOLD ? 64 : 32;
                    cell = row;
                    continue;
                }
                tile |= (look & 3) << 8;
                put8(&letters, cell % 32);
                put8(&letters, cell / 32 + 2);
                put16(&letters, tile < LETTERS ? tile : 0);
                put8(&letters, look >> 2 & 7);
                put8(&letters, look >> 5 & 1);
                put8(&letters, look >> 6 & 1);
                put8(&letters, look >> 7);
                cell++;
            }
            put16(&pages, (int)first);
            put16(&pages, (int)(letters.size / 8 - first));
            put(&pages, shifts, 4);
        }
        if (frames >= FRAME_HOLD) {
            break;
        }
    }
    pack_bytes("credits_pages", &pages, 8);
    pack_bytes("credits_letters_placed", &letters, 8);
}

/* The lists that the program plays: a value and its frames, up to the entry that ends it. */
typedef struct SceneLists {
    Bytes starts, entries, pictures, pieces;
    Found numbers;              /* of the pictures, by their places */
    Found pages;                /* of the credits */
    int first_tile;             /* of the pictures of the list that is added */
} SceneLists;

/* The number of the picture made of sprites at a place. */
static int scene_picture(SceneLists *lists, int place)
{
    int fresh = (int)(lists->pictures.size / 4);
    int number = *found_number(&lists->numbers, (uint32_t)place, fresh);
    if (number == fresh) {
        int count = program8((uint32_t)place);
        put16(&lists->pictures, (int)(lists->pieces.size / 10));
        put16(&lists->pictures, count);
        for (int n = 0; n < count; n++) {
            const uint8_t *piece = program_at((uint32_t)(place + 1 + n * 4), 4);
            int look = piece[3];
            put16(&lists->pieces, (piece[2] | (look & 1) << 8) - lists->first_tile);
            put8(&lists->pieces, piece[0] & 0x7F);
            put8(&lists->pieces, piece[1]);
            put8(&lists->pieces, look >> 1 & 7);
            put8(&lists->pieces, look >> 4 & 3);
            put8(&lists->pieces, piece[0] >> 7);
            put8(&lists->pieces, look >> 6 & 1);
            put8(&lists->pieces, look >> 7);
            put8(&lists->pieces, 0);
        }
    }
    return number;
}

static int scene_palette(SceneLists *lists, int place)
{
    (void)lists;
    for (size_t n = 0; n < COUNT(PALETTES); n++) {
        if (PALETTES[n][g_japanese] == place) {
            return (int)n;
        }
    }
    fail("a cutscene has colours that are not there: %04X", (unsigned)place);
}

static int scene_page(SceneLists *lists, int place)
{
    return *found_number(&lists->pages, (uint32_t)place, 0);
}

static int scene_number(SceneLists *lists, int value)
{
    (void)lists;
    return value;
}

/* `size`: bytes of an entry, all but the last its value. */
static void add_scene_list(SceneLists *lists, uint32_t place, uint32_t size, int (*number_of)(SceneLists *, int))
{
    int frames;
    put16(&lists->starts, (int)(lists->entries.size / 4));
    do {
        int value = size == 3 ? program16(place) : program8(place);
        frames = program8(place + size - 1);
        /* the entry that sends a list back to its start shows nothing */
        put16(&lists->entries, frames == FRAME_AGAIN ? 0 : number_of(lists, value));
        put8(&lists->entries, frames);
        put8(&lists->entries, 0);
        place += size;
    } while (frames < FRAME_HOLD);
}

static void add_scene_pictures(SceneLists *lists, uint32_t place, int first_tile)
{
    lists->first_tile = first_tile;
    add_scene_list(lists, place, 3, scene_picture);
}

/* In the order of enum CutsceneList. */
static void pack_scene_lists(SceneLists *lists)
{
    static const uint16_t SPLIT[][2] = {
        { 0x707A, 0x7006 }, { 0x70A6, 0x7032 }, { 0x70DA, 0x7066 }, { 0x70F6, 0x7082 }, { 0x7119, 0x70A5 },
    };
    add_scene_list(lists, ver(0x563E, 0x55F2), 3, scene_palette);
    for (uint32_t n = 1; n < 4; n++) {
        add_scene_pictures(lists, (uint32_t)program16(ver(0x5746, 0x56FA) + n * 2), 0x100);
    }
    add_scene_pictures(lists, ver(0x7A5C, 0x79F6), 0x100);
    add_scene_pictures(lists, ver(0x7A5F, 0x79F9), 0x100);
    for (uint32_t n = 0; n < 12; n += 2) {
        add_scene_pictures(lists, (uint32_t)program16(ver(0x5B45, 0x5AF9) + n * 2), 0x40);
    }
    for (uint32_t n = 0; n < 8; n++) {
        add_scene_pictures(lists, (uint32_t)program16(ver(0x5F6E, 0x5F19) + n * 2), 0x40);
    }
    add_scene_list(lists, ver(0x6027, 0x5FD2), 2, scene_number);
    add_scene_list(lists, ver(0x5D47, 0x5CFB), 3, scene_page);
    for (size_t i = 0; i < COUNT(SPLIT); i++) {
        add_scene_pictures(lists, ver(SPLIT[i][0], SPLIT[i][1]), 0);
    }
    pack_bytes("cutscene_list_starts", &lists->starts, 2);
    pack_bytes("cutscene_list_entries", &lists->entries, 4);
    pack_bytes("scene_pictures", &lists->pictures, 4);
    pack_bytes("scene_picture_pieces", &lists->pieces, 10);
}

void convert_cutscene(void)
{
    s_program = unpack(0xC2686C);
    s_shared = unpack(0xD8F000);
    pack_title();
    pack_march();

    Bytes data = unpack(0xD94E96), out = { 0 };
    pack_art("shrink_art", &data, 0, 0x7C0, 0x7C0 / 32, 4);
    for (size_t n = 0; n < 320; n++) {
        put16(&out, *part_of(&data, 0x7C0 + n, 1));
        put_zeros(&out, 4);
    }
    pack_bytes("shrink_cells", &out, 32 * CELL);

    data = unpack(0xECE900);
    pack_art("split_art", &data, 0, 0x0FE0, 0x0FE0 / 32, 4);
    out = (Bytes){ 0 };
    put_cells(&out, &data, 0x0FE0, 0x700 / 2, 0);
    pack_bytes("split_cells", &out, 32 * CELL);
    pack_art("split_sprite_art", &data, 0x16E0, 0x0DE0, 0x0DE0 / 32, 4);

    out = (Bytes){ 0 };
    for (size_t n = 0; n < COUNT(PALETTES); n++) {
        put(&out, program_at(PALETTES[n][g_japanese], 32), 32);
    }
    pack_bytes("cutscene_palettes", &out, 32);
    SceneLists lists = { 0 };
    pack_credits(&lists.pages);
    pack_scene_lists(&lists);
    pack("crack_places", program_at(ver(0x6EE9, 0x6E75), 20), 20, 2);
    pack("burst_places", program_at(ver(0x6F7B, 0x6F07), 8), 8, 2);
}
