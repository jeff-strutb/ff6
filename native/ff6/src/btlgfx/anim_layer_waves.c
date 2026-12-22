/* Battle animations: waves running through the lines of the layers. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * Each layer has two waves, one that moves its lines sideways and one that moves
 * them up and down. A wave has a height, which picks one of the wave tables, a
 * place in that table to start from, and a speed, by which the place moves on each
 * time the script asks.
 */
typedef struct Wave { u8 height, start, speed; } Wave;
static struct LayerWaves { Wave across, down; } layer_waves[3];         /* $6095 to $60A6 */

/* In the scripts' parameters. */
enum { WAVE_DOWN = 0x80, WAVE_ACROSS = 0x40 };

/* WHAT IT DOES: Puts the layers' waves at rest and lets no row of colours wait for its turn: an animation begins. */
void BattleGfxAnimWavesStop(void)
{
    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        layer_waves[layer] = (struct LayerWaves){ 0 };
    }
    for (int palette = 0; palette < PALETTES; palette++) {
        colour_turn_frames[palette] = 0;
    }
}

/*
 * @routine C1:EF47 BattleGfxAnimWriteWave
 * @routine C1:EF7D BattleGfxAnimWriteWaveWithScroll
 * WHAT IT DOES: Writes one turn of a wave into the 32 lines a layer repeats, across or down, with a scroll added, and
 * moves the wave on.
 */
static void BattleGfxAnimWriteWave(Wave *wave, LineScroll *lines, bool down, int scroll)
{
    const s16 *table = wave_tables[wave->height / 2 % WAVES];

    for (unsigned line = 0; line < WAVE_LINES; line++) {
        s16 value = (s16)(table[(wave->start + line) % WAVE_LINES] + scroll);

        if (down) {
            lines[line].y = value;
        } else {
            lines[line].x = value;
        }
    }
    wave->start += wave->speed;
}

/*
 * @routine C1:ED99 BattleGfxAnimRunWaves
 * WHAT IT DOES: Script command: writes the layers' waves into their lines and moves them on by one step.
 * HOW: The parameter's bits 2, 1 and 0 name layers 1, 2 and 3, bit 7 the waves down and bit 6 the waves across. Layer
 * 3's lines are whole scrolls, so its own scroll is added to the wave; the other two get theirs when the frame is
 * shown.
 */
void BattleGfxAnimRunWaves(void)
{
    enum { ON_LAYER_1 = 0x04 };
    LineScroll *const lines[] = { layer_1_line_shifts, layer_2_line_shifts, layer_3_lines };
    u8 what = anim_script[0];

    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        int across = 0;
        int down = 0;

        if ((what & (ON_LAYER_1 >> layer)) == 0) {
            continue;
        }
        if (layer == LAYER_3) {
            across = layer_3_picture.middle_x - layer_3_picture.at_x;
            down = layer_3_picture.middle_y - layer_3_picture.at_y;
        }
        if ((what & WAVE_DOWN) != 0) {
            BattleGfxAnimWriteWave(&layer_waves[layer].down, lines[layer], true, down);
        }
        if ((what & WAVE_ACROSS) != 0) {
            BattleGfxAnimWriteWave(&layer_waves[layer].across, lines[layer], false, across);
        }
    }
}

/*
 * @routine C1:EEAF BattleGfxAnimSetWaves
 * WHAT IT DOES: Script command: chooses the height and the speed of the layers' waves.
 * HOW: First parameter: bits 7, 6 and 5 for layers 1, 2 and 3, the speed in the low five. Second: bit 7 for the wave
 * down, bit 6 for the one across, the height in the low six.
 */
void BattleGfxAnimSetWaves(void)
{
    enum { ON_LAYER_1 = 0x80, SPEED = 0x1F, HEIGHT = 0x3F };
    u8 speed = anim_script[0] & SPEED;
    u8 height = anim_script[1] & HEIGHT;

    for (int layer = LAYER_1; layer <= LAYER_3; layer++) {
        if ((anim_script[0] & (ON_LAYER_1 >> layer)) == 0) {
            continue;
        }
        if ((anim_script[1] & WAVE_DOWN) != 0) {
            layer_waves[layer].down.height = height;
            layer_waves[layer].down.speed = speed;
        }
        if ((anim_script[1] & WAVE_ACROSS) != 0) {
            layer_waves[layer].across.height = height;
            layer_waves[layer].across.speed = speed;
        }
    }
    anim_script++;
}

/*
 * @routine C1:EFB6 BattleGfxAnimChooseScrollTable
 * WHAT IT DOES: Script command: chooses by which of its lines one of the layers is drawn.
 * HOW: The parameter's top two bits are the layer, 0 to 2 (3 counts as 2), the rest the row of scroll_patterns.
 */
void BattleGfxAnimChooseScrollTable(void)
{
    enum { PATTERN = 0x3F };
    int layer = anim_script[0] >> 6;

    scroll_choice[layer > LAYER_3 ? LAYER_3 : layer] = anim_script[0] & PATTERN;
}
