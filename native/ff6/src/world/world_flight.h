/*
 * world_flight.h: travel over the world map in the air and on a mount, the two main loops of the world map, the view
 * of the ground and the sky, the pictures and sprites of the world map, and the scenes in which the airship is seen.
 *
 * Degrees go round to the left: 0 is north, 90 west, 180 south, 270 east.
 */
#ifndef FF6_WORLD_FLIGHT_H
#define FF6_WORLD_FLIGHT_H

#include "data/world_flight_tables.h"
#include "input/pads.h"
#include "input/touch_game.h"
#include "system/flow.h"
#include "system/types.h"
#include "video/picture.h"
#include "world/world.h"
#include "world/world_rides.h"

/* ---- flying and riding ---- */

enum { WORLD_WHOLE_TURN = 360 };

/* Parts of the flight that a scene or a script has switched off. A script sets the whole set. */
enum {
    FLIGHT_OFF_PAD = 0x01,
    FLIGHT_OFF_TURNING = 0x02,
    FLIGHT_OFF_BACKDROP = 0x04,         /* the backdrop does not go round with the heading */
    FLIGHT_OFF_LEANING = 0x08,
    FLIGHT_OFF_PITCHING = 0x10,
    FLIGHT_GROUND_HEADING = 0x20,       /* the ground goes by along world_ground_heading instead */
    FLIGHT_OFF_CLIMBING = 0x40
};

/* An event flag: the side chosen where the player picks left or right. */
enum { FLAG_LEFT_CHOSEN = 0x1B7 };
/* In game.battle_flags. */
enum {
    BATTLE_FLAG_LOST = 64,              /* $1DD1 bit 0: the battle leads out of the world map to where a defeat goes */
    BATTLE_FLAG_WALK_SCRIPT = 71,       /* bit 7: a script is to follow a battle met on foot */
    BATTLE_FLAG_SKY_ENEMY = 72          /* $1DD2 bit 0: the enemy that roams the sky is beaten; a script follows */
};

typedef struct WorldFlight {
    u8 off;                             /* $1E: FLIGHT_ bits */
    u16 speed;                          /* $26: forward, in 256ths of a dot a frame */
    s16 turn_speed;                     /* $29: in 256ths of a degree a frame, to the left */
    s16 climb_speed;                    /* $2D: what the height changes by in a frame */
    u16 height;                         /* $2F: above the ground, 0 to 0x7E00 */
    s32 heading;                        /* $72: in 256ths of a degree, 0 up to a whole turn */
} WorldFlight;
extern WorldFlight world_flight;

/* The heading in whole degrees. Setting it leaves the fraction of a degree as it was. */
static inline u16 world_heading(void) { return (u16)(world_flight.heading >> 8); }
static inline void world_heading_set(u16 degrees)
{
    world_flight.heading = (s32)degrees * 256 + (world_flight.heading & 0xFF);
}

/* Dots across and down of the view's middle, which is the party's place too (world_place_x and world_place_y). */
static inline u16 world_place_dot_x(void) { return (u16)(world_place_x / WORLD_DOT); }
static inline u16 world_place_dot_y(void) { return (u16)(world_place_y / WORLD_DOT); }

/* Whether the world map is to be left, and how. */
typedef enum WorldLeave {
    WORLD_STAYS,
    WORLD_LEAVES,                       /* by an entrance, or at the end of the trench */
    WORLD_LANDS,                        /* the airship sinks, or the party gets off its mount */
    WORLD_LANDED,                       /* it is down */
    WORLD_LEAVES_BY_SCRIPT              /* a script has named another map */
} WorldLeave;
extern WorldLeave world_leave;          /* $19 */

/* ---- the view ---- */

typedef struct WorldView {
    WorldGroundView ground;             /* $87, $8B, $8D, $8F: the ground as it is seen now */
    u16 ground_lines_level;             /* $85: lines of the screen it takes when the horizon is level */
    s16 lean;                           /* $83: how far the horizon leans, below 0 the other way */
    u16 centre_y;                       /* $7D: where on the screen the view's middle lies, down */
    u16 backdrop_x;                     /* $70: how far the backdrop behind the horizon is scrolled across, 0 to 511 */
} WorldView;
extern WorldView world_view;

extern u8 world_brightness;             /* $23: of the screen now, 0 to WORLD_FULL_LIGHT; 0 turns it off */
enum { WORLD_FULL_LIGHT = 15 };

/* ---- sprites and pictures ---- */

extern Sprite world_sprites[SPRITES];   /* $7E:6B30: worked out in one frame; the frame work shows them with the matrix
                                           of the same frame */

/* The haze along the horizon goes on at the sides of a wide picture. */
extern u32 world_side_haze_count;       /* 0 when the haze is not shown */
void world_side_haze_show(void);        /* in the frame's work, with the other sprites */

