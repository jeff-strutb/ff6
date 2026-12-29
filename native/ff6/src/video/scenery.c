/* scenery.c: new scenery beside a picture, composed of pieces of its own art (scenery.h).
 *
 * Nothing here is part of the game's state: it is made anew from the tables whenever it is asked for.
 */
#include <string.h>

#include "video/scenery.h"

enum { TILE = 8, JOIN = 12, MIRRORED = 10, NOTHING = 0xFF };

/* The side that is being composed. In front of its first column are the picture's last ones, for the first pieces to
   be joined to. */
static u8 canvas[SCENERY_HEIGHT_MOST][JOIN + SCENERY_WIDTH_MOST];
static SceneryArt canvas_art;
static ScenerySide canvas_side;
static int canvas_width, canvas_height;

/* The art that is put together here. */
static u8 room[SCENERY_HEIGHT_MOST * SCENERY_ART_WIDTH_MOST];
static u16 room_colours[256];
static SceneryArt room_art = { .dots = room, .colours = room_colours };

SceneryArt *scenery_art(int columns, int rows, const u16 *colours)
{
    room_art.width = columns * TILE;
    room_art.height = rows * TILE;
    room_art.rows_seen = room_art.height;
    room_art.palettes = 0xFFFF;
    memcpy(room_colours, colours, sizeof room_colours);
    memset(room, NOTHING, sizeof room);
    return &room_art;
}

void scenery_art_cell(int row, int column, Cell cell, const Tile *tile)
{
    for (int y = 0; y < TILE; y++) {
        for (int x = 0; x < TILE; x++) {
            u8 dot = tile->dots[cell.vflip ? TILE - 1 - y : y][cell.hflip ? TILE - 1 - x : x];

            room[(row * TILE + y) * room_art.width + column * TILE + x] = (u8)(cell.palette * 16 + dot);
        }
    }
}

static u8 *canvas_at(int out, int y)
{
    return &canvas[y][JOIN + out];
}

static u16 colour_of(u8 dot)
{
    return dot % 16 == 0 ? canvas_art.colours[0] : canvas_art.colours[dot];
}

static int dots_apart(u8 a, u8 b)
{
    u16 one = colour_of(a), other = colour_of(b);
    int apart = 0;

    if (a == b) {
        return 0;
    }
    for (unsigned part = 0; part < 15; part += 5) {
        int by = (one >> part & 31) - (other >> part & 31);

        apart += by * by;
    }
    return apart;
}

static int light_of(u8 dot)
{
    u16 colour = colour_of(dot);

    return (colour & 31) + (colour >> 5 & 31) + (colour >> 10 & 31);
}

static u8 art_dot(int x, int y)
{
    return x < 0 || y < 0 || x >= canvas_art.width || y >= canvas_art.height
        ? NOTHING : canvas_art.dots[y * canvas_art.width + x];
}

/* The art `out` columns past the edge. Before it, that is the picture itself, and past it the same as in a mirror. */
static u8 edge_dot(int out, int y)
{
    int in = out < 0 ? -1 - out : out;

    return y >= canvas_art.rows_seen ? NOTHING
                                     : art_dot(canvas_side == SCENERY_LEFT ? in : canvas_art.width - 1 - in, y);
}

static u8 piece_dot(const SceneryPiece *piece, int across, int down)
{
    bool leftward = (canvas_side == SCENERY_LEFT) != piece->turned;

    return art_dot(leftward ? piece->from_x - across : piece->from_x + across,
                   piece->upside_down ? piece->from_y + piece->high - 1 - down : piece->from_y + down);
}

/* The line along which a piece is cut into what is there: `many` places long, up to JOIN dots deep. cut[n] is the first
   dot that is the piece's own. The least sum of what the two differ by on both sides of the cut is found from one end
   to the other. */
