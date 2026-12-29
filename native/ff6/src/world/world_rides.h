/*
 * world_rides.h: the world map's scripts, on foot and for a vehicle, the scenes
 * with light that they play, the sea floor, and the ride through the Serpent
 * Trench.
 *
 * What the record keeps in this part and the game does not:
 *  - The colours are picture.colours: 0 to 127 the ground's, 128 up the sprites'. There is no copy of them.
 *  - The shade added line by line is picture_lines(NSHVC_LINE_FIXED), written by whoever wants it. The windows' edges
 *    line by line are written by the scenes here. Neither has a switch of its own.
 *  - The sea moves in the ground's own tiles. There is no copy of its square.
 *  - A frame passes with flow_wait. Nothing counts frames for others to see.
 *  - World scripts are in the event script, and a place in one is an offset from the event script's start.
 */
#ifndef FF6_WORLD_RIDES_H
#define FF6_WORLD_RIDES_H

#include "data/world_rides_tables.h"
#include "input/pads.h"
#include "system/flow.h"
#include "system/game.h"
#include "system/types.h"
#include "video/picture.h"
#include "world/world.h"

/* ---- state other parts share ---- */

/* The view's place on the world map, whole, in 256ths of a dot ($33 to $35, $37 to $39). A square is 16 dots; the large
   maps go round after WORLD_ROUND. */
enum { WORLD_DOT = 0x100, WORLD_SQUARE = 0x1000, WORLD_ROUND = 0x100000 };
extern u32 world_place_x, world_place_y;

extern u8 world_brightness_wanted;      /* $22: brightness the screen goes toward, 0 to 15 */
extern Buttons world_pad_before;        /* $31: what was held in the frame before */
extern u16 world_ground_heading;        /* $75: degrees the ground moves by, while it has a heading of its own */

extern s16 world_party_speed_x, world_party_speed_y;    /* $E3, $E5: in 256ths of a square a frame */
extern u8 world_walk_speed;             /* $F3: the same, the speed chosen for the next steps */
extern u8 world_party_facing;           /* $F6: a WorldFacing */

extern bool world_walk_drawn;           /* $E9 bit 2: the walking view has been drawn, so the airship can be boarded */
extern bool world_beam_to_left;         /* $E9 bit 3: which of its two sweeps the beam scene plays */
extern bool world_found_on_tile;        /* $E9 bit 4: an entrance or event was found, so the menu does not open */

extern u32 world_script;                /* $EA with $ED: the script's next command, an offset in the event script */
/* $EF: steps or rounds the script's command still goes on. The castle's two commands count their frames in it. Every
   command that uses it sets it when it begins, whatever the one before has left there. */
extern u8 world_script_count;

/* What is opened when the world map is left; the number of the map is world_ground's. */
extern MapPlace world_next_map_place;   /* $1C */
extern u8 world_next_map_how;           /* $F1: as map_change.how */

/* ---- routines other parts call ---- */

/* One frame of a script for a vehicle. *pressed, written when it is done: the buttons the script presses in this
   frame, 0 for none. */
Flow WorldRideScriptStep(Buttons *pressed);
/* One frame of a script on foot, when the party stands on a square. */
void WorldWalkScriptFrame(void);

void WorldFetchSea(void);               /* the sea starts anew, after the ground's tiles are loaded */
void WorldMoveSea(void);                /* a frame of it */

/* Loads the sea floor, anew or after a battle. The caller goes on into the ride (WorldStartRide). */
void WorldSeaFloorSetUp(void);
/* The flight seen from afar, from loading it to its end. */
Flow WorldSceneSecondSetUp(void);
/* The ride through the Serpent Trench from beginning to end, with its battles: loads it, runs WorldStartTunnelRide, and
   does so again while that ends with WORLD_NEXT_AGAIN. */
Flow WorldTunnelRideSetUp(void);
/* The ride itself, up to its end or a battle's; WorldStartTunnelRide calls it. It ends with world_next set. */
Flow WorldTunnelRideLoop(void);
void WorldPictureVblank(void);          /* the ride's frame work, which WorldStartTunnelRide sets */

/* ---- between this part's own files ---- */

/* The script's next operand, which is passed over. */
u8 WorldScriptTakeByte(void);
u16 WorldScriptTakeWord(void);

/* Commands that both kinds of script have, by whichever numbers. `command` is the number, where it says something. */
void WorldScriptJumpIfAny(u8 command);
void WorldScriptJumpIfAll(u8 command);
void WorldScriptSetFlag(void);
void WorldScriptClearFlag(void);
void WorldScriptMoveAirship(void);
bool WorldScriptTakeMap(bool dark);     /* true when the party is to come back to where it is now */
void WorldScriptFadeIn(void);
void WorldScriptFadeOut(void);
void WorldScriptHideSmallMap(void);
void WorldScriptShowSmallMap(void);
void WorldScriptPause(void);

/* Commands of a script for a vehicle. Which of them let the script rest for the frame is in ride_script_run.c. */
Buttons WorldRideScriptMoveVehicle(u8 command);     /* gives the buttons pressed */
void WorldRideScriptBattle(void);
void WorldRideScriptLoadMap(bool dark);
void WorldRideScriptHold(void);
void WorldRideScriptSetHeading(void);
void WorldRideScriptSetGroundHeading(void);
void WorldRideScriptSetTilt(void);
void WorldRideScriptSetHorizon(void);
void WorldRideScriptSetAltitude(void);
void WorldRideScriptSetSpeed(void);
void WorldRideScriptSetPair(void);
void WorldRideScriptShowVehicle(void);
void WorldRideScriptHideVehicle(void);
void WorldRideScriptArrowsShow(void);
void WorldRideScriptArrowsFix(void);
void WorldRideScriptArrowsHide(void);
Flow WorldRideScriptBeam(bool to_left);
Flow WorldRideScriptLoadSprites(void);
Flow WorldRideScriptShakenFlight(void);
void WorldRideScriptLoneFlyer(void);
void WorldRideScriptBreakup(void);
void WorldRideScriptOtherVehicle(void);