/* What chooses and moves the pictures in each frame. */
typedef enum WorldPictureRoutine {
    WORLD_PICTURE_KEPT,                 /* nobody: they stay as they are */
    WORLD_PICTURE_AIRSHIP,
    WORLD_PICTURE_CHOCOBO,
    WORLD_PICTURE_ON_FOOT,
    WORLD_PICTURE_ARROWS,               /* the choice of left or right alone */
    WORLD_PICTURE_ON_FOOT_TWO_STEP,
    WORLD_PICTURE_AIRSHIP_RISE,
    WORLD_PICTURE_AIRSHIP_DROP_IN,
    WORLD_PICTURE_AIRSHIP_LIFT_OUT,
    WORLD_PICTURE_AIRSHIP_LAND,
    WORLD_PICTURE_LEAP,
    WORLD_PICTURE_NONE,
    WORLD_PICTURE_FLIER_START,
    WORLD_PICTURE_FLIER,
    WORLD_PICTURE_SPRAY_START,
    WORLD_PICTURE_SPRAY,
    WORLD_PICTURE_BREAKUP_START,
    WORLD_PICTURE_BREAKUP,
    WORLD_PICTURE_LONE_FLYER_START,
    WORLD_PICTURE_LONE_FLYER,
    WORLD_PICTURE_FLY_AWAY,
    WORLD_PICTURE_BEAM_PUFFS_START,
    WORLD_PICTURE_BEAM_PUFFS,
    WORLD_PICTURE_AIRSHIP_AWAY_START,
    WORLD_PICTURE_AIRSHIP_AWAY,
    WORLD_PICTURE_ROUTINES
} WorldPictureRoutine;
extern WorldPictureRoutine world_picture_routine;   /* $CA */

/* A picture to draw, the first in front. */
typedef struct WorldPicture {
    u8 shape;                           /* number in world_picture_shapes; WORLD_NO_SHAPE draws nothing */
    s16 x;                              /* place across; in a scene it may lie outside the screen */
    s16 y;                              /* place down, below 0 above the screen */
} WorldPicture;
enum { WORLD_OUT_OF_SIGHT = 0x120 };    /* a place down for what is hidden: below a tall picture too */
enum { WORLD_NO_SHAPE = 0, WORLD_PICTURES = 10, WORLD_PICTURES_ON_MAP = 8 };
extern WorldPicture world_pictures[WORLD_PICTURES];     /* $7E:B5D0 */

/* Where the scene of the sweeping beam has the beam's upper end, in dots: the puffs start by it. */
typedef struct WorldBeamEnd { u8 x, y; } WorldBeamEnd;
extern WorldBeamEnd world_beam_end;     /* $7E:B651, $7E:B653 */

/* ---- what other parts call ---- */

/* The main loops, from the first picture to the last. They end with world_next set. */
Flow WorldRideLoop(void);
Flow WorldWalkLoop(void);

Flow WorldChocoboLeaves(void);
Flow WorldSceneShakenFlight(void);
Flow WorldSceneFlightCrosses(void);
Flow WorldSceneFarFlight(void);

void WorldMoveAhead(void);

void WorldPictureRoutinesRun(void);
void WorldPicturesDrawMap(void);
void WorldPicturesDrawCut(void);
void world_picture_arrows_restart(void);    /* the arrow of the choice between left and right begins its round */

void WorldSmallMapShow(void);
void WorldSmallMapHide(void);
void WorldSmallMapMarksHide(void);
TouchMap world_small_map_place(void);
void WorldSpritesHide(void);
void WorldSpriteRowsHide(void);
void WorldSpriteSizesMap(void);

void WorldWalkScriptCastleDive(void);
void WorldWalkScriptCastleRise(void);

/* ---- between this part's own files ---- */

/* Places in world_sprites. */
enum {
    WORLD_SPRITE_MARKS = 0,             /* 2: the party's place on the small map, and the way it looks */
    WORLD_SPRITE_SHADOW = 2,            /* 2: the airship's shadow */
    WORLD_SPRITE_SMALL_MAP = 4,         /* 4 rows of 4 */
    WORLD_SPRITE_PICTURES = 20,         /* the parts of the pictures, up to the haze, or to the end in the scenes */
    WORLD_SPRITE_HAZE = 52,             /* 5 rows of 15 along the horizon */
    WORLD_HAZE_ROWS = 5, WORLD_HAZE_COLUMNS = 15
};

void WorldSpritesInit(void);
void WorldSpriteSizesFlight(void);
void WorldPicturesClear(void);
void WorldSmallMapMarks(void);
void world_shadow_hide(void);           /* the airship's */
u8 world_row_by_height(void);           /* down to what flies in the middle of the screen: the higher, the further up */
enum { WORLD_FLIER_COLOURS = 160 };     /* in picture.colours: the sixteen that fliers other than the airship use */