static void find_cut(int many, const int apart[][JOIN], u8 cut[])
{
    static int sum[SCENERY_HEIGHT_MOST][JOIN];
    int best = 0;

    for (int n = 0; n < many; n++) {
        for (int deep = 0; deep < JOIN; deep++) {
            int before = 0;

            if (n > 0) {
                before = sum[n - 1][deep];
                if (deep > 0 && sum[n - 1][deep - 1] < before) {
                    before = sum[n - 1][deep - 1];
                }
                if (deep < JOIN - 1 && sum[n - 1][deep + 1] < before) {
                    before = sum[n - 1][deep + 1];
                }
            }
            sum[n][deep] = before + apart[n][deep] + (deep > 0 ? apart[n][deep - 1] : 0);
        }
    }
    for (int deep = 1; deep < JOIN; deep++) {
        if (sum[many - 1][deep] < sum[many - 1][best]) {
            best = deep;
        }
    }
    for (int n = many - 1; n >= 0; n--) {
        int next = best;

        cut[n] = (u8)best;
        if (n > 0) {
            for (int deep = best - 1; deep <= best + 1; deep++) {
                if (deep >= 0 && deep < JOIN && sum[n - 1][deep] < sum[n - 1][next]) {
                    next = deep;
                }
            }
        }
        best = next;
    }
}

/* How much a piece differs from what is there. The picture itself is not cut into: its last column only tells how well a
   cut right at the edge would do. Nor is a cut where nothing is there yet. Past the edge the picture is only mirrored,
   so the less of that stays, the better. */
static int joint_apart(const SceneryPiece *piece, int across, int down)
{
    enum { NEVER = 1 << 18, FOLDED = 2 };
    int out = piece->out + across, y = piece->top + down;
    u8 own = across < piece->wide && down < piece->high ? piece_dot(piece, across, down) : NOTHING, there;

    if (out < -1) {
        return NEVER;
    }
    if (out >= canvas_width || y < 0 || y >= canvas_height) {
        return 0;
    }
    there = *canvas_at(out, y);
    if (own == NOTHING) {
        return 0;
    }
    if (there == NOTHING) {
        return NEVER;
    }
    return dots_apart(there, own) + (piece->out < 0 && out > 0 ? out * FOLDED : 0);
}

/* The cut on one side of a piece: how many of its dots are not laid at each place along that side. */
static void cut_side(const SceneryPiece *piece, bool upright, bool from_the_far_end, u8 cut[])
{
    static int apart[SCENERY_HEIGHT_MOST][JOIN];
    int many = upright ? piece->high : piece->wide, last = (upright ? piece->wide : piece->high) - 1;

    for (int n = 0; n < many; n++) {
        for (int deep = 0; deep < JOIN; deep++) {
            int in = from_the_far_end ? last - deep : deep;

            apart[n][deep] = upright ? joint_apart(piece, in, n) : joint_apart(piece, n, in);
        }
    }
    find_cut(many, (const int (*)[JOIN])apart, cut);
}

static void lay_joined(const SceneryPiece *piece)
{
    u8 inner[SCENERY_HEIGHT_MOST], upper[SCENERY_HEIGHT_MOST], outer[SCENERY_HEIGHT_MOST] = { 0 },
       lower[SCENERY_HEIGHT_MOST] = { 0 };

    cut_side(piece, true, false, inner);
    cut_side(piece, false, false, upper);
    if (piece->kind == PIECE_SET) {
        cut_side(piece, true, true, outer);
        cut_side(piece, false, true, lower);
    }
    for (int down = 0; down < piece->high; down++) {
        int y = piece->top + down;

        for (int across = 0; across < piece->wide; across++) {
            int out = piece->out + across;
            u8 own, *there;

            if (out < 0 || out >= canvas_width || y < 0 || y >= canvas_height) {
                continue;
            }
            there = canvas_at(out, y);
            own = piece_dot(piece, across, down);
            if (own != NOTHING && (*there == NOTHING || piece->kind == PIECE_PLACED
                                   || (across >= inner[down] && down >= upper[across]
                                       && across < piece->wide - outer[down]
                                       && down < piece->high - lower[across]))) {
                *there = own;
            }
        }
    }
}

static void lay_plain(const SceneryPiece *piece)
{
    u8 plain = piece_dot(piece, 0, 0);

    for (int y = piece->top; y < piece->top + piece->high; y++) {
        for (int out = piece->out; out < piece->out + piece->wide; out++) {
            if (out >= 0 && out < canvas_width && y >= 0 && y < canvas_height) {
                *canvas_at(out, y) = plain;
            }
        }
    }
}

