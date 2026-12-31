/* pause_art.c: the game's windows, letters and hand on the pause screen's own screen (pause_art.h). */
#include <string.h>

#include "data/field_frame_tables.h"
#include "data/field_objects_tables.h"
#include "data/menu_core_tables.h"
#include "pause/pause_art.h"
#include "system/game.h"
#include "video/shades.h"

enum { TILE = 8, PALETTE = 16, GREY_MOST = 31 };

/* ---- dots ---- */

/* A step of a colour's part as the display has it, 0 to 255. */
static float light_of(int step)
{
    return (float)(step << 3 | step >> 2);
}

/* A 15-bit colour, red lowest, with some grey added or taken away, which may lie between two steps. */
static u32 colour_of(u16 colour, float grey)
{
    u32 whole = 0xFF;

    for (int shift = 0; shift <= 10; shift += 5) {
        float part = (float)(colour >> shift & GREY_MOST) + grey;
        int step = part <= 0 ? 0 : part >= GREY_MOST ? GREY_MOST : (int)part;
        float light = light_of(step);

        if (part > (float)step && step < GREY_MOST) {
            light += (light_of(step + 1) - light) * (part - (float)step);
        }
        whole = whole << 8 | (u32)(light + 0.5f);
    }
    return whole;
}

/* `greys`: for each line of the screen, or NULL. */
static void put_tile(ArtScreen *screen, int x, int y, const Tile *tile, const u16 *colours, const float *greys)
{
    for (int row = 0; row < TILE; row++) {
        for (int column = 0; column < TILE; column++) {
            int line = y + row, across = x + column;
            u8 dot = tile->dots[row][column];

            if (dot != 0 && line >= 0 && line < SCREEN_LINES && across >= 0 && across < SCREEN_WIDTH) {
                screen->dots[line][across] = colour_of(colours[dot], greys != NULL ? greys[line] : 0);
            }
        }
    }
}

void art_dot(ArtScreen *screen, int x, int y, u16 colour)
{
    if (y >= 0 && y < SCREEN_LINES && x >= 0 && x < SCREEN_WIDTH) {
        screen->dots[y][x] = colour_of(colour, 0);
    }
}

void art_tile(ArtScreen *screen, int x, int y, const Tile *tile, const u16 *colours, bool mirrored)
{
    for (int row = 0; row < TILE; row++) {
        for (int column = 0; column < TILE; column++) {
            u8 dot = tile->dots[row][column];

            if (dot != 0) {
                art_dot(screen, x + (mirrored ? TILE - 1 - column : column), y + row, colours[dot]);
            }
        }
    }
}

void art_clear(ArtScreen *screen)
{
    memset(screen, 0, sizeof *screen);
}

/* ---- whose look ---- */

static const Settings *look;            /* NULL: the player's own */

void art_look_of(const Settings *settings)
{
    look = settings;
}

static const Settings *look_now(void)
{
    return look != NULL ? look : &game.settings;
}

/* ---- windows ---- */

/* The shading of a menu that fills the screen (MenuWindowShading), smooth from step to step. */
static void find_greys(float greys[SCREEN_LINES])
{
    u8 steps[SCREEN_LINES];             /* GREY_MOST: no grey */
    const ShadingRun *sum = (const ShadingRun *)block(&menu_shading_sums, 0).at;
    const ShadingRun *grey = (const ShadingRun *)block(&menu_shading_greys, 0).at;
    unsigned sum_until = sum->lines, grey_until = grey->lines;

    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        while (line >= sum_until && sum[1].lines != 0) {
            sum++;
            sum_until += sum->lines;
        }
        while (line >= grey_until && grey[1].lines != 0) {
            grey++;
            grey_until += grey->lines;
        }
        steps[line] = (u8)(sum->value != 0 ? GREY_MOST - grey->value : GREY_MOST + grey->value);
    }
    shade_between(steps, SCREEN_LINES, 1, false, greys);
    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        greys[line] -= GREY_MOST;
    }
}

/* The window's palette: the design's seven colours are the player's own, the rest the menus'. */
static void find_window_colours(u16 colours[PALETTE])
{
    const Settings *settings = look_now();

    memcpy(colours, &menu_text_colours[COLOURS_WINDOWS], PALETTE * sizeof *colours);
    memcpy(&colours[1], settings->window_colours[settings->window_design], sizeof settings->window_colours[0]);
}

