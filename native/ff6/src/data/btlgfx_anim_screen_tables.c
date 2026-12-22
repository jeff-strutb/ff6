/* btlgfx_anim_screen_tables.c: the tables of btlgfx_anim_screen, bound to their sections. */
#include "data/btlgfx_anim_screen_tables.h"

const u8 (*scroll_patterns)[SCREEN_LINES];
const u8 *bend_line_counts;
const u8 *colour_wave_strengths;
const LightParts (*colour_wave_colours)[LIGHT_COLOURS];
const u8 (*line_angles)[MEASURE_STEPS];
const u16 (*line_distances)[MEASURE_STEPS];
const s16 *sine_words;
const u8 *random_anim_palettes;
const u8 *random_palette_numbers;
const u16 (*animation_colours)[COLOURS_A_SET];
const u16 (*enemy_palette_colours)[COLOURS_A_SET];
const u16 (*running_enemy_palettes)[16];

void data_bind_btlgfx_anim_screen(void)
{
    DATA_BIND(scroll_patterns, "scroll_patterns", SCROLL_PATTERNS);
    DATA_BIND(bend_line_counts, "bend_line_counts", BEND_STEPS);
    DATA_BIND(colour_wave_strengths, "colour_wave_strengths", LIGHT_WAVE_LINES);
    DATA_BIND(colour_wave_colours, "colour_wave_colours", 2);
    DATA_BIND(line_angles, "line_angles", MEASURE_STEPS);
    DATA_BIND(line_distances, "line_distances", MEASURE_STEPS);
    DATA_BIND(sine_words, "sine_words", 256);
    DATA_BIND(random_anim_palettes, "random_anim_palettes", RANDOM_PALETTES);
    DATA_BIND(random_palette_numbers, "random_palette_numbers", RANDOM_PALETTES);
    DATA_BIND(animation_colours, "animation_colours", ANIMATION_COLOUR_SETS);
    DATA_BIND(enemy_palette_colours, "enemy_palette_colours", ENEMY_COLOUR_SETS);
    DATA_BIND(running_enemy_palettes, "running_enemy_palettes", RUNNING_PALETTES);
}
