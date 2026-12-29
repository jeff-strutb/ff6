/*
 * world_ground.h: the ground of the world maps, walking on it, and the ways into
 * and out of the world map.
 *
 * What the original did only because of its memory has no form here. The battle and the field have variables of their
 * own, so none are put aside for them (WorldKeepFieldState, WorldFieldStateBack, WorldKeepDirectPage,
 * WorldDirectPageBack). Tables by line need no channels set up (WorldSetUpChannelsRide, WorldSetUpChannelsWalk), and
 * nothing is unpacked (WorldUnpack) or copied by way of the video memory (WorldCopyThroughVram). The sky's shift by
 * column is set whole in each frame and need not be cleared first (WorldClearColumnShifts). A wait for the frame is
 * flow_wait().
 */
#ifndef FF6_WORLD_GROUND_H
#define FF6_WORLD_GROUND_H

#include "data/world_ground_tables.h"
#include "system/flow.h"
#include "system/game.h"
#include "video/picture.h"
#include "world/world.h"

/* ---- the picture (graphics_upload.c) ---- */

enum { GROUND_CELLS = 128 };            /* the turned layer's cells across and down */

extern TileSet world_ground_tiles;      /* the sea is its tiles 68, 69, 84 and 85: WorldMoveSea changes them in place */
extern TileMap world_ground_map;
extern TileSet world_sky_tiles;
extern TileMap world_sky_map, world_tall_sky_map;    /* the second for a picture with rows above the screen */
extern TileSet world_sprite_tiles;
enum { WORLD_LEADER_TILE = 0xF0 };      /* where the frame work puts the leader's picture among them */
enum { WORLD_SPRITE_COLOURS = 128 };    /* where the sprites' colours begin in picture.colours */

/* ---- state ---- */

extern WorldViewMode world_view_mode;   /* $20 */

/* The squares of the map, by row and column, and the four tiles each kind of square is made of: two above, two below.
   The sea floor, which world_rides puts here, is only the first SEA_FLOOR_SIDE rows and columns. */
enum { WORLD_SIDE = 256, SEA_FLOOR_SIDE = 128 };
extern u8 world_map[WORLD_SIDE][WORLD_SIDE];    /* $7F:0000 */
extern const u8 (*world_squares)[4];    /* [256] */
extern s16 world_centre_screen_x;       /* $7B: where on the screen the view's centre lies; down is world_flight's */

/* The turned layer's matrix for each row of the picture, LINES_FIRST to LINES_LAST, for the frame work to show ($0300
   to $09FF). */
extern WorldGroundLine *const world_matrix;

/* What the line where the ground begins changes beside showing the ground; chosen when a ride starts, and by the scene
   of the swinging beams, whose choice stays until the next ride starts. */
typedef enum {
    LINES_RIDE,                         /* nothing more */
    LINES_CHOCOBO,                      /* from line 156 on the sum of the colours is halved, the backdrop's too */
    LINES_BEAMS                         /* on the ground the other screen's colours are taken away */
} WorldLines;
extern WorldLines world_lines;          /* $1504: which routine the line's interrupt goes to */

/* The party on the map. */
extern u16 world_party_place_x, world_party_place_y;    /* $DF, $E1: in 256ths of a square */
typedef struct WorldPartyState {        /* $E7 */
    bool script_runs;                   /* bit 0 */
    bool step_taken;                    /* bit 1: onto the square it is walking to */
    bool command_goes_on;               /* bit 2: the script's command takes more frames */
    bool moves;                         /* bit 3 */
    bool half_hidden;                   /* bit 4: by overgrown ground */
    bool hidden;                        /* bit 5: the party, or what it rides */
    bool script_stays_here;             /* bit 6: the world map began the script itself (map_change.script_is_worlds) */
} WorldPartyState;
extern WorldPartyState world_party_state;

typedef struct WorldRequests {          /* $E8 */
    bool menu;                          /* bit 0 */
    bool arrow_shown;                   /* bit 1: of a choice between left and right */
    bool arrow_follows_pad;             /* bit 2 */
    bool tile_done;                     /* bit 3: what lies on this square has been looked for */
    bool battle_over;                   /* bit 4 */
    bool battle_met;                    /* bit 5: only the view still changes on the screen */
    bool board_airship;                 /* bit 6 */
} WorldRequests;
extern WorldRequests world_requests;