/* Which of a window's 28 tiles stands at a place in it, counted from its upper left corner (menu_frame_tiles). */
static unsigned frame_use(const MenuBox *box, unsigned x, unsigned y)
{
    enum { TOP = 16, BOTTOM = 18, SIDES_ODD = 20, SIDES_EVEN = 22, CORNERS_ABOVE = 24, CORNERS_BELOW = 26 };
    enum { PATTERN = 4 };
    bool left = x == 0, right = x == box->width + 1u;

    if (y == 0) {
        return left || right ? CORNERS_ABOVE + right : TOP + (x - 1) % 2;
    }
    if (y == box->height + 1u) {
        return left || right ? CORNERS_BELOW + right : BOTTOM + (x - 1) % 2;
    }
    if (left || right) {
        return (y % 2 == 1 ? SIDES_ODD : SIDES_EVEN) + right;
    }
    return (y - 1) % PATTERN * PATTERN + (x - 1) % PATTERN;
}

void art_window(ArtScreen *screen, const MenuBox *box, int down)
{
    const Tile *tiles = window_graphics[look_now()->window_design];
    u16 colours[PALETTE];
    float greys[SCREEN_LINES];

    find_window_colours(colours);
    find_greys(greys);
    for (unsigned y = 0; y < box->height + 2u; y++) {
        for (unsigned x = 0; x < box->width + 2u; x++) {
            put_tile(screen, (int)(box->x + x) * TILE, (int)(box->y + y) * TILE + down,
                     &tiles[menu_frame_tiles[frame_use(box, x, y)]], colours, greys);
        }
    }
}

/* ---- letters ---- */

enum { NO_LETTER = 0, END_OF_TEXT = 0 };

/* The next sign of a text, and the text on; END_OF_TEXT. */
static u32 next_sign(const char **text)
{
    const u8 *at = (const u8 *)*text;
    unsigned more = at[0] >= 0xE0 ? 2 : at[0] >= 0xC0 ? 1 : 0;
    u32 sign = more == 2 ? at[0] & 0x0Fu : more == 1 ? at[0] & 0x1Fu : at[0];

    if (sign == END_OF_TEXT) {
        return END_OF_TEXT;
    }
    for (at++; more > 0 && *at != 0; at++, more--) {
        sign = sign << 6 | (*at & 0x3Fu);
    }
    *text = (const char *)at;
    return sign;
}

/* The place of a sign in a row of them; -1: it is not there. */
static int place_in(const char *row, u32 sign)
{
    int place = 0;

    for (u32 there = next_sign(&row); there != END_OF_TEXT; there = next_sign(&row), place++) {
        if (there == sign) {
            return place;
        }
    }
    return -1;
}

/* The menus' letters, as they follow each other among the tiles. */
typedef struct LetterRow { u8 first; const char *signs; } LetterRow;
static const LetterRow rows_english[] = {
    { 0x80, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/:\"'-.," }, { 0xC8, ";#+()%~" }
};
static const LetterRow rows_japanese[] = {
    { 0x20, "ABCDEFGHIJKLMNOPQRSTUVWXYZ" }, { 0x20, "abcdefghijklmnopqrstuvwxyz" }, { 0x53, "0123456789" },
    { 0x60, "ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタた" },
    { 0x80, "チちツつテてトとウうアあイいエえオおナなニにヌぬネねノのマまミみ" },
    { 0xA0, "ムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃ" },
    { 0xC0, "ュゅョょァーィ" }, { 0xC5, "-" }, { 0xC8, "ゥ!ェ?ォ%/:" }, { 0xD2, ".+" }
};

static u8 letter_of(u32 sign)
{
    const LetterRow *rows = VER(rows_english, rows_japanese);
    size_t count = VER(COUNT(rows_english), COUNT(rows_japanese));

    for (size_t i = 0; i < count; i++) {
        int place = place_in(rows[i].signs, sign);

        if (place >= 0) {
            return (u8)(rows[i].first + place);
        }
    }
    return NO_LETTER;
}

/* A sign's letter, and the mark that stands above it. A voiced kana comes right behind its plain one, and a half voiced
   one behind that. */
