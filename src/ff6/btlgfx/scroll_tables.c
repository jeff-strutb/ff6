/* The line by line scroll tables of the battle's layers, and the waves in them. */
#include "ff6.h"

enum {
    BLOCK_BYTES = 0x40,  /* 16 lines: two words each, across and down */
    WAVE_WORDS_MASK = 0x3F
};

/* A table's word from its unshifted copy plus the shift for the whole layer. */
static void shift_word(u32 to, u32 from, u32 shift)
{
    u16 v = rd16(from);

    wr16(to, v + rd16(shift));
}

/* Sets the second window's edges back, on all lines, from the clean window table. */
static void restore_second_window(void)
{
    for (u8 i = 0; i != 0x98; i += 4) {
        wr16(window_table_live + 2 + i, rd16(effect_window_lines + i));
        wr16(window_table_live + 154 + i, rd16(effect_window_lines + 152 + i));
        wr16(window_table_live + 306 + i, rd16(effect_window_lines + 304 + i));
        wr16(window_table_live + 458 + i, rd16(effect_window_lines + 456 + i));
    }
}

/* The scroll of the layer that shares its table with an animation: to $3A and $3C and
   into the table's first line. */
static void set_shared_scroll(u16 across, u32 down_place, u16 less)
{
    u16 down;

    wr16(battle_nmi_scratch_8, across);
    wr16(scroll_table_a, across);
    down = rd16(down_place) - less;
    wr16(battle_nmi_scratch_9, down);
    wr16(scroll_table_a + 2, down);
}

/* Ripples across and down, or down alone, along the lines of the background. */
static void write_background_wave(void)
{
    u8 step = (rd8(battle_clock) >> 1) & 0x3E;
    u8 background = rd8(battle_background_shown);
    u32 wave = background == 0x2E ? (wave_tables + 128) : (wave_tables + 64);
    bool down_alone = background == 0x2E || background == 0x37;
    u16 v;

    for (u8 line = 0; line != 0x80; line += 4) {
        v = rd16(wave + step);
        if (!down_alone) {
            wr16(scroll_table_b + line, v);
        }
        wr16(scroll_table_b + 2 + line, v);
        step = (step + 2) & WAVE_WORDS_MASK;
    }
}

/*
 * @routine C1:07EA BattleGfxUpdateScrollTables
 * WHAT IT DOES: Writes this frame's scrolling into the tables that HDMA sends line by
 * line: the shaking of the screen, an animation's place, and the wave some battle
 * backgrounds have.
 * HOW: Only the first 32 or 64 lines of each table are written here, from unshifted
 * copies. The shake at $64B0 moves the background, unless $62C1 holds it; the
 * layer an animation is drawn on takes the animation's place at $64B4 instead, unless
 * $62A9 says that it shakes too. Scroll table 6 has 32 such lines and table 8 has 64.
 * With $6283 set the background gets a wave from the sine tables in place of the shake,
 * moving on with the frame counter. $6197 asks for the second window's edges to be
 * set back first, from the clean table at $9A1F.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into $0045. Exit: nothing.
 */
void BattleGfxUpdateScrollTables(u16 a)
{
    u8 table;

    wr16(battle_nmi_scratch_13, W(HI(a), rd8(background_wave_on)));
    if (rd16(window_restore_asked) != 0) {
        wr16(window_restore_asked, 0);
        restore_second_window();
    }

    wr16(battle_nmi_scratch_5, 0);
    table = rd8(scroll_table_choice) & 0x7F;
    if (table == 6) {
        inc8(battle_nmi_scratch_5);
    } else if (table == 8) {
        wr8(battle_nmi_scratch_5 + 1, 0x80);
    }

    wr16(battle_nmi_scratch_6, rd16(shake_across));
    wr16(battle_nmi_scratch_7, rd16(shake_down));
    if ((rd16(scroll_table_choice) & 0x007F) != 0) {
        if ((rd16(layer1_shakes_along) & 0x00FF) != 0) {
            set_shared_scroll(rd16(shake_across), shake_down, 0);
        } else {
            set_shared_scroll(rd16(animation_a_scroll_x), animation_a_scroll_y, 1);
        }
    }
    if ((rd16(background_shake_off) & 0x00FF) != 0) {
        wr16(battle_nmi_scratch_6, 0);
        wr16(battle_nmi_scratch_7, 0);
    }

    for (u8 i = 0; i != BLOCK_BYTES; i += 4) {
        u16 size = rd16(battle_nmi_scratch_5);

        if (size != 0) {
            shift_word(scroll_table_a + i, layer1_line_shifts + i, battle_nmi_scratch_8);
            shift_word(scroll_table_a + 2 + i, layer1_line_shifts + 2 + i, battle_nmi_scratch_9);
            shift_word(scroll_table_a + 64 + i, layer1_line_shifts + 64 + i, battle_nmi_scratch_8);
            shift_word(scroll_table_a + 66 + i, layer1_line_shifts + 66 + i, battle_nmi_scratch_9);
        }
        if ((size & 0x8000) != 0) {
            shift_word(fall_speeds + i, layer1_line_shifts + 128 + i, battle_nmi_scratch_8);
            shift_word(fall_speeds + 2 + i, layer1_line_shifts + 130 + i, battle_nmi_scratch_9);
            shift_word(fall_speeds + 64 + i, layer1_line_shifts + 192 + i, battle_nmi_scratch_8);
            shift_word(fall_speeds + 66 + i, layer1_line_shifts + 194 + i, battle_nmi_scratch_9);
        }
        if (rd16(battle_nmi_scratch_13) == 0) {
            shift_word(scroll_table_b + i, layer2_line_shifts + i, battle_nmi_scratch_6);
            shift_word(scroll_table_b + 2 + i, layer2_line_shifts + 2 + i, battle_nmi_scratch_7);
            shift_word(scroll_table_b + 64 + i, layer2_line_shifts + 64 + i, battle_nmi_scratch_6);
            shift_word(scroll_table_b + 66 + i, layer2_line_shifts + 66 + i, battle_nmi_scratch_7);
        }
    }

    if (rd8(battle_nmi_scratch_13) != 0) {
        write_background_wave();
    }
}