extern u16 world_tile_properties;       /* $C2: GROUND_ bits of the square below */
extern u8 world_leader_pose;            /* $F7 */

/* The map the party goes to when it leaves, set by an entrance or a script. Where on it and how it opens are
   world_next_map_place and world_next_map_how (world_rides). */
extern u16 world_next_map;              /* $F4: its number */
extern u8 world_next_map_flags;         /* $F5 bits 1 to 7, in place, as game.map_flags */
void world_leave_for(u16 map, MapPlace place);          /* as a script's command does it; the map runs its own */

/* An enemy that roams the sky, in steps of 64 dots. The first two are looked at, four are placed. */
typedef struct SkyEnemyPlace { u8 column, row; } SkyEnemyPlace;
enum { SKY_ENEMY_PLACES = 4 };
extern SkyEnemyPlace sky_enemy_places[SKY_ENEMY_PLACES];    /* $0B00 */

/* The leader's leap from a chocobo and the beast's running away: WorldChocoboLeaves sets it, WorldPictureLeap moves
   it. */
typedef struct WorldLeap {              /* $7E:B660 */
    s16 mount_down;
    u16 mount_picture;                  /* 0 to 3 in turn while it runs, 4 before that */
    s16 fall_speed;                     /* of the leader, lines a frame; below zero while he still rises */
    u16 leader_down;
    u16 leader_across;
    u16 frame;
    u16 mount_across;                   /* in 256ths of a dot */
} WorldLeap;
extern WorldLeap world_leap;

/* ---- the frame (frame_interrupts.c) ---- */

/* The frame work of each kind of view: shows place, matrix, sprites and brightness as the frame before left them. */
void WorldVehicleVblank(void);          /* a ride */
void WorldWalkVblank(void);             /* on foot */
void WorldPlainVblank(void);            /* a scene of its own: no play time and no leader's picture */

/* Has the sky's layers shown down to `line` and the turned ground from there on, in the picture of this frame. The
   picture's mode and mathematics, set before, are those above the line; the ground's follow from world_lines. Line 0,
   or one above the screen, is ground alone. */
void WorldGroundFromLine(int line);

/* The screen black, its changes by line off, and no frame work. */
void WorldScreenOff(void);

/* ---- starting ---- */

/* The picture as every view starts from it, without pictures (WorldPicturesForget), and the world map's variables
   cleared; `goes_on` when the party comes back from a battle, and place, view and script stay as they are. */
void WorldClearRegisters(bool goes_on);

/* A main loop with its frame work; they end when the loop does, with world_next set. */
Flow WorldStartRide(void);
Flow WorldStartWalk(void);
Flow WorldStartTunnelRide(void);

Flow WorldEnter(void);                  /* the one loop of the world map: goes on by world_next to the end */
void WorldEnterAgain(void);             /* sets WORLD_NEXT_AGAIN; the caller comes to its end */

/* ---- graphics ---- */

void WorldLoadColours(const u16 colours[256]);          /* all of picture.colours */
void WorldSendLayerGraphics(const WorldArt *tiles);     /* the sky's tiles */
void WorldSendLayerMaps(const Cell cells[2 * 32 * 32]); /* the sky's map: its left half, then its right, 32 by 32 */
void WorldSendSpriteGraphics(u32 first_tile, const WorldArt *tiles);    /* into world_sprite_tiles from a tile on */
void WorldMakeSolidTiles(void);         /* the ground's tile n becomes a square of colour n */
void WorldClearSkyLayer(void);          /* the sky's first two tiles, which its map uses for nothing, become empty */
void WorldGroundTilesSend(const WorldGroundSet *set);   /* the ground's tiles, and world_squares */

/* ---- colours (color_tables.c) ---- */

void WorldPaletteSplit(void);           /* keeps the first 128 colours for WorldPaletteDim */
void WorldPaletteDim(u8 strength);      /* those colours again at a strength of so many 256ths */
void WorldShadeTableBuild(void);        /* the shade by line that fades downwards */