static u8 find_letter(u32 sign, u8 *mark)
{
    enum { MARK_VOICED = 0x51, MARK_HALF_VOICED = 0x52, KANA = 0x3040 };
    enum { VU = 0x30F4, VU_PLAIN = 0x30A6 };        /* the one voiced kana that lies elsewhere */
    u8 letter = letter_of(sign);

    *mark = NO_LETTER;
    if (JP && sign == VU) {
        *mark = MARK_VOICED;
        return letter_of(VU_PLAIN);
    }
    if (JP && letter == NO_LETTER && sign > KANA) {
        letter = letter_of(sign - 1);
        *mark = MARK_VOICED;
        if (letter == NO_LETTER) {
            letter = letter_of(sign - 2);
            *mark = MARK_HALF_VOICED;
        }
    }
    return letter;
}

enum { LETTER_COLOURS = 4 };

static void find_letter_colours(u16 colours[LETTER_COLOURS], u8 colour)
{
    enum { COLOUR_LIT = 3 };

    memcpy(colours, &menu_text_colours[colour * PALETTE], LETTER_COLOURS * sizeof *colours);
    if (colour == LETTERS_WHITE) {
        colours[COLOUR_LIT] = look_now()->text_colour;          /* the player's own */
    }
}

void art_text(ArtScreen *screen, int x, int y, const char *text, u8 colour)
{
    u16 colours[LETTER_COLOURS];

    find_letter_colours(colours, colour);
    for (u32 sign = next_sign(&text); sign != END_OF_TEXT; sign = next_sign(&text), x += LETTER_DOTS) {
        u8 mark, letter = find_letter(sign, &mark);

        if (letter != NO_LETTER) {
            put_tile(screen, x, y, &menu_letter_tiles[letter], colours, NULL);
        }
        if (letter != NO_LETTER && mark != NO_LETTER) {
            put_tile(screen, x, y - TILE, &menu_letter_tiles[mark], colours, NULL);
        }
    }
}

/* A voiced kana of a tall text as its plain one, and the mark over it (MenuTextTall). */
static u8 plain_letter(u8 letter, u8 *mark)
{
    enum { VOICED = 0x20, HALF_VOICED = 0x49, PLAIN = 0x53, MARK_VOICED = 0x51, MARK_HALF_VOICED = 0x52 };
    enum { VOICED_TO_PLAIN = 0x40, HALF_VOICED_TO_PLAIN = 0x17 };

    if (letter >= HALF_VOICED && letter < PLAIN) {
        *mark = MARK_HALF_VOICED;
        return letter + HALF_VOICED_TO_PLAIN;
    }
    if (letter >= VOICED && letter < HALF_VOICED) {
        *mark = MARK_VOICED;
        return letter + VOICED_TO_PLAIN;
    }
    return letter;
}

void art_letters(ArtScreen *screen, int x, int y, const u8 *letters, bool tall, u8 colour)
{
    u16 colours[LETTER_COLOURS];

    find_letter_colours(colours, colour);
    for (; *letters != 0; letters++, x += LETTER_DOTS) {
        u8 mark = LETTER_EMPTY, letter = JP && tall ? plain_letter(*letters, &mark) : *letters;

        put_tile(screen, x, y, &menu_letter_tiles[letter], colours, NULL);
        if (mark != LETTER_EMPTY) {
            put_tile(screen, x, y - TILE, &menu_letter_tiles[mark], colours, NULL);
        }
    }
}

/* The sign of a plain letter; END_OF_TEXT: it is a picture, or a blank. */
static u32 sign_of(u8 letter)
{
    const LetterRow *rows = VER(rows_english, rows_japanese);
    size_t count = VER(COUNT(rows_english), COUNT(rows_japanese));

    for (size_t i = 0; i < count; i++) {
        const char *row = rows[i].signs;
        u32 sign = letter >= rows[i].first ? next_sign(&row) : END_OF_TEXT;

        for (unsigned at = rows[i].first; sign != END_OF_TEXT; at++, sign = next_sign(&row)) {
            if (at == letter) {
                return sign;
            }
        }
    }
    return END_OF_TEXT;
}