static void lay_lighter(const SceneryPiece *piece)
{
    for (int down = 0; down < piece->high; down++) {
        for (int across = 0; across < piece->wide; across++) {
            int out = piece->out + across, y = piece->top + down;
            u8 own = piece_dot(piece, across, down), *there;

            if (out < 0 || out >= canvas_width || y < 0 || y >= canvas_height || own == NOTHING) {
                continue;
            }
            there = canvas_at(out, y);
            if (*there == NOTHING || light_of(own) > light_of(*there)) {
                *there = own;
            }
        }
    }
}

static void lay_over(const SceneryPiece *piece)
{
    u16 plain = colour_of(piece_dot(piece, 0, 0));

    for (int down = 0; down < piece->high; down++) {
        for (int across = 0; across < piece->wide; across++) {
            int out = piece->out + across, y = piece->top + down;
            u8 own = piece_dot(piece, across, down);

            if (out >= 0 && out < canvas_width && y >= 0 && y < canvas_height && own != NOTHING
                && colour_of(own) != plain) {
                *canvas_at(out, y) = own;
            }
        }
    }
}

void scenery_compose(const SceneryArt *art, ScenerySide side, const SceneryPiece *pieces, u32 count, int columns,
                     int rows)
{
    canvas_art = *art;
    canvas_side = side;
    canvas_width = columns * TILE;
    canvas_height = rows * TILE;
    for (int y = 0; y < canvas_height; y++) {
        for (int out = -JOIN; out < canvas_width; out++) {
            *canvas_at(out, y) = out < MIRRORED ? edge_dot(out, y) : NOTHING;
        }
    }
    scenery_compose_more(pieces, count, 0);
}

void scenery_compose_more(const SceneryPiece *pieces, u32 count, int down)
{
    for (u32 n = 0; n < count; n++) {
        SceneryPiece piece = pieces[n];

        piece.top = (s16)(piece.top + down);
        piece.from_y = (s16)(piece.from_y + down);
        switch (piece.kind) {
        case PIECE_JOINED:
        case PIECE_SET:
        case PIECE_PLACED:
            lay_joined(&piece);
            break;
        case PIECE_OVER:
            lay_over(&piece);
            break;
        case PIECE_PLAIN:
            lay_plain(&piece);
            break;
        case PIECE_LIGHTER:
            lay_lighter(&piece);
            break;
        }
    }
}

/* A dot in a palette that is not its own: the colour there that comes nearest. */
static u8 dot_in(u8 dot, unsigned palette)
{
    unsigned best = 1;

    if (dot == NOTHING || dot % 16 == 0) {
        return 0;
    }
    if (dot / 16u == palette) {
        return dot % 16;
    }
    for (unsigned n = 2; n < 16; n++) {
        if (dots_apart(dot, (u8)(palette * 16 + n)) < dots_apart(dot, (u8)(palette * 16 + best))) {
            best = n;
        }
    }
    return (u8)best;
}

/* A tile whose own palette cannot be had gets the one in which it changes least. */
static unsigned nearest_palette(int row, int past)
{
    unsigned nearest = 0;
    int least = INT32_MAX;

    for (unsigned palette = 0; palette < 16; palette++) {
        int apart = 0;

        for (int n = 0; n < TILE * TILE && canvas_art.palettes >> palette & 1; n++) {
            u8 dot = *canvas_at(past * TILE + n % TILE, row * TILE + n / TILE);

            apart += dots_apart(dot, (u8)(palette * 16 + dot_in(dot, palette)));
        }
        if ((canvas_art.palettes >> palette & 1) && apart < least) {
            least = apart;
            nearest = palette;
        }
    }
    return nearest;
}

u8 scenery_tile(int row, int past, Tile *tile)
{
    unsigned many[16] = { 0 }, palette = 0;

    for (int n = 0; n < TILE * TILE; n++) {
        u8 dot = *canvas_at(past * TILE + n % TILE, row * TILE + n / TILE);

        many[dot / 16] += dot != NOTHING && dot % 16 != 0;
    }
    for (unsigned n = 1; n < COUNT(many); n++) {
        palette = many[n] > many[palette] ? n : palette;
    }
    if (!(canvas_art.palettes >> palette & 1)) {
        palette = nearest_palette(row, past);
    }
    for (int n = 0; n < TILE * TILE; n++) {
        int across = n % TILE, on_screen = canvas_side == SCENERY_LEFT ? TILE - 1 - across : across;

        tile->dots[n / TILE][on_screen] = dot_in(*canvas_at(past * TILE + across, row * TILE + n / TILE), palette);
    }
    return (u8)palette;
}
