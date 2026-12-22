/*
 * ending_camera.c: the ending's camera over the turning ground: the recorded
 * moves that steer it, and the slides of the backdrop and of the third layer.
 */
#include "menu/ending_figures.h"
#include "menu/ending_scenes.h"

EndingCamera ending_camera;
u16 ending_slide_until;

/* The ground's places go round at 8192. */
static s16 round_place(s32 place)
{
    enum { ROUND = 0x2000, HALF = ROUND / 2 };

    return (s16)(((place + HALF) & (ROUND - 1)) - HALF);
}

void ending_scroll_set(s32 across, s32 down)
{
    picture.mode7.scroll_x = round_place(across);
    picture.mode7.scroll_y = round_place(down);
    picture.layer[LAYER_1].scroll_x = picture.mode7.scroll_x;
    picture.layer[LAYER_1].scroll_y = picture.mode7.scroll_y;
}

/*
 * @routine C3:D338 EndingCentreWrap
 * WHAT IT DOES: Sets the point the ground turns about; it goes round as the ground's scroll does.
 */
void ending_centre_set(s32 across, s32 down)
{
    picture.mode7.centre_x = round_place(across);
    picture.mode7.centre_y = round_place(down);
}

/* Moves the ground's scroll and its centre alike: the camera goes over it. */
static void go(int across, int down)
{
    ending_scroll_set(picture.mode7.scroll_x + across, picture.mode7.scroll_y + down);
    ending_centre_set(picture.mode7.centre_x + across, picture.mode7.centre_y + down);
}

/*
 * @routine C3:CAA2 EndingBackdropSlideBack
 * WHAT IT DOES: The task that slides the backdrop to the right, a dot every other frame.
 */
bool EndingBackdropSlideBack(MenuTask *task)
{
    (void)task;
    if (menu_blank_count % 2 == 0) {
        picture.layer[LAYER_2].scroll_x--;
    }
    return true;
}

/*
 * @routine C3:CAB0 EndingBackdropSlideOn
 * WHAT IT DOES: The task that slides the backdrop to the left, a dot every other frame.
 */
bool EndingBackdropSlideOn(MenuTask *task)
{
    (void)task;
    if (menu_blank_count % 2 == 0) {
        picture.layer[LAYER_2].scroll_x++;
    }
    return true;
}

/*
 * @routine C3:CF9A EndingCreepForward
 * WHAT IT DOES: The task that moves the camera slowly forward in the last names' scene: a dot every other frame. Every
 * 128 frames the backdrop goes a dot up too.
 */
bool EndingCreepForward(MenuTask *task)
{
    (void)task;
    if (menu_blank_count % 128 == 0) {
        ending_backdrop_down(picture.layer[LAYER_2].scroll_y + 1);
    }
    if (menu_blank_count % 2 == 0) {
        go(0, -1);
    }
    return true;
}

/*
 * @routine C3:D122 EndingDrawAwayTask
 * @routine C3:D127 EndingDrawAwayStep
 * WHAT IT DOES: The task that lets the ground draw away in the receding scene: every frame a little more of it fits in
 * the picture, and every eighth frame its centre goes a dot up and a dot to the right.
 */
bool EndingDrawAwayTask(MenuTask *task)
{
    (void)task;
    if (menu_blank_count % 8 == 0) {
        ending_centre_set(picture.mode7.centre_x + 1, picture.mode7.centre_y - 1);
    }
    picture.mode7.a += 2;
    picture.mode7.d += 2;
    return true;
}

/*
 * @routine C3:D1B6 EndingThirdLayerSlide
 * WHAT IT DOES: The task that slides the third layer down, a dot every fourth frame, until ending_slide_until.
 */
bool EndingThirdLayerSlide(MenuTask *task)
{
    (void)task;
    if (ending_scene_frame == ending_slide_until) {
        return false;
    }
    if (menu_blank_count % 4 == 0) {
        picture.layer[LAYER_3].scroll_y--;
    }
    return true;
}

/*
 * @routine C3:D23F EndingMovesTask
 * @routine C3:D247 EndingMovesBegin
 * @routine C3:D24F EndingMovesPlay
 * WHAT IT DOES: The task that plays the camera's recorded moves: the camera's task takes them up a frame later.
 */
static bool EndingMovesTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        MenuPicturesBegin(task);
    }
    MenuPicturesStep(task);
    ending_camera.held = ending_moves.frames[ending_moves.lists[task->list] + task->frame].picture;
    return true;
}

/*
 * @routine C3:D225 EndingMovesStart
 * WHAT IT DOES: Starts that task.
 */
void EndingMovesStart(u16 list)
{
    MenuTask *task = MenuTaskStart(TASKS_HANDS, EndingMovesTask);

    task->pictures = &ending_moves;
    task->list = list;
}

/*
 * @routine C3:D2A9 EndingCameraTask
 * @routine_jp C3:E2BF EndingMatrixFirstLine
 * WHAT IT DOES: The task that moves the camera by the recorded buttons. R and L turn it, X and Y change how fast the
 * ground nears, A and B let it go away and come near, and the cross moves it a dot. Anything but the cross has the
 * ground's lines worked out anew.
 */
static bool EndingCameraTask(MenuTask *task)
{
    enum { ONE_DISTANCE = 0x100 };      /* the least that shows */
    Buttons held = ending_camera.held;

    (void)task;
    ending_camera.angle += ((held & BUTTON_R) != 0) - ((held & BUTTON_L) != 0);
    ending_camera.step += ((held & BUTTON_X) != 0) - ((held & BUTTON_Y) != 0);
    if (held & BUTTON_A) {
        ending_camera.distance += ONE_DISTANCE;
    }
    if (held & BUTTON_B) {
        ending_camera.distance -= ONE_DISTANCE;
    }
    go(((held & BUTTON_RIGHT) != 0) - ((held & BUTTON_LEFT) != 0),
       ((held & BUTTON_DOWN) != 0) - ((held & BUTTON_UP) != 0));
    if ((held & (Buttons)~BUTTONS_DIRECTIONS) != 0) {
        EndingGroundTables();
    }
    return true;
}

/*
 * @routine C3:D2A0 EndingCameraStart
 * WHAT IT DOES: Starts that task.
 */
void EndingCameraStart(void)
{
    MenuTaskStart(TASKS_FRONT, EndingCameraTask);
}

/*
 * @routine C3:D3E6 EndingCameraReset
 * WHAT IT DOES: Puts the camera at rest over the middle of the ground, looking straight on, with every line alike.
 */
void EndingCameraReset(void)
{
    ending_centre_set(0x100, 0x80);
    ending_scroll_set(0x80, 0);
    ending_camera = (EndingCamera){ .distance = 0x100 };
}
