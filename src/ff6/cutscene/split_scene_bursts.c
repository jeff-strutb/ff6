/* The flashes and the running crack of the scene in which a body breaks in two. */
#include "ff6.h"

/*
 * @routine F0:6E8A CutsceneCrackTask
 * WHAT IT DOES: The task that lets a crack run across the body, as a row of flashes.
 * HOW: Goes to the part for the task's state.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true to go on, false when it is over.
 */
bool CutsceneCrackTask(u16 a)
{
    return CutsceneCrackStateTable(a);
}

/*
 * @routine F0:6E92 CutsceneCrackBegin
 * WHAT IT DOES: The crack task's first call: takes the next state and does that state's work at once.
 * HOW: Counts the state up and runs on into the next part.
 * WAITS: no.
 * Entry: the task at $1D. Exit: as CutsceneCrackRun.
 */
bool CutsceneCrackBegin(void)
{
    (void)inc8(cutscene_task_state + rd16(cutscene_task_now));
    return CutsceneCrackRun();
}

/*
 * @routine F0:6E97 CutsceneCrackRun
 * WHAT IT DOES: Puts up a new flash each 16 frames, one after the other along the crack. After the
 * tenth the halves take on their glowing colours and the task is over.
 * HOW: $3600 counts the frames, $3900 is the place in the table of x and y pairs at F0:6EE9. Each
 * flash is a task that only shows its pictures, in the front group. The tenth is put up too
 * before the end is seen.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true to go on, false when the task is over.
 */
bool CutsceneCrackRun(void)
{
    enum {
        FRAMES_BETWEEN = 0x10,
        PLACES_BYTES = 0x14,
        FLASH_PICTURES = VER(0x7119, 0x70A5),
        HALVES_COLOURS = 0x3180,
        GLOWING = VER(0x719D, 0x7129)
    };
    u16 task = rd16(cutscene_task_now);

    if (rd8(cutscene_task_wait + task) == 0) {
        u16 place = rd16(cutscene_task_work + task);
        u16 flash = CutsceneTaskStart(0, at_CutscenePictureTask).x;

        wr16(cutscene_task_list + flash, FLASH_PICTURES);
        wr8(cutscene_task_x + 1 + flash, rd8(cutscene_crack_places + place));
        place = (u16)(place + 1);
        wr8(cutscene_task_y + 1 + flash, rd8(cutscene_crack_places + place));
        place = (u16)(place + 1);
        if (place == PLACES_BYTES) {
            CutscenePaletteCopy(HALVES_COLOURS, GLOWING);
            return false;
        }
        task = rd16(cutscene_task_now);
        wr16(cutscene_task_work + task, place);
        wr8(cutscene_task_wait + task, FRAMES_BETWEEN);
    }
    task = rd16(cutscene_task_now);
    (void)dec8(cutscene_task_wait + task);
    return true;
}

/*
 * @routine F0:6F4C CutsceneBurstOnCrack
 * WHAT IT DOES: One time in 32 puts a large flash at one of four places on the line of the crack.
 * HOW: Two random numbers: whether, and which pair of x and y at F0:6F7B.
 * WAITS: no.
 * Entry: carry goes into the first random number. Exit: nothing.
 */
void CutsceneBurstOnCrack(bool c)
{
    enum { FLASH_PICTURES = VER(0x70F6, 0x7082) };
    struct r_a16_c chance = CutsceneSplitRandom(c);

    if ((chance.a & 0x1F) == 0) {
        struct r_x16_c flash = CutsceneTaskStart(0, at_CutsceneFlashTask);
        u16 place;

        wr16(cutscene_task_list + flash.x, FLASH_PICTURES);
        place = (u16)((CutsceneSplitRandom(flash.c).a & 0x03) << 1);
        wr8(cutscene_task_x + 1 + flash.x, rd8(cutscene_burst_places + place));
        wr8(cutscene_task_y + 1 + flash.x, rd8(cutscene_burst_places + 1 + place));
    }
}

/*
 * @routine F0:6F83 CutsceneSplitRandom
 * WHAT IT DOES: Gives a random byte.
 * HOW: Counts $34 up as the place in the ROM's table of 256 random bytes. The byte there goes to $35
 * and is the place of a second one; both are added, with whatever carry came in.
 * WAITS: no.
 * Entry: carry is added in. Exit: A is the byte, high byte 0; carry from the sum.
 */
