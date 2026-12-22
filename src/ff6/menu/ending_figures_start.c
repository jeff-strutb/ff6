/* The moving figures of the ending's cast scenes: which picture, where, and which task moves it. */
#include "ff6.h"

/* The two banks that the figures' pictures are in. */
enum { FIGURES_BANK = 0xCF, OTHER_BANK = 0xC2 };

/* Starts a figure that stays where it is in the scene: it moves with the first layer. */
static void start_standing(u8 bank, u16 pictures, u8 across, u8 down)
{
    u16 task = EndingFigureStart();

    wr16(menu_task_animation + task, pictures);
    wr8(menu_task_animation_bank + task, bank);
    wr8(menu_task_across + task, across);
    EndingFigureSetDown(down, task);
}

/*
 * @routine C3:E8C4 EndingUmaroFigure
 * WHAT IT DOES: Starts the standing figure of Umaro's scene.
 * HOW: At 196 across and 79 down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingUmaroFigure(void)
{
    start_standing(FIGURES_BANK, VER(0xF56E, 0xF51E), 0xC4, 0x4F);
}

/* Gives a drifting figure its speeds, in 256ths of a dot a frame. */
static void set_drift(u16 task, u16 down, u16 across)
{
    wr16(menu_task_speed_down + task, down);
    wr16(menu_task_speed_across + task, across);
}

/*
 * @routine C3:E8E3 EndingSetzerFigures
 * WHAT IT DOES: Starts the four figures that drift across Setzer's scene.
 * HOW: Each has its own place and speed, all of them downward, one of them to the left. For the
 * last three the frames of the first picture are set too, so that they are not in step. An original
 * slip: the first figure's place across is written twice, first with what must be meant for its
 * place down, so it starts at the height its slot holds.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSetzerFigures(void)
{
    u16 task;

    task = EndingSetzerFigureStart();
    wr8(menu_task_across + task, 0x78);
    wr8(menu_task_across + task, 0x50);
    set_drift(task, 0x0080, 0x0020);

    task = EndingSetzerFigureStart();
    wr8(menu_task_step_frames + task, 4);
    wr8(menu_task_across + task, 0x48);
    wr8(menu_task_down + task, 0xC0);
    set_drift(task, 0x0060, 0x0040);

    task = EndingSetzerFigureStart();
    wr8(menu_task_step_frames + task, 12);
    wr8(menu_task_across + task, 0x98);
    wr8(menu_task_down + task, 0x10);
    set_drift(task, 0x0080, 0xFFE0);

    task = EndingSetzerFigureStart();
    wr8(menu_task_step_frames + task, 18);
    wr8(menu_task_across + task, 0xD0);
    wr8(menu_task_down + task, 0x80);
    set_drift(task, 0x0080, 0x00A0);
}

/*
 * @routine C3:E97A EndingSetzerFigureStart
 * WHAT IT DOES: Starts one of the four figures of Setzer's scene.
 * HOW: A drifting task in group 0 with the list of pictures all four share.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingSetzerFigureStart(void)
{
    u16 task = MenuTaskStart(0, at_EndingDriftTask).x;

    wr16(menu_task_animation + task, VER(0x92FA, 0x92F2));
    wr8(menu_task_animation_bank + task, OTHER_BANK);
    return task;
}

/*
 * @routine C3:E994 EndingGauFigure
 * WHAT IT DOES: Starts the figure of Gau's scene.
 * HOW: At 203 across and 95 down; the list begins with an empty picture for 180 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGauFigure(void)
{
    start_standing(FIGURES_BANK, VER(0xF647, 0xF5F7), 0xCB, 0x5F);
}

/*
 * @routine C3:E9B3 EndingShadowFigure
 * WHAT IT DOES: Starts the figure of Shadow's scene.
 * HOW: At 192 across and 87 down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingShadowFigure(void)
{
    start_standing(OTHER_BANK, VER(0x9497, 0x948F), 0xC0, 0x57);
}

/*
 * @routine C3:E9D2 EndingFigureStart
 * WHAT IT DOES: Starts a figure with the drifting task, behind the smaller ones.
 * HOW: A task in group 3.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingFigureStart(void)
{
    return MenuTaskStart(3, at_EndingDriftTask).x;
}

/*
 * @routine C3:E9DB EndingFigureStartFront
 * WHAT IT DOES: Starts a figure with the drifting task one group further to the front; nothing
 * calls it.
 * HOW: A task in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFigureStartFront(void)
{
    (void)MenuTaskStart(2, at_EndingDriftTask);
}

/*
 * @routine C3:E9E4 EndingGogoFigure
 * WHAT IT DOES: Starts the figure of Gogo's scene.
 * HOW: At 200 across and 97 down: a single small sprite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGogoFigure(void)
{
    start_standing(FIGURES_BANK, VER(0xF450, 0xF400), 0xC8, 0x61);
}

/*
 * @routine C3:EA03 EndingTerraFigure
 * WHAT IT DOES: Starts the figure of Terra's scene.
 * HOW: At 128 across and 96 down; it does not move with the first layer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTerraFigure(void)
{
    u16 task = EndingFigureStart();

    wr16(menu_task_animation + task, VER(0xF5B4, 0xF564));
    wr8(menu_task_animation_bank + task, FIGURES_BANK);
    wr8(menu_task_across + task, 0x80);
    wr8(menu_task_down + task, 0x60);
}

/*
 * @routine C3:EA24 EndingMogFigures
 * WHAT IT DOES: Starts the figure of Mog's scene and the four small ones that hop and walk.
 * HOW: The one at 224 across and 111 down; the four at 186, 198, 209 and 220 across.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMogFigures(void)
{
    static const u8 across[] = { 0xBA, 0xC6, 0xD1, 0xDC };
    unsigned int i;

    start_standing(FIGURES_BANK, VER(0xF515, 0xF4C5), 0xE0, 0x6F);
    for (i = 0; i < sizeof across; i++) {
        u16 small = EndingSmallFigureStart();

        wr8(menu_task_across + small, across[i]);
    }
}

/*
 * @routine C3:EA68 EndingFigureSetDown
 * WHAT IT DOES: Sets a figure's place down and lets it move with the first layer.
 * HOW: Runs on into the second part.
 * WAITS: no.
 * Entry: A is the place down, X the task's slot. Exit: nothing.
 */