/*
 * @routine C1:0D5C BattleGfxMakeWaveTables
 * WHAT IT DOES: Makes the eight sine waves the display uses for ripples, heights 0 to 14
 * in steps of 2.
 * HOW: 32 words each, one after the other from $E7BF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxMakeWaveTables(void)
{
    enum { WAVE_BYTES = 0x40, WAVES = 8 };
    u16 to = PTR(wave_tables);

    wr8(display_scratch_11, 0);
    for (u8 i = 0; i != WAVES; i++) {
        BattleGfxMakeWaveTable(to);
        wr8(display_scratch_11, rd8(display_scratch_11) + 2);
        to += WAVE_BYTES;
    }
}

/*
 * @routine C1:0D7D BattleGfxMakeWaveTable
 * WHAT IT DOES: Makes one full sine wave of 32 words.
 * HOW: The circle has 256 parts of two bytes each in the sine table. The wave starts a
 * quarter of the way round, at part 64, and goes on by 8 parts (16 bytes) for each of
 * the 64 bytes' words, which follow each other.
 * WAITS: no.
 * Entry: X where the table goes in bank $7E, $0024 the height. Exit: nothing.
 */
void BattleGfxMakeWaveTable(u16 x)
{
    wr8(display_scratch_6, 0x10);
    wr8(display_scratch_7, 0x40);
    wr8(display_scratch_7 + 1, 0);
    wr8(display_scratch_10, 0);
    BattleGfxWriteWave(0x40, x);
}

/*
 * @routine C1:0D8B BattleGfxMakeWaveInPairs
 * WHAT IT DOES: Makes a sine wave in every other word of a scroll table.
 * HOW: Sets the flag for steps of four bytes and goes on in the common part.
 * WAITS: no.
 * Entry: A the angle it starts at, X where it goes in bank $7E, $001A the angle's step,
 * $001C the table's size in bytes, $0024 the height. Exit: nothing.
 */
void BattleGfxMakeWaveInPairs(u8 a, u16 x)
{
    wr8(display_scratch_10, 1);
    BattleGfxWriteWave(a, x);
}

/*
 * @routine C1:0D91 BattleGfxWriteWave
 * WHAT IT DOES: Writes a sine wave into a table in bank $7E.
 * HOW: Each word is the sine of the angle at $0016 times the height, less 2. $0022 says
 * whether the words follow each other or every other one is skipped; the sine routine
 * uses $0022 itself, so it is read once at the start. The place in the table loses its
 * high byte at each call, so the size at $001C must not pass 256.
 * WAITS: no.
 * Entry: A the angle it starts at, X where it goes, $001A the angle's step, $001C the
 * size in bytes, $0022 the flag, $0024 the height. Exit: nothing.
 */
void BattleGfxWriteWave(u8 a, u16 x)
{
    u16 at = 0;
    u16 value, step;

    wr8(display_scratch_4, a);
    wr16(display_scratch_1, x);
    wr8(display_scratch_2, 0x7E);
    wr8(display_scratch_6 + 1, 0);
    wr16(display_scratch_4, rd8(display_scratch_4) << 1);
    step = (rd16(display_scratch_10) & 1) != 0 ? 4 : 2;
    do {
        value = BattleGfxSineTimesByteForWaves() - 2;
        at = LO(at);
        wr16(rd24(display_scratch_1) + at, value);
        wr16(display_scratch_4, rd16(display_scratch_4) + rd16(display_scratch_6));
        at += step;
    } while (at != rd16(display_scratch_7));
}

/*
 * @routine C1:0F00 BattleGfxFillScrollDown
 * WHAT IT DOES: Sets the scrolling down of a whole scroll table to -1, its rest.
 * HOW: The second word of each of the 151 lines from $43F5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFillScrollDown(void)
{
    for (u16 i = 0; i != 0x025C; i += 4) {
        wr16(scroll_table_a + 2 + i, 0xFFFF);
    }
}