/* A sprite's row on the screen from its place down: rows go round after 256, and the last 32 are above the screen. */
static inline s16 world_sprite_row(u8 y) { return (s16)(y >= SCREEN_LINES ? y - 256 : y); }

Flow WorldFlightStep(void);             /* a running script may play a scene in it */
void WorldVehiclePadSteer(void);
void WorldVehicleScriptSteer(Buttons pressed);
void WorldAirshipSink(void);
/* A direction: how much of a step goes across and down, in 256ths. */
typedef struct WorldWay { u8 across, down; bool left, up; } WorldWay;
WorldWay world_way(u16 degrees);
void world_move(WorldWay way, u16 distance);    /* the view goes so far that way, in 256ths of a dot */
void WorldSlideAside(void);
u16 WorldTileUnderView(void);           /* GROUND_ bits */
void world_place_keep(void);            /* so that WorldMoveUndo can take the next move back */
void WorldMoveUndo(void);

void WorldSkyLeanLines(void);
void WorldSkyLeanColumns(void);
void WorldHorizonLeanSprites(void);

Flow WorldAirshipLiftOff(void);
Flow WorldAirshipClimb(void);
Flow WorldAirshipDescend(void);
Flow WorldAirshipTouchDown(void);

void WorldPictureAirship(void);
void WorldPictureArrows(void);
void WorldPictureFlierStart(void);
void WorldPictureFlier(void);
void WorldPictureAirshipRise(void);
void WorldPictureAirshipDropIn(void);
void WorldPictureAirshipLiftOut(void);
void WorldPictureAirshipLand(void);
void WorldPictureNone(void);
void WorldPictureSprayStart(void);
void WorldPictureSpray(void);
void WorldPictureFlyAway(void);
void WorldBreakupStart(void);
void WorldBreakupStep(void);
void WorldLoneFlyerStart(void);
void WorldLoneFlyerStep(void);
void WorldBeamPuffsStart(void);
void WorldBeamPuffsStep(void);
void WorldAirshipAwayStart(void);
void WorldAirshipAwayStep(void);

/* The two pictures of a machine in flight take turns. WorldLoadAirship sets frames_left to 1. */
typedef struct WorldBeat {
    bool second;                        /* $7E:B650: which of the two is shown */
    u8 frames_left;                     /* $7E:B652 */
} WorldBeat;
extern WorldBeat world_beat;

/* The airship while it leaves the ground, comes down, or passes from one view to the other. */
typedef struct WorldAirshipLift {
    s16 y;                              /* $7E:B660: place down, in the three that rise or drop */
    s16 land_y;                         /* $7E:B660: the same in 256ths of a line, for the landing */
    u16 speed;                          /* $7E:B662: in 256ths of a line a frame */
    u16 frames_left;                    /* $7E:B664: until its other picture is shown */
    bool second;                        /* $7E:B666: which of the two is shown */
    u16 frames_each;                    /* $7E:B668: how long the next one stays */
} WorldAirshipLift;
extern WorldAirshipLift world_airship_lift;

/* The airship seen from the side, where it climbs out of the water, flies away, or passes far off. */
typedef struct WorldFarAirship {
    s32 x;                              /* $7E:B650, high part $7E:B658: in 256ths of a dot */
    u16 y;                              /* $7E:B652: in 256ths of a line; it goes round after 256 lines */
    s16 speed_x, speed_y;               /* $7E:B654, $7E:B656: in the same */
    bool second;                        /* $7E:B65A: which of its two pictures is shown */
    u8 frames_left;                     /* $7E:B65B: until the other */
} WorldFarAirship;
extern WorldFarAirship world_far_airship;
void world_far_airship_show(u8 frames_each);    /* a frame of its pictures, where it is now */

/* Drops and puffs. Two sets of five are moved and shown in turn. A new one takes the first free place of the set whose
   turn it is. */
typedef struct WorldPuff {
    u8 stage;                           /* 1 to 6; 0 for none */
    u8 frames_each, frames_left;        /* to a stage */
    u8 y;
    s16 x;
    s8 speed;                           /* to the right, in dots each time its set is moved */
} WorldPuff;
enum { WORLD_PUFFS_IN_SET = 5, WORLD_PUFFS = 2 * WORLD_PUFFS_IN_SET };
extern WorldPuff world_puffs[WORLD_PUFFS];  /* $7E:B660 */
void world_puffs_start(void);           /* all places are free */
u8 world_puff_step(WorldPuff *puff);    /* a frame of its stages; the stage it is at */
WorldPuff *world_puff_find_free(unsigned set);  /* NULL when there is none */

#endif
