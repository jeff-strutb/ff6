/* The ride through the tunnel: loading it, and drawing a turn of it. */
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/* The turned layer, a cell for each dot of the picture, whose dot 0, 0 is in the cell TUNNEL_LEFT, TUNNEL_TOP. The
   original drew 80 by 78 dots; here the tunnel is drawn as far as its walls reach, for a picture of any shape. */
static TileMap tunnel_map = MAP(TUNNEL_CELLS, TUNNEL_CELLS);

/*
 * @routine EE:8C48 WorldTunnelRideSetUp
 * WHAT IT DOES: The ride through the tunnel from its start to its end: loads it and runs it, and does so again after
 * each battle on the way.
 * HOW: The turned layer gets 256 tiles of one colour each, so that a cell of its map is a dot of the picture. The two
 * halves of the rows ahead are filled from the next two steps of the course, first the half the party is in; after a
 * battle the course goes one step back for it.
 */
Flow WorldTunnelRideSetUp(void)
{
    enum { LOADS, RIDES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        if (step->at == LOADS) {
            bool goes_on = (map_change.world_flags & WORLD_BATTLE) != 0;
            unsigned half;

            WorldScreenOff();
            WorldClearRegisters(goes_on);
            if (goes_on) {
                trench.step--;
            }
            SoundRequest(SOUND_SONG, tunnel_song[0], SOUND_FULL, 0);
            WorldLoadColours(tunnel_colours);
            WorldMakeSolidTiles();
            picture.mode7.map = &tunnel_map;
            half = trench.row / TRENCH_HALF * TRENCH_HALF;
            WorldTrenchLoadStep(half);
            WorldTrenchLoadStep(TRENCH_HALF - half);
            step->at = RIDES;
        }
        if (WorldStartTunnelRide() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (world_next != WORLD_NEXT_AGAIN) {
            return flow_done();
        }
        step->at = LOADS;
    }
}

/* The sizes the rows are drawn in, the farthest first: numbers in the list of sizes, and dots square. */
typedef struct DotSize { u8 number, dots; } DotSize;
static const DotSize row_sizes[TRENCH_ROWS_DRAWN] = {
    { 10, 4 }, { 10, 4 }, { 10, 4 }, { 10, 4 }, { 10, 4 }, { 10, 4 }, { 9, 5 }, { 9, 5 }, { 9, 5 }, { 9, 5 }, { 8, 6 },
    { 8, 6 }, { 7, 7 }, { 7, 7 }, { 6, 8 }, { 6, 8 }, { 5, 9 }, { 4, 10 }, { 3, 11 }, { 2, 12 }, { 1, 14 }, { 0, 16 }
};

/* Puts a picture into the layer, its lowest row at the dot's own row. What is under its see-through dots stays, and
   what is outside the layer is cut off. */
static void draw_dot(TunnelPlace dot, DotSize size)
{
    const u8 *from = block(&tunnel_pictures, dot.picture * (u32)TUNNEL_SIZES + size.number).at;
    int left = TUNNEL_LEFT + dot.x - (size.dots - 1) / 2;

    for (int up = 0; up < size.dots; up++) {
        int y = TUNNEL_TOP + dot.y - up;

        for (int across = 0; across < size.dots; across++) {
            u8 colour = *from++;
            int x = left + across;

            if (colour != 0 && x >= 0 && x < TUNNEL_CELLS && y >= 0 && y < TUNNEL_CELLS) {
                map_at(&tunnel_map, (u32)x, (u32)y)->tile = colour;
            }
        }
    }
}

static void draw_beside(TunnelPlace piece, unsigned row)
{
    draw_dot(piece, row_sizes[row]);
}

/*
 * @routine EE:9F14 WorldTunnelDraw
 * WHAT IT DOES: Draws a turn of the ride through the tunnel: clears the picture and puts all the pieces of the tunnel
 * in it, from the far end to the near one, so that near pieces cover far ones.
 */
void WorldTunnelDraw(void)
{
    map_fill(&tunnel_map, 0, 0, TUNNEL_CELLS, TUNNEL_CELLS, (Cell){ 0 });
    for (unsigned row = 0; row < TRENCH_ROWS_DRAWN; row++) {
        trench_walls_beside(row, draw_beside);
        for (unsigned n = 0; n < TRENCH_ROW_DOTS; n++) {
            TunnelPlace dot = trench.dots[row][n];

            if (dot.x != 0 || dot.y != 0) {
                draw_dot(dot, row_sizes[row]);
            }
        }
    }
}
