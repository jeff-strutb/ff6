/*
 * world.h: the world map, as the other areas see it, and what its three parts
 * share: walking on it and entering and leaving it (world_ground.h), flying and
 * riding over it (world_flight.h), its scripts, scenes and the ride through the
 * trench (world_rides.h).
 *
 * The map is a turned layer that lies flat to the horizon; above the horizon a
 * layer of its own is the sky. This is what the parts show it with:
 *
 *     the record's video memory      here                 owner
 *     $0000 to $3FFF, high bytes     world_ground_tiles   world_ground   the ground's 256 tiles
 *     $0000 to $3FFF, low bytes      world_ground_map     world_ground   the turned layer, 128 by 128 cells
 *     $4000 to $43FF                 nothing              -              layer 1 above the horizon is always empty
 *     $4400 to $4BFF                 world_sky_map        world_ground   layer 2: the sky, 64 by 32 cells
 *     $5000 to $5FFF                 world_sky_tiles      world_ground   the sky's 256 tiles
 *     $6000 to $7FFF                 world_sprite_tiles   world_ground   all 512 tiles of the sprites
 *
 * In the ride through the trench the same turned layer is the picture itself: tile n is a square of colour n, and a
 * cell is a dot (WorldMakeSolidTiles).
 *
 * Colours are written straight into picture.colours, and the sky is set at the start of a frame. The sprites
 * (world_sprites, world_flight), the ground's matrix (world_matrix), the place and the brightness are worked out in one
 * frame and shown together by the frame work at the start of the next (WorldVehicleVblank and the like).
 */
#ifndef FF6_WORLD_H
#define FF6_WORLD_H

#include "input/touch_game.h"
#include "system/flow.h"
#include "system/types.h"

/* ---- what other areas call ---- */

/* The world map from the party's arrival on it to its leaving: game.map, game.world_place, game.return_facing and
   map_change say where and how, and where to go on when it is over. */
Flow WorldDoorRun(void);
/* The two scenes an event can ask for: the ride through the trench, and the flight seen from afar. */
Flow WorldDoorTunnelRide(void);
Flow WorldDoorFarFlight(void);
TouchGame WorldTouchGame(void);         /* what can be done on foot now, for the touch controls */
TouchGame RideTouchGame(void);          /* and with the airship or a chocobo */

/* A line of the turned layer: its matrix, 8.8. */
typedef struct WorldGroundLine { s16 a, b, c, d; } WorldGroundLine;

/* How flat ground is seen: what a line's scale is worked out from. */
typedef struct WorldGroundView {
    u16 lines;                          /* of the screen that the ground takes, from the bottom */
    u16 scale;                          /* what is divided by a line's distance to give its scale */
    u16 distance_first, distance_last;  /* of the first and the last line of ground, in 256ths */
    u16 lines_over;                     /* more of them above the first, which a leaning horizon reaches past the
                                           screen's side in a wide picture */
} WorldGroundView;

/* The matrix of each row of the picture for ground that is not turned, `lines` pointing at that of line 0 and having
   all from LINES_FIRST to LINES_LAST; those above the horizon stay as they are. */
void WorldDoorGroundStraight(const WorldGroundView *view, WorldGroundLine *lines);

/* ---- what the numbers mean ---- */

/* game.map: the first maps are the worlds, those from FIRST_FIELD_MAP on the field's. */
enum { WORLD_OF_BALANCE, WORLD_OF_RUIN, WORLD_SEA_FLOOR, FIRST_FIELD_MAP };

/* map_change.how when a world map opens: its two low bits; 3 is the airship too. */
enum { TRAVEL_ON_FOOT, TRAVEL_AIRSHIP, TRAVEL_CHOCOBO, TRAVEL_BITS = 3 };

/* map_change.world_flags */
enum {
    WORLD_SMALL_MAP_HIDDEN = 0x01,
    WORLD_BATTLE = 0x02,                /* a battle is asked for, or just over: the map goes on where it was */
    WORLD_MAP_KEPT = 0x04,              /* the map in memory is still the right one */
    WORLD_TILES_KEPT = 0x08,            /* and its tiles */
    WORLD_CHANGE_SHOWN = 0x10,          /* the change from one way of travelling to the other is played */
    WORLD_EVENT_AFTER_BATTLE = 0x20,
    WORLD_VIEW_ANEW = 0x40,             /* after a battle: heading, height and view are set as on arrival */
    WORLD_TRENCH_SWAYS = 0x80
};

/* Ways to face on the map. */
typedef enum { WORLD_UP, WORLD_RIGHT, WORLD_DOWN, WORLD_LEFT } WorldFacing;

/* What the ground does under a tile of the map: the bits of its word in the two worlds' tables. The three bits from
   GROUND_KIND_SHIFT on are the kind of battle ground (map_change.ground_kind). */
enum {
    GROUND_BARS_CHOCOBO = 0x0001,
    GROUND_BARS_LANDING = 0x0002,
    GROUND_SHADOW_LOWER = 0x000C,       /* how the airship's shadow wavers over it, two bits */
    GROUND_SHADOW_SHIFT = 2,
    GROUND_BARS_WALKING = 0x0010,
    GROUND_HIDES = 0x0020,              /* overgrown: it hides the lower half of who stands in it */
    GROUND_BATTLES = 0x0040,
    GROUND_KIND_SHIFT = 8,
    GROUND_KIND = 0x0007,               /* after the shift */
    GROUND_MARKED = 0x2000,             /* sets an event flag when the airship lands on it */
    GROUND_SCRIPT_SECOND = 0x4000,      /* the two places of the World of Ruin where landing starts a script */
    GROUND_SCRIPT_FIRST = 0x8000
};

/* ---- what the parts of the area owe each other ---- */

/* How the party travels and the world is seen. */
typedef enum { VIEW_NONE, VIEW_AIRSHIP, VIEW_CHOCOBO, VIEW_ON_FOOT, VIEW_SEA_FLOOR } WorldViewMode;

/* Each part's own variables as at the start of a visit: nothing moves, no script, no pictures. WorldClearRegisters
   calls both unless the party only comes back from a battle. */
void WorldFlightVariablesClear(void);   /* world_flight */
void WorldRidesVariablesClear(void);    /* world_rides */
/* The pictures in the list and what the scenes keep of them, which start anew after a battle too. */
void WorldPicturesForget(void);         /* world_flight */

/* What comes when a loop of the world map (WorldRideLoop, WorldWalkLoop, WorldTunnelRideLoop) has ended. The loop says
   it and ends; it never starts the next one itself, so that no battle and no landing makes the chain of calls longer.
   WorldEnter goes on by it. */
typedef enum {
    WORLD_NEXT_LEAVE,                   /* the party has left the world map */
    WORLD_NEXT_AGAIN,                   /* all is loaded again by game.map and map_change.how (WorldEnterAgain) */
    WORLD_NEXT_AIRSHIP                  /* the party has gone on board (WorldLoadAirship) */
} WorldNext;
extern WorldNext world_next;            /* world_ground */

#endif
