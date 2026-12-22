/*
 * ending_figures.h: the program that runs the ending's scenes, the steps of
 * the scenes that name the cast, the credits, and the figures and names that
 * move over all of them. The scenes over the turned ground, the cast scenes'
 * pictures and the fades are in menu/ending_scenes.h.
 *
 * What is in the picture in a cast scene, by EndingPlainSceneRegisters:
 *
 *     layers 1, 2    menu_maps    the scenes' tiles (ending_scenes)
 *     layer 3        menu_maps    ending_name_letters: the name the player gave
 *     sprites        menu_sprites: the figures, and from ENDING_SPRITES_LETTERS on the letters of the full names
 *                    and of the credits (places: menu/ending_scenes.h)
 *
 * EndingSceneRun empties menu_maps, menu_sprites and ending_name_letters before each scene.
 */
#ifndef FF6_ENDING_FIGURES_H
#define FF6_ENDING_FIGURES_H

#include "menu/menu.h"

/* ==== running a scene (ending_steps.c) ==== */

/* One scene, from a black screen to a black screen: menu_request.operand is the EndingStep it opens with. */
Flow EndingSceneRun(void);

/* What a scene does each frame, before its tasks. The numbers are those the story asks for its scenes by; a scene goes
   on from step to step by itself. The numbers between are used by no scene. */
typedef enum EndingStep {
    ENDING_STEP_END = 0,                /* when menu_wait_frames is over, lets the picture go dark */
    ENDING_STEP_GONE = 1,               /* and leaves when it is */
    ENDING_STEP_FLIGHT_FOUR = 2,
    ENDING_STEP_WAIT = 3,               /* waits for menu_wait_frames, then ENDING_STEP_END */
    ENDING_STEP_FLIGHT_TWO = 4,
    ENDING_STEP_PRODUCER = 5,
    ENDING_STEP_DIRECTOR = 9, ENDING_STEP_DIRECTOR_PIECE, ENDING_STEP_DIRECTOR_LAST,
    ENDING_STEP_PLANNERS = 12, ENDING_STEP_PLANNERS_LAST,
    ENDING_STEP_DESIGNERS = 16, ENDING_STEP_DESIGNERS_END,
    ENDING_STEP_ENGINEERS = 20, ENDING_STEP_ENGINEERS_END,
    ENDING_STEP_THANKS = 24,
    ENDING_STEP_LAST_NAMES = 28,
    ENDING_STEP_RECEDE = 32, ENDING_STEP_RECEDE_END,

    ENDING_STEP_SHADOW = 40, ENDING_STEP_SHADOW_OWN, ENDING_STEP_SHADOW_FULL, ENDING_STEP_SHADOW_OUT,
    ENDING_STEP_STILL = 45, ENDING_STEP_STILL_MOVES, ENDING_STEP_STILL_PAUSE, ENDING_STEP_STILL_OUT,
    ENDING_STEP_CYAN = 50, ENDING_STEP_CYAN_OWN, ENDING_STEP_CYAN_FULL, ENDING_STEP_CYAN_OUT,
    ENDING_STEP_NAME_OUT = 56,          /* the end of most cast scenes: the full name goes too */
    ENDING_STEP_MOG = 60, ENDING_STEP_MOG_OWN, ENDING_STEP_MOG_FULL, ENDING_STEP_MOG_OUT,
    ENDING_STEP_EDGAR = 64, ENDING_STEP_EDGAR_OWN, ENDING_STEP_EDGAR_FULL,
    ENDING_STEP_SABIN_OWN, ENDING_STEP_EDGAR_GONE, ENDING_STEP_SABIN_FULL,
    ENDING_STEP_GOGO = 70, ENDING_STEP_GOGO_OWN, ENDING_STEP_GOGO_FULL, ENDING_STEP_GOGO_OUT,
    ENDING_STEP_TITLE = 74, ENDING_STEP_TITLE_PAUSE, ENDING_STEP_TITLE_COMES, ENDING_STEP_TITLE_OUT,
    ENDING_STEP_SABIN_OUT = 79,
    ENDING_STEP_GAU = 80, ENDING_STEP_GAU_OWN, ENDING_STEP_GAU_FULL, ENDING_STEP_GAU_OUT,
    ENDING_STEP_TERRA = 90, ENDING_STEP_TERRA_OWN, ENDING_STEP_TERRA_FULL, ENDING_STEP_TERRA_OUT,
    ENDING_STEP_LOCKE = 100, ENDING_STEP_LOCKE_OWN, ENDING_STEP_LOCKE_FULL,
    ENDING_STEP_CELES_OWN, ENDING_STEP_LOCKE_GONE, ENDING_STEP_CELES_FULL, ENDING_STEP_CELES_OUT,
    ENDING_STEP_RELM = 110, ENDING_STEP_RELM_OWN, ENDING_STEP_RELM_FULL, ENDING_STEP_RELM_OUT,
    ENDING_STEP_STRAGO = 120, ENDING_STEP_STRAGO_OWN, ENDING_STEP_STRAGO_FULL, ENDING_STEP_STRAGO_OUT,
    ENDING_STEP_SETZER = 130, ENDING_STEP_SETZER_OWN, ENDING_STEP_SETZER_FULL, ENDING_STEP_SETZER_OUT,
    ENDING_STEP_SETZER_NAME_OUT,
    ENDING_STEP_UMARO = 135, ENDING_STEP_UMARO_OWN, ENDING_STEP_UMARO_FULL, ENDING_STEP_UMARO_OUT,
    ENDING_STEPS,
    ENDING_STEP_LEAVE = 0xFF            /* the scene is over */
} EndingStep;