/* Commands of a script on foot. Which of them take the frame is in world_script_run.c. */
void WorldWalkScriptJumpUnlessButton(void);
void WorldWalkScriptJumpUnlessFacing(void);
void WorldWalkScriptLoadMap(bool dark);
void WorldWalkScriptChangeRider(void);
void WorldWalkScriptWalk(u8 command);
void WorldWalkScriptStepAslant(unsigned which);     /* 0 to 11, a number in the list of such steps */
void WorldWalkScriptSpeed(unsigned which);          /* 0 to 4, the slowest first */

/* The screen's brightness goes one step toward the one wanted, for the frame work to show, or at once. */
void WorldBrightnessStep(void);
void WorldBrightnessStepNow(void);

/* A colour of light, each part 0 to 31. */
static inline u16 world_light(u8 red, u8 green, u8 blue) { return (u16)(red | green << 5 | blue << 10); }

/* Scenes. */
Flow WorldBeamScene(void);
Flow WorldSceneRayAndBlasts(void);
Flow WorldSceneTwoBlasts(void);
Flow WorldSceneSwingingBeams(void);
Flow WorldSceneFarLight(void);           /* far_light.c: of Kefka's chapters */
Flow WorldSceneJudgment(void);          /* the player's own light (kefka_light.c) */

/* The windows on each row of the picture: first and last column of each of the two, left past right for nothing. */
typedef struct WindowEdges { s16 left, right; } WindowEdges;
typedef struct WindowTable { WindowEdges rows[LINES_LAST - LINES_FIRST + 1][2]; } WindowTable;
static inline WindowEdges *window_line(WindowTable *table, int line) { return table->rows[line - LINES_FIRST]; }
typedef enum { EDGE_LEFT, EDGE_RIGHT } EdgeSide;
typedef struct WindowPoint { int x, y; } WindowPoint;

void WorldWindowsFill(WindowTable *table, WindowEdges edges);   /* both windows of every line */
/* One slanting edge of a window, from an upper point to a lower one, both drawn. Above and below it the window is
   shut, but an edge that reaches the screen's first or last line goes on from there. */
void WorldWindowLineDraw(WindowTable *table, unsigned window, EdgeSide side, WindowPoint top, WindowPoint foot);
/* How wide a circle is at each distance from its middle; the radius in 256ths of a dot. */
void WorldCircleWidths(u16 radius);
/* A circle of those widths as a window; the radius in dots. Its lower half is half as high. */
void WorldCircleWindow(WindowTable *table, unsigned window, int middle_x, int middle_y, u16 radius);
void WorldWindowsShow(WindowTable *table);              /* in the picture, until another is shown */

/* The Serpent Trench. The rows ahead stand in rings: row n of the way is at n modulo TRENCH_RING. */
enum { TRENCH_RING = 2 * TRENCH_HALF, TRENCH_ROWS_DRAWN = 22 };
typedef struct TunnelPlace { s16 x, y; u8 picture; } TunnelPlace;       /* picture and place as TunnelDot's */
typedef struct TrenchRide {
    u8 step;                            /* $34: the next step of the course, a number in trench_course */
    u8 row;                             /* $36: the row the party is in */
    u8 order;                           /* $F0: the present step's order; 0 once it is carried out */

    s8 bend_down[TRENCH_RING];          /* 7F:0B38 */
    s8 depth[TRENCH_RING];              /* 7F:0B78 */
    s8 bend_across[TRENCH_RING];        /* 7F:0BB8 */
    u8 shapes[TRENCH_RING];             /* 7F:0C18: numbers in trench_shapes */
    s8 bend_parts[TRENCH_HALF];         /* 7F:0BF8 */
    s16 middle_x[TRENCH_RING];          /* 7F:0AB8: where the middle of each row stands in the picture */
    s16 middle_y[TRENCH_RING];          /* 7F:0AF8 */

    s32 angle;                          /* $3A: the picture is turned by, in 256ths of a degree, 0 up to a whole turn */
    s32 turn_speed;                     /* $29: the same, a turn */
    bool sways_back;                    /* $2C: the speed falls */
    u8 sway_left;                       /* $73: turns until the sway may change its way */
    u8 sway_random;                     /* $74: place in random_table */

    TunnelPlace dots[TRENCH_ROWS_DRAWN][TRENCH_ROW_DOTS];   /* 7F:01E0: what is drawn, the farthest row first */
} TrenchRide;
extern TrenchRide trench;

enum { TUNNEL_CELLS = 256, TUNNEL_LEFT = 64, TUNNEL_TOP = 68 };  /* the layer its picture is drawn in */

void WorldTrenchStep(void);             /* a turn of the ride: the rows that come in, the order, the dots, the angle */
void WorldTrenchLoadStep(unsigned first_row);   /* the next step's rows into the rings from 0 or TRENCH_HALF on */
void WorldTrenchDoOrder(void);
void WorldTrenchDrawTunnel(void);
/* Beside the screen, in a wide picture. */
void trench_walls_beside(unsigned row_listed, void (*put)(TunnelPlace piece, unsigned row_listed));
void WorldTunnelDraw(void);             /* the dots' pictures into the turned layer */

#endif
