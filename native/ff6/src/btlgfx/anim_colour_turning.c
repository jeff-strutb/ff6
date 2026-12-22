/* Battle animations: colours that go round in a row. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * Two parameters: how the row lies in its palette, first colour above and
 * number of colours below, then the palette's number above and below it how
 * many frames each step lasts. The shown colours and the kept ones turn alike.
 */
u8 colour_turn_frames[PALETTES];

/* The colours of the row the script names: the first, and how many. A row of one colour or of none has no turn. */
typedef struct Row { u8 first, count; } Row;

static Row script_row(void)
{
    enum { PALETTE_COLOURS = 16 };

    return (Row){
        .first = (u8)((anim_script[1] >> 4) * PALETTE_COLOURS + (anim_script[0] >> 4)),
        .count = anim_script[0] & 0x0F
    };
}

/*
 * @routine C1:F165 BattleGfxTurnColoursDown
 * WHAT IT DOES: Moves a row of colours one place down; the first becomes the last.
 */
static void BattleGfxTurnColoursDown(u16 *colours, Row row)
{
    u16 first = colours[row.first];

    if (row.count < 2) {
        return;
    }
    for (int i = 1; i < row.count; i++) {
        colours[row.first + i - 1] = colours[row.first + i];
    }
    colours[row.first + row.count - 1] = first;
}

/*
 * @routine C1:F1A7 BattleGfxTurnColoursUp
 * WHAT IT DOES: Moves a row of colours one place up; the last becomes the first.
 */
static void BattleGfxTurnColoursUp(u16 *colours, Row row)
{
    u16 last;

    if (row.count < 2) {
        return;
    }
    last = colours[row.first + row.count - 1];
    for (int i = row.count - 1; i > 0; i--) {
        colours[row.first + i] = colours[row.first + i - 1];
    }
    colours[row.first] = last;
}

/*
 * @routine C1:F1ED BattleGfxAnimTurnCounter
 * WHAT IT DOES: Tells whether a row of colours takes its step in this frame, and counts its frames.
 * HOW: Each palette has a counter, which starts again at the step. All that turn a palette in the same frame count it.
 */
static bool BattleGfxAnimTurnCounter(void)
{
    u8 *frames = &colour_turn_frames[anim_script[1] >> 4];
    bool step = *frames == 0;

    if (step) {
        *frames = anim_script[1] & 0x0F;
    }
    if (*frames != 0) {
        (*frames)--;
    }
    return step;
}

/*
 * @routine C1:F1F8 BattleGfxAnimTurnColoursUp
 * WHAT IT DOES: Script command: turns a row of colours one place up when it is time to.
 */
void BattleGfxAnimTurnColoursUp(void)
{
    if (BattleGfxAnimTurnCounter()) {
        BattleGfxTurnColoursUp(battle_colours, script_row());
        BattleGfxTurnColoursUp(battle_colours_kept, script_row());
    }
    anim_script++;
}

/*
 * @routine C1:F230 BattleGfxAnimTurnColoursDown
 * WHAT IT DOES: Script command: turns a row of colours one place down when it is time to.
 */
void BattleGfxAnimTurnColoursDown(void)
{
    if (BattleGfxAnimTurnCounter()) {
        BattleGfxTurnColoursDown(battle_colours, script_row());
        BattleGfxTurnColoursDown(battle_colours_kept, script_row());
    }
    anim_script++;
}
