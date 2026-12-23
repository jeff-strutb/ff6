/* The small map in the lower right corner of the picture: 16 large sprites and the marks on it. On foot the touch
   controls have their buttons in that corner, and it is in the upper one. */
#include "input/touch.h"
#include "video/view.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { FROM_RIGHT = 0x4F, TOP = 0x9C, SIDE = 4, PIECES = SIDE * SIDE, PIECE_DOTS = 16 };
enum { COLOURS = 5, FIRST_TILE = 0x100 };

static int left_side(void)
{
    return picture_last_column() - FROM_RIGHT;
}

/* A picture held upright has room for the buttons below the game's own screen. */
static int top_side(void)
{
    enum { TOP_ABOVE_BUTTONS = 12, ROWS_FOR_BUTTONS = 100 };

    return touch_shows() && world_view_mode == VIEW_ON_FOOT && view.margin_rows < ROWS_FOR_BUTTONS ? TOP_ABOVE_BUTTONS
        : TOP;
}

static void put_piece(unsigned piece)
{
    world_sprites[WORLD_SPRITE_SMALL_MAP + piece].x = (s16)(left_side() + (int)(piece % SIDE) * PIECE_DOTS);
    world_sprites[WORLD_SPRITE_SMALL_MAP + piece].y = (s16)(top_side() + (int)(piece / SIDE) * PIECE_DOTS);
}

/* Where it is, for a touch on it. */
TouchMap world_small_map_place(void)
{
    return (TouchMap){
        .shown = !(map_change.world_flags & WORLD_SMALL_MAP_HIDDEN),
        .x = (s16)left_side(), .y = (s16)top_side(), .side = SIDE * PIECE_DOTS
    };
}

/*
 * @routine EE:412D WorldSmallMapShow
 * WHAT IT DOES: Puts up the small map, four by four large sprites.
 * HOW: Eight large sprites lie side by side in the tiles, two rows of the map to a row of them.
 */
void WorldSmallMapShow(void)
{
    enum { PIECES_A_TILE_ROW = 8, TILES_ACROSS = 2, TWO_TILE_ROWS = 0x20 };

    for (unsigned i = 0; i < PIECES; i++) {
        Sprite *piece = &world_sprites[WORLD_SPRITE_SMALL_MAP + i];

        put_piece(i);
        piece->tile = (u16)(FIRST_TILE + i % PIECES_A_TILE_ROW * TILES_ACROSS + i / PIECES_A_TILE_ROW * TWO_TILE_ROWS);
        piece->palette = COLOURS;
        piece->priority = 0;
        piece->hflip = false;
        piece->vflip = false;
        piece->shown = true;
    }
}

/*
 * @routine EE:418F WorldSmallMapHide
 * WHAT IT DOES: Takes the small map off the screen.
 */
void WorldSmallMapHide(void)
{
    for (unsigned i = 0; i < PIECES; i++) {
        world_sprites[WORLD_SPRITE_SMALL_MAP + i].shown = false;
    }
}

static void put_mark(unsigned mark, int x, int y, u16 tile)
{
    Sprite *sprite = &world_sprites[WORLD_SPRITE_MARKS + mark];

    sprite->x = (s16)x;
    sprite->y = (s16)y;
    sprite->tile = tile;
    sprite->palette = COLOURS;
    sprite->priority = 1;
    sprite->hflip = false;
    sprite->vflip = false;
    sprite->shown = true;
}

/*
 * @routine EE:41B5 WorldSmallMapMarks
 * WHAT IT DOES: Puts the mark of the party's place on the small map, and by it the dot that shows which way the view
 * looks.
 * HOW: A dot of the small map is 64 dots of the world. The second dot stands off by up to three dots each way. On
 * foot the view does not turn, and there is no second dot.
 */
void WorldSmallMapMarks(void)
{
    enum { WORLD_DOTS_A_DOT = 64, PLACE_TILE = 0x180, WAY_TILE = 0x182, STEPS_OFF = 64 };
    int x = left_side() - 1 + world_place_dot_x() / WORLD_DOTS_A_DOT;
    int y = top_side() - 1 + world_place_dot_y() / WORLD_DOTS_A_DOT;
    WorldWay way;

    for (unsigned i = 0; i < PIECES; i++) {     /* the window may have changed, or the controls */
        put_piece(i);
    }
    put_mark(0, x, y, PLACE_TILE);
    if (world_view_mode == VIEW_ON_FOOT) {
        return;
    }

    way = world_way(world_heading());
    x += 1 + (way.left ? -(way.across / STEPS_OFF) : way.across / STEPS_OFF);
    y += 1 + (way.up ? -(way.down / STEPS_OFF) : way.down / STEPS_OFF);
    put_mark(1, x, y, WAY_TILE);
}

/*
 * @routine EE:426C WorldSmallMapMarksHide
 * WHAT IT DOES: Takes the two marks of the small map off the screen.
 */
void WorldSmallMapMarksHide(void)
{
    world_sprites[WORLD_SPRITE_MARKS].shown = false;
    world_sprites[WORLD_SPRITE_MARKS + 1].shown = false;
}