/* A sign in UTF-8; gives back its bytes. */
static unsigned put_sign_bytes(char bytes[3], u32 sign)
{
    if (sign < 0x80) {
        bytes[0] = (char)sign;
        return 1;
    }
    bytes[0] = (char)(0xE0 | sign >> 12);
    bytes[1] = (char)(0x80 | (sign >> 6 & 0x3F));
    bytes[2] = (char)(0x80 | (sign & 0x3F));
    return 3;
}

void art_name(char *text, size_t room, const u8 *name, unsigned letters)
{
    enum { MARK_VOICED = 0x51, SIGN_BYTES = 3, U = 0x30A6, VU = 0x30F4, BLANK_TOO = 0xFE };
    size_t at = 0, end = 0;

    for (unsigned n = 0; n < letters && at + SIGN_BYTES < room; n++) {
        u8 mark = NO_LETTER, letter = JP ? plain_letter(name[n], &mark) : name[n];
        u32 sign = sign_of(letter);

        if (letter == LETTER_EMPTY || letter == BLANK_TOO) {
            text[at++] = ' ';
            continue;
        }
        if (sign == END_OF_TEXT) {
            continue;
        }
        if (mark != NO_LETTER) {
            sign = sign == U ? VU : sign + (mark == MARK_VOICED ? 1 : 2);
        }
        at += put_sign_bytes(&text[at], sign);
        end = at;
    }
    text[end] = '\0';
}

bool art_has_letters(const char *text)
{
    for (u32 sign = next_sign(&text); sign != END_OF_TEXT; sign = next_sign(&text)) {
        u8 mark;

        if (sign != ' ' && find_letter(sign, &mark) == NO_LETTER) {
            return false;
        }
    }
    return true;
}

/* ---- the menus' sprites ---- */

/* One of two tiles by two, whose colours are the last four of their palette. */
static void put_sprite(ArtScreen *screen, int x, int y, unsigned first_tile, const u16 last_colours[4])
{
    enum { TILES_IN_ROW = 16, FIRST_COLOUR = PALETTE - 4 };
    u16 colours[PALETTE] = { 0 };

    memcpy(&colours[FIRST_COLOUR], last_colours, 4 * sizeof *colours);
    for (unsigned part = 0; part < 4; part++) {
        put_tile(screen, x + (int)(part % 2) * TILE, y + (int)(part / 2) * TILE,
                 &menu_sprite_tiles[first_tile + part % 2 + part / 2 * TILES_IN_ROW], colours, NULL);
    }
}

void art_hand(ArtScreen *screen, int x, int y)
{
    enum { HAND = 0, WIDE = 16, ABOVE = 1 };

    put_sprite(screen, x - WIDE, y - ABOVE, HAND, menu_last_sprite_colours);
}

void art_ailment(ArtScreen *screen, int x, int y, unsigned sign)
{
    enum { FIRST_SIGN = 32 };

    put_sprite(screen, x, y, FIRST_SIGN + 2 * sign, menu_hand_colours);
}

void art_portrait(ArtScreen *screen, int x, int y, u8 portrait)
{
    enum { TILES_ACROSS = 5 };

    for (int i = 0; i < PORTRAIT_TILES; i++) {
        put_tile(screen, x + i % TILES_ACROSS * TILE, y + i / TILES_ACROSS * TILE,
                 &portraits[portrait][portrait_tile_order[i]], portrait_palettes[portrait], NULL);
    }
}

/* ---- the pause's bars ---- */

enum { SIGN_LIT = 3 };

/* In the letters' own white, which the player chooses. */
static void put_sign(ArtScreen *screen, int x, int y, const Tile *tile)
{
    u16 colours[4] = { [SIGN_LIT] = game.settings.text_colour };

    put_tile(screen, x, y, tile, colours, NULL);
}

void art_pause(ArtScreen *screen, int x, int y)
{
    enum { TOP = 1, BOTTOM = 6, BAR = 2, FIRST = 1, SECOND = 5 };
    Tile tile = { 0 };

    for (int row = TOP; row <= BOTTOM; row++) {
        for (int beside = 0; beside < BAR; beside++) {
            tile.dots[row][FIRST + beside] = SIGN_LIT;
            tile.dots[row][SECOND + beside] = SIGN_LIT;
        }
    }
    put_sign(screen, x, y, &tile);
}
