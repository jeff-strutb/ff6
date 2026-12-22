/* The scrolls of the battle's layers line by line, and the waves in them. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

LineScroll layer_1_lines[SCREEN_LINES], layer_3_lines[SCREEN_LINES];
LineScroll layer_1_line_shifts[64], layer_2_line_shifts[WAVE_LINES];
bool background_wave_on, layer_1_shakes_along;
s16 wave_tables[WAVES][WAVE_LINES];
s16 swirl_wave[SWIRL_LINES];

/* Lines of a layer from its scroll and the shift each of them has. */
static void shift_lines(LineScroll *lines, const LineScroll *shifts, unsigned count, LineScroll scroll)
{
    for (unsigned line = 0; line < count; line++) {
        lines[line].x = (s16)(shifts[line].x + scroll.x);
        lines[line].y = (s16)(shifts[line].y + scroll.y);
    }
}

/* Ripples across and down, or down alone, along the lines of the background. They run on by a line every fourth
   frame. */
static void write_background_wave(void)
{
    enum { DEEP_RIPPLES = 0x2E, RIPPLES_DOWN = 0x37 };  /* backgrounds that ripple in a way of their own */
    enum { HEIGHT_2 = 1, HEIGHT_4 = 2 };        /* wave tables */
    const s16 *wave = wave_tables[battle_background_shown == DEEP_RIPPLES ? HEIGHT_4 : HEIGHT_2];
    bool down_alone = battle_background_shown == DEEP_RIPPLES || battle_background_shown == RIPPLES_DOWN;

    for (unsigned line = 0; line < WAVE_LINES; line++) {
        s16 shift = wave[(battle_frames / 4 + line) % WAVE_LINES];

        if (!down_alone) {
            layer_2_lines[line].x = shift;
        }
        layer_2_lines[line].y = shift;
    }
}

/*
 * @routine C1:07EA BattleGfxUpdateScrollTables
 * WHAT IT DOES: Works out this frame's scrolls: the shaking of the screen, an animation's place, and the wave some
 * battle backgrounds have. Takes over the effect's window where that was asked for.
 * HOW: Only the first lines of each layer are written, those the usual patterns repeat. The shake moves the
 * background; layer 1 takes the place of the animation on it instead, unless it is to shake along. A background that
 * ripples does not shake.
 */
void BattleGfxUpdateScrollTables(void)
{
    enum { WINDOW_LINES = 152 };        /* the picture and the line below it */
    LineScroll shake = { shake_across, shake_down };

    if (window_restore_asked) {
        window_restore_asked = false;
        for (int line = 0; line < WINDOW_LINES; line++) {
            window_lines[line].effect = window_lines_clean[line].effect;
        }
    }

    if (scroll_choice[LAYER_1] != SCROLL_1_ALL_LINES) {
        LineScroll scroll = { animation_scroll_x, (s16)(animation_scroll_y - 1) };

        if (layer_1_shakes_along) {
            scroll = shake;
        }
        layer_1_lines[0] = scroll;
        if (scroll_choice[LAYER_1] == SCROLL_1_32_LINES) {
            shift_lines(layer_1_lines, layer_1_line_shifts, 32, scroll);
        } else if (scroll_choice[LAYER_1] == SCROLL_1_64_LINES) {
            shift_lines(layer_1_lines, layer_1_line_shifts, 64, scroll);
        }
    }

    if (background_wave_on) {
        write_background_wave();
    } else {
        shift_lines(layer_2_lines, layer_2_line_shifts, WAVE_LINES, shake);
    }
}

/* One full wave. It swings about -2, not about 0. */
static void write_wave(s16 *wave, unsigned lines, u8 first_angle, u8 height)
{
    enum { TURN = 256, REST = -2 };

    for (unsigned line = 0; line < lines; line++) {
        wave[line] = (s16)(BattleGfxSineTimes((u8)(first_angle + line * TURN / lines), height) + REST);
    }
}

/*
 * @routine C1:0D5C BattleGfxMakeWaveTables
 * @routine C1:0D7D BattleGfxMakeWaveTable
 * @routine C1:0D91 BattleGfxWriteWave
 * WHAT IT DOES: Makes the eight waves the display uses for ripples, heights 0 to 14 in steps of 2. They begin at their
 * highest line.
 */
void BattleGfxMakeWaveTables(void)
{
    enum { QUARTER = 0x40 };

    for (u8 wave = 0; wave < WAVES; wave++) {
        write_wave(wave_tables[wave], WAVE_LINES, QUARTER, wave * 2);
    }
}

/*
 * @routine C1:0D8B BattleGfxMakeWaveInPairs
 * WHAT IT DOES: Makes the wave that layer 1's lines are bent in while a picture swirls: one turn over 64 lines.
 */
void BattleGfxMakeWaveInPairs(u8 height)
{
    write_wave(swirl_wave, SWIRL_LINES, 0, height);
}

/*
 * @routine C1:0F00 BattleGfxFillScrollDown
 * WHAT IT DOES: Sets the scroll down of all the picture's lines of layer 1 to -1, its rest.
 */
void BattleGfxFillScrollDown(void)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        layer_1_lines[line].y = -1;
    }
}