/* ---- the ground ---- */

void WorldGroundMatrixLevel(void);      /* world_matrix from world_flight's view, not turned */
void WorldGroundPerspective(void);      /* turned by its heading */
void WorldGroundLayLarge(void);         /* the whole layer round the party: the two worlds */
void WorldGroundLaySmall(void);         /* the sea floor */
void WorldGroundScrollLarge(void);      /* the squares that come into sight, with the next view */
void WorldGroundScrollSmall(void);
void WorldApplyMapChanges(void);        /* what the story has changed on the map */
void WorldApplyColourChange(void);

/* ---- walking ---- */

Flow WorldWalkFrame(void);              /* waits only when a battle comes; then world_requests.battle_over is set */
u16 WorldTileNearParty(int across, int down);   /* GROUND_ bits of the square so many squares from the party */
void WorldFindEntrance(void);
void WorldFindEvent(void);
void WorldLand(void);
bool world_airship_here(void);          /* A boards it */

/* ---- the pictures of travel on the ground (WorldPictureRoutinesRun runs them) ---- */

void WorldPictureChocobo(void);
void WorldPictureOnFoot(void);
void WorldPictureOnFootTwoStep(void);
void WorldPictureLeap(void);
void WorldFigurePose(void);             /* the leader's pose by the way he faces and his step, then WorldFigureShow */
void WorldFigureShow(void);             /* the leader in the pose world_leader_pose */

/* ---- fades ---- */

void WorldMosaicEase(void);
Flow WorldFlightBattleFade(void);
Flow WorldTrenchBattleMosaic(void);
Flow WorldWalkBattleZoom(void);
Flow WorldWalkFadeOut(void);
Flow WorldWalkFadeOutSlow(void);
Flow WorldFlightFadeOut(void);

/* ---- leaving; each sets world_next ---- */

Flow WorldRideLeave(void);              /* off the mount, or to another map */
void WorldWalkLeave(void);
void WorldTunnelRideLeave(void);
void WorldLeaveAfterDefeat(void);

/* ---- between this part's own files ---- */

/* Event flags the world map itself goes by. */
enum {
    FLAG_OTHER_WORLD_SONG = 0x1B8,      /* the second of the two songs a world has for a way to travel */
    FLAG_AIRSHIP_THERE = 0x1B9,         /* the airship stands at game.airship_place */
    FLAG_AIRSHIP_HAS_SCRIPT = 0x1BA,    /* a script runs instead of boarding it */
    FLAG_ON_MARKED_GROUND = 0x1BB       /* the party landed on GROUND_MARKED; that ground has a song of its own */
};

/* Loading a world for each way to travel; WorldEnter then starts its loop. */
void WorldLoadAirship(void);
void WorldLoadChocobo(void);
void WorldLoadWalking(void);

/* The lines of a tilted ground, one after the other from its first to LINES_LAST: the scale of each. */
typedef struct GroundRun {
    int first;                          /* row of the picture */
    int own_first;                      /* the first that the original had: those before it are never too near 0 */
    u16 scale;                          /* what a line's distance divides */
    s32 distance;                       /* of the present line, in 256ths */
    s32 step;                           /* from one line to the next */
} GroundRun;
int world_ground_first_line(void);      /* where the ground begins in this view; below 0 it is all over the screen */
GroundRun ground_run_start(const WorldGroundView *view);
u16 ground_run_scale(GroundRun *run);
void ground_level(const WorldGroundView *view, WorldGroundLine *lines);

void ground_lay_seen(void);             /* the squares that have come into sight, if the last frame asked for them */
void ground_view_follow_party(void);    /* the view's place from the walking party's */
void ground_pictures_forget(void);      /* the walk and the chocobo's run begin anew */
void ground_script_start(u32 script);   /* the world map begins a script of its own */
void WorldWalkPad(void);
void WorldCountStep(void);
extern u8 world_mosaic_left;            /* $FF: of the coarse blocks after a harmful step, in 16ths of a dot */

#endif