extern EndingStep ending_step;          /* $26 */
extern u16 ending_scene_frame;          /* $CF: frames of the scene, or since a full name came; the credits go by it */

void EndingLightenStart(void);          /* the picture comes up from the dark: a ground scene's opening ends with it */
void EndingShowNow(void);               /* it is there after one dark frame, and only then the tasks begin */
void EndingAddToLayer1(void);           /* the colour mathematics add, and to layer 1 alone */

/* The scenes' colours: sixteen by sixteen in picture.colours. */
enum {
    ENDING_COLOURS_FULL_NAME = 128, ENDING_COLOURS_WORD_AS = 144, ENDING_COLOURS_THIRD = 160,
    ENDING_COLOURS_FIGURES = 192,       /* the cast scenes' figures */
    ENDING_COLOURS_NAMES = 192, ENDING_COLOURS_HEADINGS = 208      /* the credits: names large, headings small */
};
extern const u16 ending_figures_black[16];
/* The sprites' colours of the flying scenes, but for those of the credits (ending_letter_colours.c). */
void EndingSceneColours(void);

/* ==== the credits (ending_credits.c, ending_credit_words.c) ====
 *
 * The converter makes the words' pictures: EndingTextsProducer and its like have no native form, and no calls. A scene
 * sets ending_scene_frame to 0 and starts its task in TASKS_FIGURES; the task brings in each card at its moment.
 */
MenuTaskRoutine EndingCreditsProducer, EndingCreditsDirector, EndingCreditsPlanners, EndingCreditsDesigners,
    EndingCreditsEngineers, EndingCreditsThanks, EndingCreditsLastNames;
void EndingOtherLetterColours(void);    /* in this scene the credits come up in the second pair of palettes */
extern bool ending_other_letters;       /* $B4: it was called */

/* ==== sprites that drift, sway and fly (ending_drifting_sprites.c, ending_sprites.c) ====
 *
 * Whoever starts one of these gives it its pictures, its list and its place (menu_task_place). They begin with no speed
 * and not tied to layer 1.
 */
void EndingDriftStep(MenuTask *task);   /* moves it by its speeds, and draws it */
MenuTaskRoutine EndingDriftTask;        /* drifts for as long as the scene lasts */
enum { ENDING_DRIFT_BEGINS, ENDING_DRIFT_RUNS };        /* its states; the first begins its pictures */
MenuTaskRoutine EndingDriftTimedTask;   /* and for `counter` frames */
MenuTask *EndingFigureStart(void);      /* EndingDriftTask, in TASKS_BEHIND */

/* Sways up and down about own.sway.middle_down, which goes round at 256 as its place does. */
MenuTaskRoutine EndingFloaterTask;
MenuTask *EndingFloaterStart(void);
MenuTask *EndingPairLeftStart(void);    /* the same, with their pictures: a pair in the scene of the last names */
MenuTask *EndingPairRightStart(void);

MenuTask *EndingFlyerStart(void);       /* flies a path of seven legs from the place given; its pictures are set */
MenuTaskRoutine EndingBobberTask;       /* bobs up and down in the designers' scene and puffs: give it pictures alone */
MenuTaskRoutine EndingArcTask;          /* one great arc over that scene, in TASKS_HANDS: give it nothing */

