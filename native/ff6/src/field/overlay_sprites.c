/*
 * overlay_sprites.c: pieces of the map that are drawn over the leader, such as
 * what stands in front of him. Each kind of map tile can name one of the map's 16
 * overlay pictures; up to four are shown on the tiles the leader touches.
 */
#include "field/field_map.h"

enum { OVERLAYS = 4, OVERLAY_FRONT = 56, OVERLAY_BEHIND = 104 };    /* their first places in field_sprites */

typedef struct Overlay {
    u8 across, down;                    /* on the screen when it was chosen, before the scroll inside a tile */
    OverlayTile cover;
    bool behind;                        /* the characters; else in front of them */
} Overlay;
static Overlay overlays[OVERLAYS];      /* $0763 */

/* What an overlay sprite shows. */
typedef struct Choice { OverlayTile cover; bool behind; } Choice;
static const Choice NO_COVER = { { OVERLAY_NONE, false, false }, false };

/*
 * @routine C0:C723 MapLoadOverlay
 * @routine C0:C72A MapCopyOverlayPictures
 * @routine C0:C880 MapUnpackOverlay
 * WHAT IT DOES: Puts the map's 16 overlay pictures, 16 by 16 dots each, into the sprites' tiles. Which tiles have one
 * is read where it stands.
 * HOW: Eight pictures to two rows of sixteen tiles.
 */
void MapLoadOverlay(void)
{
    enum { PICTURES_IN_ROW = 8, TILES_IN_ROW = 16 };
    const MapOverlay *overlay = &map_overlays[map_properties.overlay];

    for (unsigned n = 0; n < OVERLAY_PICTURES; n++) {
        const Tile *picture = overlay_pictures[overlay->pictures[n]];
        unsigned first = SPRITE_TILES_OVERLAY + n / PICTURES_IN_ROW * 2 * TILES_IN_ROW + n % PICTURES_IN_ROW * 2;

        tiles_write(&field_sprite_tiles, first, &picture[0], 2);
        tiles_write(&field_sprite_tiles, first + TILES_IN_ROW, &picture[2], 2);
    }
}

static OverlayTile cover_of(u8 kind)
{
    return map_overlays[map_properties.overlay].tiles[kind];
}

static Choice choose_cover(u8 kind, bool behind)
{
    Choice choice = { cover_of(kind), behind };

    return choice.cover.tile == OVERLAY_NONE ? NO_COVER : choice;
}

/* Whether a tile covers the head of somebody who stands on the tile under it, by the floors of both. */
static bool tile_above_covers(u8 level, u8 above)
{
    if (level == FLOOR_LOWER) {
        return (above & FLOOR_BITS) != FLOOR_UPPER;
    }
    if (level == FLOOR_EITHER) {
        return above == FLOOR_WALL || (above & FLOOR_LOWER) != 0;
    }
    return above == FLOOR_WALL || (above & FLOOR_BITS) == FLOOR_UPPER;
}

/* The leader's tile. A bridge covers nobody who is on it and lies behind somebody under it. */
static Choice cover_own_tile(void)
{
    u8 kind = tiles_round_leader[ROUND_LEADER];

    if ((leader_tile_floors & FLOOR_BRIDGE) == 0) {
        return choose_cover(kind, false);
    }
    return party_level == FLOOR_UPPER ? NO_COVER : choose_cover(kind, true);
}

/* The tile above it. */
static Choice cover_tile_above(void)
{
    u8 kind = tiles_round_leader[ROUND_ABOVE];

    if ((leader_tile_floors & FLOOR_BRIDGE) != 0) {
        return party_level == FLOOR_UPPER ? NO_COVER : choose_cover(kind, true);
    }
    if (tile_above_covers(leader_tile_floors & FLOOR_EITHER, tile_above_leader_floors)) {
        return choose_cover(kind, false);
    }
    return NO_COVER;
}

/* A tile the leader comes to. */
static Choice cover_tile_ahead(u8 kind)
{
    bool on_top;

    if ((tile_floors[kind] & FLOOR_BRIDGE) == 0) {
        return choose_cover(kind, false);
    }
    if ((leader_tile_floors & FLOOR_BRIDGE) != 0) {
        on_top = party_level == FLOOR_UPPER;
    } else {
        on_top = (leader_tile_floors & FLOOR_EITHER) == FLOOR_UPPER;
    }
    return on_top ? NO_COVER : choose_cover(kind, true);
}

/* The tile above that one, whose floors are `below`. */
static Choice cover_above_ahead(u8 kind, u8 below)
{
    if ((below & FLOOR_BRIDGE) != 0) {
        u8 level = leader_tile_floors & FLOOR_BITS;

        if (level == FLOOR_UPPER || (level != FLOOR_LOWER && party_level == FLOOR_UPPER)) {
            return NO_COVER;
        }
        return choose_cover(kind, true);
    }
    return tile_above_covers(below & FLOOR_EITHER, tile_floors[kind]) ? choose_cover(kind, false) : NO_COVER;
}

static void put_overlay(unsigned n, u8 across, u8 down, Choice choice)
{
    overlays[n] = (Overlay){ across, down, choice.cover, choice.behind };
}

/* The leader on stairs, standing or going slantwise: three pieces, and the fourth is not used. A bridge that he is on
   covers nothing of him. */
