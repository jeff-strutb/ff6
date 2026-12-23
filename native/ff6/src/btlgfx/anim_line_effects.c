/* Battle animations: lines that fall away, and a shutter. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "data/world_rides_tables.h"

/* The lines that can fall: how long each still waits, and how fast it goes. */
enum { FALLING_LINES = 32 };
static struct {
    u8 delay;                           /* $44F5 */
    s16 speed;                          /* $4475 */
} falling_lines[FALLING_LINES];

/*
 * @routine C1:CD00 BattleGfxAnimFallClear
 * @routine C2:BC81 BattleGfxFallClear
 * WHAT IT DOES: Script command: puts the lines that can fall at rest.
 */
void BattleGfxAnimFallClear(void)
{
    for (int line = 0; line < FALLING_LINES; line++) {
        falling_lines[line].delay = 0;
        falling_lines[line].speed = 0;
        layer_1_line_shifts[line] = (LineScroll){ 0, 0 };
    }
}

/*
 * @routine C1:CD05 BattleGfxAnimFallStart
 * @routine C2:BC99 BattleGfxFallDelays
 * WHAT IT DOES: Script command: gives each line its own delay before it falls, 0 to 31 frames, the same ones every
 * time.
 */
void BattleGfxAnimFallStart(void)
{
    enum { NUMBERS_APART = 4, LONGEST = 0x1F };

    for (int line = 0; line < FALLING_LINES; line++) {
        falling_lines[line].delay = random_table[line * NUMBERS_APART] & LONGEST;
        falling_lines[line].speed = 0;
    }
}

/*
 * @routine C1:CD0A BattleGfxAnimFallStep
 * @routine C2:BCB7 BattleGfxFallStep
 * WHAT IT DOES: Script command: one frame of the falling lines.
 * HOW: A line whose delay is over is shifted sideways, 8 dots a frame faster each frame.
 */
void BattleGfxAnimFallStep(void)
{
    enum { FASTER = 8 };

    for (int line = 0; line < FALLING_LINES; line++) {
        if (falling_lines[line].delay != 0) {
            falling_lines[line].delay--;
        } else {
            falling_lines[line].speed -= FASTER;
            layer_1_line_shifts[line].x += falling_lines[line].speed;
        }
    }
}

/*
 * @routine C1:CD0F BattleGfxAnimOpenShutter
 * @routine C2:BCE3 BattleGfxShutter
 * WHAT IT DOES: Script command: leaves a band of the picture open and shuts the lines above and below it.
 * HOW: The parameter is how many lines are shut at the top and as many at the bottom, 0 for none.
 */
void BattleGfxAnimOpenShutter(void)
{
    enum { LINES = 152 };               /* the picture and the line below it */
    int shut = anim_script[1];

    for (int line = 0; line < SCREEN_LINES; line++) {       /* what goes on below is as the lowest line */
        bool open = line >= shut && (line < LINES - shut || shut == 0);

        window_lines_clean[line].effect = open ? EDGES_OPEN : EDGES_SHUT;
    }
    window_restore_asked = true;
    anim_script++;
}
