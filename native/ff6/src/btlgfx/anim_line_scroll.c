/* Battle animations: scrolls with a value for every line of the battle's picture. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "data/world_rides_tables.h"

/* The scroll that puts a layer's picture in its place, down. */
static s16 place_down(const LayerPicture *picture)
{
    return (s16)(picture->middle_y - picture->at_y);
}

/*
 * @routine C1:CB40 BattleGfxAnimLevelLayerB
 * @routine C2:DD53 BattleGfxLevelLayerBLines
 * WHAT IT DOES: Script command: gives the first 32 lines of layer 3 the scroll that puts its picture in place, down.
 */
void BattleGfxAnimLevelLayerB(void)
{
    for (int line = 0; line < WAVE_LINES; line++) {
        layer_3_lines[line].y = place_down(&layer_3_picture);
    }
}

/* Lets every line stream past from a random start: some lines slow, the rest four times as fast. `way` is 1 or -1. */
static void stream_lines(LineScroll *lines, int way)
{
    enum { SLOW = 2, FAST = 8 };        /* dots a frame */

    for (unsigned line = 0; line < BATTLE_PICTURE_LINES; line++) {
        u8 chance = random_table[line + 1];
        int speed = way * (chance >= 0x80 ? FAST : SLOW);

        lines[line].x = (s16)(random_table[line] + 256 * chance - speed * battle_frames);
    }
}

/*
 * @routine C1:CD25 BattleGfxAnimStreamLayerA
 * WHAT IT DOES: Script command: breaks layer 1 into lines that stream past sideways, as wind or speed does. The way the
 * animation faces says which way.
 */
void BattleGfxAnimStreamLayerA(void)
{
    stream_lines(layer_1_lines, anim_slot->facing != 0 ? 1 : -1);
}

/*
 * @routine C1:CE97 BattleGfxAnimStreamLayerB
 * WHAT IT DOES: Script command: breaks layer 3 into lines that stream past sideways.
 * HOW: With the parameter 0 the way goes by the animation's facing, as for layer 1; else it is always the same.
 */
void BattleGfxAnimStreamLayerB(void)
{
    bool one_way = anim_script[1] != 0;

    stream_lines(layer_3_lines, one_way || anim_slot->facing != 0 ? 1 : -1);
    anim_script++;
}

/* The line where the smeared part of layer 1 begins or ends. */
static u8 smear_edge_line;              /* $E9D0 */

/* Gives layer 1's lines its own scroll. Those above `upper_end` all show the picture's line that is there, and those
   from `lower_begin` on the line that is there. */
static void smear_lines(int upper_end, int lower_begin)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        int shift = 0;

        if (line < upper_end) {
            shift = upper_end - line;
        } else if (line > lower_begin) {
            shift = lower_begin - line;
        }
        layer_1_lines[line] = (LineScroll){ animation_scroll_x, (s16)(animation_scroll_y + shift) };
    }
}

/*
 * @routine C1:CD6F BattleGfxAnimSmearDown
 * WHAT IT DOES: Script command: draws layer 1's picture out downward, a line further each frame.
 * HOW: The parameter 0 begins it; anything else does a frame. From the edge on all lines show the same line of the
 * picture.
 */
void BattleGfxAnimSmearDown(void)
{
    if (anim_script[1] == 0) {
        smear_edge_line = 1;
    } else {
        smear_lines(0, smear_edge_line);
        if (smear_edge_line < BATTLE_PICTURE_LINES) {
            smear_edge_line++;
        }
    }
    anim_script++;
}

/*
 * @routine C1:D008 BattleGfxAnimSmearUp
 * WHAT IT DOES: Script command: rolls layer 1's picture out from the top, the smeared part a line shorter each frame.
 * HOW: The parameter 0 begins it; anything else does a frame. Above the edge all lines show the line at the edge.
 */