static void put_stair_overlays(Direction direction, u8 across, u8 down)
{
    enum { PIECES = 3 };
    unsigned way = direction == DIRECTION_NONE ? 0 : (unsigned)direction - DIRECTION_LEFT;

    for (unsigned n = 0; n < PIECES; n++) {
        const OverlayPiece *piece = &overlay_stair_pieces[way][n];
        u8 kind = tiles_round_leader[piece->tile];
        bool walked_over = (tile_floors[kind] & FLOOR_BRIDGE) != 0 && party_level == FLOOR_UPPER;

        put_overlay(n, (u8)(across + piece->across), (u8)(down + piece->down),
                    walked_over ? NO_COVER : choose_cover(kind, false));
    }
    overlays[PIECES] = (Overlay){ 0 };
}

/* Whether he takes one of the four slanting steps. The longer ones, two tiles one way for one the other, are only for
   scripts. */
static bool goes_slantwise(const Object *object)
{
    return object->direction > DIRECTION_LEFT && object->direction <= DIRECTION_UP_LEFT;
}

/*
 * @routine C0:C8A5 MapPlaceOverlaySprites
 * WHAT IT DOES: Chooses the four overlay sprites for the tiles the leader touches.
 * HOW: Only while the leader is moved by the player. On stairs, going slantwise, there are three of their own; standing
 * still too, unless the stairs are a bridge. Otherwise the four are: his own tile, the one above it, and two more that
 * depend on which of the four straight ways he goes.
 */
void MapPlaceOverlaySprites(void)
{
    const Object *leader = leader_object();
    u8 across = (u8)(object_dots_x(leader) - map_scroll_x(LAYER_1) + 8);
    u8 down = (u8)(object_dots_y(leader) - map_scroll_y(LAYER_1) - 1);

    if (leader->movement.mover != MOVED_BY_PLAYER) {
        return;
    }
    if ((leader_tile_floors & FLOOR_SLOPE) != 0
        && (goes_slantwise(leader)
            || (leader->direction == DIRECTION_NONE && (leader_tile_floors & FLOOR_BRIDGE) == 0))) {
        put_stair_overlays(leader->direction, across, down);
        return;
    }

    if (scroll_speed[LAYER_1].x < 0) {
        across = (u8)(across + 16);
    }
    if (scroll_speed[LAYER_1].y < 0) {
        down = (u8)(down + 16);
    }
    put_overlay(0, across, down, cover_own_tile());
    put_overlay(1, across, (u8)(down - 16), cover_tile_above());
    if (leader->direction == DIRECTION_NONE || leader->direction > DIRECTION_LEFT) {
        put_overlay(2, across, down, NO_COVER);
        put_overlay(3, across, down, NO_COVER);
        return;
    }

    const OverlayPiece *pieces = overlay_move_pieces[leader->direction];
    u8 ahead = tiles_round_leader[pieces[0].tile];
    u8 above = tiles_round_leader[pieces[1].tile];

    put_overlay(2, (u8)(across + pieces[0].across), (u8)(down + pieces[0].down), cover_tile_ahead(ahead));
    put_overlay(3, (u8)(across + pieces[1].across), (u8)(down + pieces[1].down),
                cover_above_ahead(above, tile_floors[ahead]));
}

/* How far the screen has scrolled into a tile: 0 to 15, or 1 to 16 while it moves right or down by a dot or more. */
static u8 scroll_in_tile(s16 speed, s16 scroll)
{
    enum { DOT_A_FRAME = 0x100 };

    if (speed >= DOT_A_FRAME) {
        return (u8)(((scroll - 1) & 15) + 1);
    }
    return (u8)(scroll & 15);
}

/*
 * @routine C0:CC95 MapDrawOverlaySprites
 * WHAT IT DOES: Puts the four overlay sprites among the field's sprites, moved along with the scroll since they were
 * chosen.
 * HOW: Each has a place in front of the characters and one behind; the one that is not used is taken off the screen.
 * One that shows nothing is left out, and its two places stay as they are.
 */
void MapDrawOverlaySprites(void)
{
    enum { ROWS = 256, LAST_ROW_BELOW = 0xEF };     /* a row further on stands for one above the screen */
    u8 scrolled_x = scroll_in_tile(scroll_speed[LAYER_1].x, map_scroll_x(LAYER_1));
    u8 scrolled_y = scroll_in_tile(scroll_speed[LAYER_1].y, map_scroll_y(LAYER_1));

    for (unsigned n = 0; n < OVERLAYS; n++) {
        const Overlay *overlay = &overlays[n];
        u8 row = (u8)(overlay->down - scrolled_y - shake_objects);

        if (overlay->cover.tile == OVERLAY_NONE) {
            continue;
        }
        field_sprites[(overlay->behind ? OVERLAY_BEHIND : OVERLAY_FRONT) + n] = (Sprite){
            .x = (s16)((u8)(overlay->across - scrolled_x) + field_slide),
            .y = (s16)((row > LAST_ROW_BELOW ? row - ROWS : row) + field_slide_down),
            .tile = overlay->cover.tile,
            .hflip = overlay->cover.hflip,
            .vflip = overlay->cover.vflip,
            .shown = true
        };
        field_sprites[(overlay->behind ? OVERLAY_FRONT : OVERLAY_BEHIND) + n].shown = false;
    }
}

/*
 * @routine C0:CD2C MapHideOverlaySprites
 * WHAT IT DOES: Switches the four overlay sprites off until they are next chosen.
 */
void MapHideOverlaySprites(void)
{
    for (unsigned n = 0; n < OVERLAYS; n++) {
        overlays[n].cover.tile = OVERLAY_NONE;
    }
}
