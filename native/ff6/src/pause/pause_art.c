/* pause_art.c: the game's windows, letters and hand on the pause screen's own screen (pause_art.h). */
#include <string.h>

#include "data/field_frame_tables.h"
#include "data/menu_core_tables.h"
#include "pause/pause_art.h"
#include "system/game.h"

enum { TILE = 8, PALETTE = 16, GREY_MOST = 31 };

/* ---- dots ---- */

/* A 15-bit colour, red lowest, with some grey added or taken away. */
static u32 colour_of(u16 colour, int grey)
{
    u32 whole = 0xFF;

    for (int shift = 0; shift <= 10; shift += 5) {
        int part = (colour >> shift & GREY_MOST) + grey;

        part = part < 0 ? 0 : part > GREY_MOST ? GREY_MOST : part;
        whole = whole << 8 | (u32)(part << 3 | part >> 2);
    }
    return whole;
}

/* `greys`: for each line of the screen, or NULL. */
static void put_tile(ArtScreen *screen, int x, int y, const Tile *tile, const u16 *colours, const s8 *greys)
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

void art_clear(ArtScreen *screen)
{
    memset(screen, 0, sizeof *screen);
}

/* ---- windows ---- */

/* The shading of a menu that fills the screen (MenuWindowShading). */
static void find_greys(s8 greys[SCREEN_LINES])
{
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
        greys[line] = (s8)(sum->value != 0 ? -grey->value : grey->value);
    }
}

/* The window's palette: the design's seven colours are the player's own, the rest the menus'. */
static void find_window_colours(u16 colours[PALETTE])
{
    const Settings *settings = &game.settings;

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

void art_window(ArtScreen *screen, const MenuBox *box)
{
    const Tile *tiles = window_graphics[game.settings.window_design];
    u16 colours[PALETTE];
    s8 greys[SCREEN_LINES];

    find_window_colours(colours);
    find_greys(greys);
    for (unsigned y = 0; y < box->height + 2u; y++) {
        for (unsigned x = 0; x < box->width + 2u; x++) {
            put_tile(screen, (int)(box->x + x) * TILE, (int)(box->y + y) * TILE,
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
static const struct { u8 first; const char *signs; } letter_rows[] = {
#if JP
    { 0x20, "ABCDEFGHIJKLMNOPQRSTUVWXYZ" }, { 0x20, "abcdefghijklmnopqrstuvwxyz" }, { LETTER_ZERO, "0123456789" },
    { 0x60, "ハはヒひフふヘへホほカかキきクくケけコこサさシしスすセせソそタた" },
    { 0x80, "チちツつテてトとウうアあイいエえオおナなニにヌぬネねノのマまミみ" },
    { 0xA0, "ムむメめモもラらリりルるレれロろヤやユゆヨよワわンんヲをッっャゃ" },
    { 0xC0, "ュゅョょァーィ" }, { 0xC5, "-" }, { 0xC8, "ゥ!ェ?ォ%/:" }, { 0xD2, ".+" }
#else
    { 0x80, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/:\"'-.," }, { 0xC8, ";#+()%~" }
#endif
};

static u8 letter_of(u32 sign)
{
    for (size_t i = 0; i < COUNT(letter_rows); i++) {
        int place = place_in(letter_rows[i].signs, sign);

        if (place >= 0) {
            return (u8)(letter_rows[i].first + place);
        }
    }
    return NO_LETTER;
}

/* A sign's letter, and the mark that stands above it. A voiced kana comes right behind its plain one, and a half voiced
   one behind that. */
static u8 find_letter(u32 sign, u8 *mark)
{
    enum { MARK_VOICED = 0x51, MARK_HALF_VOICED = 0x52, KANA = 0x3040 };
    u8 letter = letter_of(sign);

    *mark = NO_LETTER;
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

void art_text(ArtScreen *screen, int x, int y, const char *text, u8 colour)
{
    enum { COLOUR_LIT = 3 };
    u16 colours[4];

    memcpy(colours, &menu_text_colours[colour * PALETTE], sizeof colours);
    if (colour == LETTERS_WHITE) {
        colours[COLOUR_LIT] = game.settings.text_colour;        /* the player's own */
    }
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

/* ---- the hand ---- */

/* Two tiles by two, whose colours are the last four of their palette. */
void art_hand(ArtScreen *screen, int x, int y)
{
    enum { WIDE = 16, ABOVE = 1, TILES_IN_ROW = 16, FIRST_COLOUR = PALETTE - 4 };
    u16 colours[PALETTE] = { 0 };

    memcpy(&colours[FIRST_COLOUR], menu_last_sprite_colours, 4 * sizeof *colours);
    for (int part = 0; part < 4; part++) {
        put_tile(screen, x - WIDE + part % 2 * TILE, y - ABOVE + part / 2 * TILE,
                 &menu_sprite_tiles[part % 2 + part / 2 * TILES_IN_ROW], colours, NULL);
    }
}

/* ---- arrows ---- */

/* Whether a dot of an arrow that points up is lit. It is as many dots high from the front as from the back. */
static bool arrow_lit(int across, int down)
{
    enum { TOP = 2, BOTTOM = 5 };
    int beside = across < TILE / 2 ? TILE / 2 - 1 - across : across - TILE / 2;

    return down >= TOP && down <= BOTTOM && beside <= down - TOP;
}

void art_arrow(ArtScreen *screen, int x, int y, ArtWay way)
{
    enum { LIT = 3 };
    u16 colours[4] = { 0 };
    Tile tile = { 0 };

    for (int row = 0; row < TILE; row++) {
        for (int column = 0; column < TILE; column++) {
            int down = way == WAY_UP ? row : way == WAY_DOWN ? TILE - 1 - row : way == WAY_LEFT ? column
                : TILE - 1 - column;

            tile.dots[row][column] = arrow_lit(way == WAY_UP || way == WAY_DOWN ? column : row, down) ? LIT : 0;
        }
    }
    colours[LIT] = game.settings.text_colour;
    put_tile(screen, x, y, &tile, colours, NULL);
}