void EndingFigureSetDown(u8 a, u16 x)
{
    wr8(menu_task_down + x, a);
    EndingFigureWithLayer(x);
}

/*
 * @routine C3:EA6C EndingFigureWithLayer
 * WHAT IT DOES: Lets a figure move with the first layer.
 * HOW: Bit 0 of $364A, which the drawing looks at.
 * WAITS: no.
 * Entry: X is the task's slot. Exit: nothing.
 */
void EndingFigureWithLayer(u16 x)
{
    wr8(menu_task_look + x, 1);
}

/*
 * @routine C3:EA73 EndingSmallFigureStart
 * WHAT IT DOES: Starts one of the small figures of Mog's and Umaro's scenes.
 * HOW: A task in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingSmallFigureStart(void)
{
    return MenuTaskStart(2, at_EndingSmallFigureTask).x;
}

/* Starts a small figure of Umaro's scene: how long it walks, and the pictures it ends with. */
static void start_walker(u8 across, u16 frames, u16 at_rest)
{
    u16 task = EndingSmallFigureStart();

    EndingSmallFigureWalksAtOnce(task);
    wr8(menu_task_across + task, across);
    wr16(menu_task_counter + task, frames);
    wr16(menu_task_rest_animation + task, at_rest);
}

/*
 * @routine C3:EA7C EndingUmaroSmallFigures
 * WHAT IT DOES: Starts the four small figures that walk through Umaro's scene in a row.
 * HOW: 12 or 13 dots apart, each walking 20 frames longer than the one before it, from 420 to 480;
 * the lists of pictures for standing are six bytes apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingUmaroSmallFigures(void)
{
    start_walker(0x3A, 420, VER(0xF47F, 0xF42F));
    start_walker(0x2E, 440, VER(0xF485, 0xF435));
    start_walker(0x21, 460, VER(0xF48B, 0xF43B));
    start_walker(0x14, 480, VER(0xF491, 0xF441));
}

/*
 * @routine C3:EAF5 EndingSmallFigureWalksAtOnce
 * WHAT IT DOES: Lets a small figure begin with its walk.
 * HOW: State 5 of its task.
 * WAITS: no.
 * Entry: X is the task's slot. Exit: nothing.
 */
void EndingSmallFigureWalksAtOnce(u16 x)
{
    wr8(menu_task_state + x, 5);
}

/*
 * @routine C3:EC24 EndingEdgarFigureStart
 * WHAT IT DOES: Starts the task of the figure that crosses Edgar and Sabin's scene.
 * HOW: A task in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingEdgarFigureStart(void)
{
    (void)MenuTaskStart(2, at_EndingEdgarFigureTask);
}

/*
 * @routine C3:EC2D EndingRelmFiguresStart
 * WHAT IT DOES: Starts the task that puts the figures into Relm's scene.
 * HOW: A task in group 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingRelmFiguresStart(void)
{
    (void)MenuTaskStart(0, at_EndingRelmFiguresTask);
}

/*
 * @routine C3:EC36 EndingCyanFiguresStart
 * WHAT IT DOES: Starts the task that puts the figures into Cyan's scene.
 * HOW: A task in group 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCyanFiguresStart(void)
{
    (void)MenuTaskStart(0, at_EndingCyanFiguresTask);
}

/*
 * @routine C3:EC3F EndingRowFigureStart
 * WHAT IT DOES: Starts one figure of the rows in Relm's and Cyan's scenes.
 * HOW: A task in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 EndingRowFigureStart(void)
{
    return MenuTaskStart(2, at_EndingPlayOnceTask).x;
}