void BattleGfxAnimSmearUp(void)
{
    enum { FIRST_EDGE = 128 };

    if (anim_script[1] == 0) {
        smear_edge_line = FIRST_EDGE;
    } else {
        smear_lines(smear_edge_line, BATTLE_PICTURE_LINES);
        if (smear_edge_line > 0) {
            smear_edge_line--;
        }
    }
    anim_script++;
}

static void clear_lines(LineScroll *lines)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        lines[line] = (LineScroll){ 0, 0 };
    }
}

/*
 * @routine C1:D498 BattleGfxAnimClearScrollB
 * WHAT IT DOES: Script command: sets the scroll of all the picture's lines of layer 3 to 0.
 */
void BattleGfxAnimClearScrollB(void)
{
    clear_lines(layer_3_lines);
}

/*
 * @routine C1:D4AA BattleGfxAnimClearScrollA
 * WHAT IT DOES: Script command: sets the scroll of all the picture's lines of layer 1 to 0.
 */
void BattleGfxAnimClearScrollA(void)
{
    clear_lines(layer_1_lines);
}

/* Moves a layer's picture down by a dot on every line. */
static void sink_lines(LineScroll *lines)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        lines[line].y--;
    }
}

/*
 * @routine C1:D4BB BattleGfxAnimSinkLayerA
 * WHAT IT DOES: Script command: moves layer 1's picture down by a dot.
 */
void BattleGfxAnimSinkLayerA(void)
{
    sink_lines(layer_1_lines);
}

/*
 * @routine C1:D568 BattleGfxAnimSinkLayerB
 * WHAT IT DOES: Script command: moves layer 3's picture down by a dot.
 */
void BattleGfxAnimSinkLayerB(void)
{
    sink_lines(layer_3_lines);
}

/*
 * Bends a layer down the screen, each line of its picture held for as many lines
 * as the table says: longer and longer toward the middle, and then shorter again.
 * The scroll falls by one with each line, which holds the picture's line, and by
 * one more where the next one begins.
 */
static void bend_lines(LineScroll *lines, s16 scroll)
{
    enum { MIDDLE = BATTLE_PICTURE_LINES / 2 };
    int step = 0;
    int held = 0;

    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        lines[line].y = scroll--;
        held++;
        if (line == MIDDLE - 1) {       /* the lower half begins with the count the upper one ends with */
            held = 0;
            scroll--;
        } else if (held == bend_line_counts[step]) {
            held = 0;
            scroll--;
            step += line < MIDDLE ? 1 : -1;
        }
    }
}

/*
 * @routine C1:D4EF BattleGfxAnimBendLayerA
 * WHAT IT DOES: Script command: bends layer 1's picture down the screen, lines being held longest in the middle.
 */
void BattleGfxAnimBendLayerA(void)
{
    bend_lines(layer_1_lines, place_down(&layer_1_picture));
}

/*
 * @routine C1:D59C BattleGfxAnimBendLayerB
 * WHAT IT DOES: Script command: bends layer 3's picture down the screen, lines being held longest in the middle.
 */
void BattleGfxAnimBendLayerB(void)
{
    bend_lines(layer_3_lines, place_down(&layer_3_picture));
}

/*
 * @routine C1:D5F9 BattleGfxAnimRoundLayerB
 * WHAT IT DOES: Script command: bends layer 3 sideways along a circle.
 * HOW: Has a round window made in the middle of the picture and takes each line's left edge as the line's scroll. The
 * window stays there.
 */
void BattleGfxAnimRoundLayerB(void)
{
    enum { SIZE = 76, MIDDLE_X = 128, MIDDLE_Y = 76, WHERE_SHUT = 255 };
    WindowShape kept = effect_window_shape;

    round_window.size = SIZE;
    round_window.middle_x = MIDDLE_X;
    round_window.middle_y = MIDDLE_Y;
    effect_window_shape = WINDOW_CIRCLE;
    BattleGfxRoundWindow();
    effect_window_shape = kept;
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        LineEdges edges = window_lines_clean[line].effect;

        layer_3_lines[line].x = edges.left > edges.right ? WHERE_SHUT : edges.left;
    }
}