void EndingSwayersFirstSet(void);       /* six small ones each: the planners' scene, tied to layer 1 */
void EndingSwayersSecondSet(void);      /* the designers' */
void EndingSwayersThirdSet(void);       /* the engineers' */

/* ==== the cast scenes ==== */

/* ending_cast_scene_open.c */
void EndingShadowOpen(void);
void EndingCyanOpen(void);
void EndingEdgarOpen(void);
void EndingMogOpen(void);
void EndingGogoOpen(void);
void EndingGauOpen(void);
void EndingTerraOpen(void);
void EndingLockeOpen(void);
void EndingRelmOpen(void);
void EndingStragoOpen(void);
void EndingStillSceneOpen(void);
void EndingTitleSceneOpen(void);
void EndingSetzerOpen(void);
void EndingUmaroOpen(void);

/* ending_cast_scene_steps.c. The steps that several scenes have alike are one routine each. */
void EndingOwnNameStep(void);
void EndingFullNameStep(void);
void EndingFullNameStepFirst(void);     /* of two members */
void EndingOutStep(void);
void EndingOutStepDrifting(void);
void EndingFullNameOut(void);
void EndingSabinOwnName(void);
void EndingCelesOwnName(void);
void EndingFirstNameGone(void);
void EndingSabinFullName(void);
void EndingCelesFullName(void);
void EndingGauFullName(void);
void EndingTerraFullName(void);
void EndingStillSceneMoves(void);
void EndingStillScenePause(void);
void EndingStillSceneOut(void);
void EndingTitleScenePause(void);
void EndingTitleSceneTitle(void);
void EndingTitleSceneOut(void);
void EndingSetzerOut(void);
void EndingSetzerNameOut(void);

/* The names (ending_cast_names.c, ending_drifting_sprites.c). `who` is a Character.number. */
extern TileSet ending_name_letters;     /* layer 3's */
extern bool ending_names_end;           /* $47: the tasks of the full name end */
extern u16 ending_full_name_wait;       /* $85: frames until a full name begins to rise */
void EndingOwnNameLoad(u8 who);
void EndingFullNameStart(u8 who);
void EndingOneTitleStart(void);
void EndingWordAsStart(void);
MenuTaskRoutine EndingFullNameTask;

/* What moves a scene (ending_scene_drift.c) */
void EndingSceneDriftWhole(void);
void EndingSceneDriftIn(void);
void EndingSceneDriftOut(void);
void EndingMosaicStart(void);

/* The figures (ending_figures_start.c, ending_figures_tasks.c) */
void EndingUmaroFigure(void);
void EndingSetzerFigures(void);
void EndingGauFigure(void);
void EndingShadowFigure(void);
void EndingGogoFigure(void);
void EndingTerraFigure(void);
void EndingMogFigures(void);
void EndingUmaroSmallFigures(void);
void EndingEdgarFigureStart(void);
void EndingRelmFiguresStart(void);
void EndingCyanFiguresStart(void);
MenuTaskRoutine EndingGogoColoursTask, EndingSmallFigureTask, EndingRelmFiguresTask, EndingCyanFiguresTask,
    EndingPlayOnceTask, EndingEdgarFigureTask;

/* A small figure's states: Mog's scene begins with the first, Umaro's with ENDING_SMALL_WALKS_IN. */
enum {
    ENDING_SMALL_BEGINS, ENDING_SMALL_BEFORE_HOP, ENDING_SMALL_HOPS, ENDING_SMALL_BEFORE_WALK, ENDING_SMALL_WALKS,
    ENDING_SMALL_WALKS_IN, ENDING_SMALL_ARRIVES, ENDING_SMALL_STANDS
};

/* Inside the credits (ending_credit_words.c, ending_letter_colours.c) */
struct EndingCreditLine;                /* data/ending_figures_tables.h */
void EndingWordsShowGroup(const struct EndingCreditLine *lines, unsigned count);
void EndingLettersFadeIn(void);
void EndingLettersFadeInOther(void);
void EndingLettersFadeOut(void);

/* Starts one of this part's sprites (ending_drifting_sprites.c): at 0, no speed, not tied to layer 1, with a list of
   ending_figures_pictures. */
MenuTask *ending_sprite_start(u8 group, MenuTaskRoutine *run, u16 list);

#endif
