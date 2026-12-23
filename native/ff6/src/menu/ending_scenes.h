/*
 * ending_scenes.h: the ending's scenes over the turned ground, the pictures of
 * its flat scenes and the fades of their colours; the fades and the blur of the
 * menus; and the game's last screen, THE END. The program that runs the scenes'
 * steps, the credits, names and figures are ending_figures'.
 */
#ifndef FF6_ENDING_SCENES_H
#define FF6_ENDING_SCENES_H

#include "data/ending_scenes_tables.h"
#include "menu/menu.h"

/* ==== for the rest of the game ==== */

/* The last screen. It is left by a button or a touch, or by itself after some time. */
Flow EndingTheEnd(void);
/* The endings' ground, without letters and sprites: 256 tiles of 256 colours, and a map of 128 by 128. */
void EndingGroundForWorld(TileSet *tiles, TileMap *map);

/* ==== the screen in the menus (screen_dark_flicker.c) ==== */

void MenuScreenOff(void);               /* black, and no tasks: the first thing an opening step does */
void MenuScreenOn(void);                /* on again at the lowest brightness, for a fade in: the last thing it does */
/* Tasks; they run while menu_wait_frames does, which the caller sets to 8. */
void MenuFadeInStart(void);
void MenuFadeOutStart(void);
void MenuFlickerStart(void);            /* the short blur that goes with a wrong choice */
void MenuMainWindowEffect(void);        /* every line shows all layers again (LINE_SET_MAIN) */

/* ==== the steps of the ending's scenes over the ground, with their numbers in the ending's table ==== */

void EndingFlightFourSeconds(void);     /* 2 */
void EndingFlightTwoSeconds(void);      /* 4 */
void EndingSceneTwoBands(void);         /* 5: the producer */
void EndingSceneCredits(void);          /* 9: the director and others */
void EndingStepCreditsPiece(void);      /* 10 */
void EndingStepCreditsLast(void);       /* 11 */
void EndingScenePieces(void);           /* 12: the planners */
void EndingStepPiecesLast(void);        /* 13 */
void EndingSceneDesignersOpen(void);    /* 14 to 16 */
void EndingSceneDesignersEnd(void);     /* 17 */
void EndingSceneEngineersOpen(void);    /* 20 */
void EndingSceneEngineersEnd(void);     /* 21 */
void EndingSceneThanksOpen(void);       /* 24 */
void EndingSceneLastNamesOpen(void);    /* 25 to 28 */
void EndingSceneRecedeOpen(void);       /* 32 */
void EndingSceneRecedeEnd(void);        /* 33 */

MenuTaskRoutine EndingBrightenTask;     /* the picture from black to full brightness in 15 frames: group TASKS_FRONT */
MenuTaskRoutine EndingDarkenTask;       /* and to black, while menu_wait_frames (15) runs; then the screen is off */

/* ==== for the figures ==== */

s16 EndingSine(u8 angle);               /* 256 to a turn; 0x7FFF is the largest */
s16 EndingCosine(u8 angle);
/* A task in TASKS_HANDS that moves a sprite for a number of frames (EndingDriftTimedTask); the caller sets pictures,
   list, place, speeds and counter. */
MenuTask *EndingMoverStart(void);

/* ==== the pictures of the flat scenes (ending_scene_pictures.c) ====
 *
 * Layers 1 and 2 show ending_scene_tiles. Layer 1's map is menu_maps[LAYER_1]: the picture all scenes share, 32 by 30
 * cells, twice side by side, with the scene's own part put into the first. Layer 2's is what lies behind it.
 */
extern TileSet ending_scene_tiles;

/* Places in menu_sprites, for all of the ending. */
enum {
    ENDING_SPRITES_FIGURES = 0x000,     /* the scene's figures */
    ENDING_SPRITES_SECOND = 0x080,      /* the second set, in Umaro's scene; in Edgar's it is in the first's place */
    ENDING_SPRITES_EXTRA = 0x0C0,       /* the last names' scene */
    ENDING_SPRITES_LETTERS = 0x100,     /* the letters: 64 tiles, in the flat scenes 144 */
    ENDING_SPRITES_SPREAD = 0x140,      /* over the ground: the same 64, each with an empty one behind it */
    ENDING_SPRITES_SMALL = 0x1E0        /* over the ground: 32 small letters of the menus */
};