struct r_a16_c CutsceneSplitRandom(bool c)
{
    u8 place;
    u8 first;
    u8 second;
    u8 sum;

    (void)inc8(cutscene_random_count);
    place = rd8(cutscene_random_count);
    first = rd8(random_table + place);
    wr8(cutscene_random_first, first);
    second = rd8(random_table + first);
    sum = add8(second, rd8(cutscene_random_first), &c);
    return (struct r_a16_c){ sum, c };
}

/* A random place on a line: `least` and up to `spread` more, plus the random number's carry. */
static u8 random_place(u8 spread, u8 least, bool *c)
{
    struct r_a16_c random = CutsceneSplitRandom(*c);

    *c = random.c;
    return add8(LO(random.a) & spread, least, c);
}

/* Starts a flash with these pictures somewhere in a square; hands on the carry, which ends as 0. */
static bool scatter_flash(u16 pictures, u8 spread)
{
    enum { LEFT = 0x68, TOP = 0x98 };
    struct r_x16_c flash = CutsceneTaskStart(0, at_CutsceneFlashTask);
    bool c = flash.c;

    wr16(cutscene_task_list + flash.x, pictures);
    wr8(cutscene_task_x + 1 + flash.x, random_place(spread, LEFT, &c));
    wr8(cutscene_task_y + 1 + flash.x, random_place(spread, TOP, &c));
    return c;
}

/*
 * @routine F0:6F97 CutsceneBurstAnywhere
 * WHAT IT DOES: One time in 8 puts a small flash somewhere on the body.
 * HOW: A random place in a square of 64 dots whose corner is at $68, $98; the random numbers'
 * carry can add one more.
 * WAITS: no.
 * Entry: carry goes into the first random number. Exit: carry as the last sum leaves it.
 */
bool CutsceneBurstAnywhere(bool c)
{
    struct r_a16_c chance = CutsceneSplitRandom(c);

    if ((chance.a & 0x07) != 0) {
        return chance.c;
    }
    return scatter_flash(VER(0x70DA, 0x7066), 0x3F);
}

/*
 * @routine F0:6FC9 CutsceneBurstMiddle
 * WHAT IT DOES: One time in 16 puts a flash of a third kind in a smaller square. Nothing calls it.
 * HOW: As CutsceneBurstAnywhere, with a square of 32 dots.
 * WAITS: no.
 * Entry: carry goes into the first random number. Exit: nothing.
 */
void CutsceneBurstMiddle(bool c)
{
    if ((CutsceneSplitRandom(c).a & 0x0F) == 0) {
        (void)scatter_flash(VER(0x7142, 0x70CE), 0x1F);
    }
}

/*
 * @routine F0:705A CutsceneFlashTask
 * WHAT IT DOES: The task of a flash that goes through its pictures once.
 * HOW: Goes to the part for the task's state.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true to go on, false when it is over.
 */
bool CutsceneFlashTask(u16 a)
{
    return CutsceneFlashStateTable(a);
}

/*
 * @routine F0:7062 CutsceneFlashBegin
 * WHAT IT DOES: A flash's first call: starts its pictures and shows the first.
 * HOW: Counts the state up, then runs on into the next part.
 * WAITS: no.
 * Entry: the task at $1D. Exit: as CutsceneFlashShow.
 */
bool CutsceneFlashBegin(void)
{
    u16 task = rd16(cutscene_task_now);

    (void)inc8(cutscene_task_state + task);
    CutscenePicturesBegin(task);
    return CutsceneFlashShow();
}

/*
 * @routine F0:706A CutsceneFlashShow
 * WHAT IT DOES: Draws the flash for this frame; at the end of its pictures it is over.
 * HOW: The frame counter $FE is the mark at the end of the list.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true to go on, false when the task is over.
 */
bool CutsceneFlashShow(void)
{
    enum { LIST_OVER = 0xFE };

    if (rd8(task_list_frames + rd16(cutscene_task_now)) == LIST_OVER) {
        return false;
    }
    CutsceneTaskDraw();
    return true;
}