void EndingSceneLetters(void);
void EndingSceneSharedPictures(void);
void EndingCommonFigures(void);
/* One for each scene: its figures and its part of layer 1. */
void EndingShadowPictures(void);
void EndingCyanPictures(void);
void EndingEdgarPictures(void);
void EndingMogPictures(void);
void EndingGogoPictures(void);
void EndingGauPictures(void);
void EndingTerraPictures(void);
void EndingLockePictures(void);
void EndingRelmPictures(void);
void EndingStragoPictures(void);        /* and the two scenes without a cast member */
void EndingUmaroPictures(void);
/* The part of layer 1 that moves. */
void EndingMapPiecesStrago(void);
void EndingMapPiecesStillScene(void);
void EndingMapPiecesTitleScene(void);
extern bool ending_map_pieces_other;    /* $99: set by the scene: the part goes over to its last movement, then rests */

/* ==== the fades of single palettes in the flat scenes (ending_scene_colours.c) ==== */

void EndingSceneFromBlack(void);
void EndingSceneToBlack(void);
void EndingOwnNameShow(void);
void EndingFullNameTakesOver(void);     /* begins ending_scene_frame again */
void EndingFullNameFadeIn(void);
void EndingFullNameFadeOut(void);
void EndingFiguresFadeIn(void);
void EndingFiguresFadeInWarm(void);
void EndingFiguresFadeOut(void);

/* ==== inside the part ==== */

/* The camera over the ground. Its centre and scroll are picture.mode7's. */
typedef struct EndingCamera {
    u8 angle;                           /* $C3: the way it looks, 256 to a turn */
    s32 distance;                       /* $C5: of the ground at the picture's foot, 256 to a whole one */
    s16 step;                           /* $C7: how much of that goes every two lines further up */
    Buttons held;                       /* $04: the recorded buttons that move it */
} EndingCamera;
extern EndingCamera ending_camera;

void EndingCameraReset(void);
void EndingCameraStart(void);           /* starts its task; it runs before the one of the moves */
void EndingMovesStart(u16 list);        /* one of the MOVES_ */
/* Layer 1's scroll goes along with the ground's. */
void ending_scroll_set(s32 across, s32 down);
void ending_centre_set(s32 across, s32 down);
MenuTaskRoutine EndingBackdropSlideBack, EndingBackdropSlideOn, EndingCreepForward, EndingDrawAwayTask;
MenuTaskRoutine EndingThirdLayerSlide;
extern u16 ending_slide_until;          /* $64: the frame of the scene at which that one ends */

/* The ground's lines by the camera: into the whole picture, or into `lines` for a scene with a horizon. */
struct GroundLines;                     /* menu/menu_core.h */
void EndingGroundTables(void);
void ending_ground_lines(struct GroundLines *lines);

/* The picture for these scenes: ending_ground.c's sets and maps, and menu_sprites. */
void ending_ground_picture(void);
extern TileMap ending_ground_map;       /* 128 by 128 */
/* Each lays its ground and has the pictures of the sprites with it. */
void EndingGroundProducer(void);
void EndingGroundDirector(void);
void EndingGroundSea(void);
void EndingGroundField(void);
void EndingGroundDesigners(void);
void EndingGroundRecede(void);          /* no sprites */
void EndingSendExtraSprites(void);
void EndingSendBackdrop(void);
MenuTaskRoutine EndingFlickerTask, EndingFlickerPairTask;

/* The scenes with a backdrop: it is above line GROUND_SPLIT_LINE, the ground below. */
enum { GROUND_SPLIT_LINE = 71 };
void EndingSplitTable(void);
void ending_backdrop_down(int down);    /* how far the backdrop is scrolled down */
void EndingHazeTable(void);
void EndingHazeLayersTable(void);

void ending_palette(u16 *colours, unsigned set);        /* one of the ENDING_SET_ into picture.colours */
void EndingColoursAlike(void);
void EndingCreditColoursBlack(void);
void EndingGroundColours(void);
void EndingSceneToBlackHalf(void);
void EndingOwnNameFadeOut(void);

/* The stars of the last screen (the_end_stars.c), 0 to 127; star n is sprite n. */
typedef struct EndingStar {
    s16 x, y;
    u8 speed_x, speed_y;                /* dots each time it is moved, away from the middle */
    u8 nearness, growth;                /* what is added to its nearness each time */
    u8 stage;                           /* 1 or 2: the nearness at which it was last sped up */
    u8 tile;
    bool gone;                          /* off the screen, to be started afresh */
} EndingStar;
void ending_stars_begin(void);          /* all of them, near the middle */
void EndingStarsRenew(void);            /* those that are gone */
void ending_stars_move(void);           /* a quarter of them, by turns */
void ending_stars_show(void);           /* as picture.sprites */

#endif
