/* field_frame_tables.c: binding the tables of the field's main loop and screen. */
#include "data/data.h"
#include "data/field_frame_tables.h"

const FirstMap *first_map;
const u16 (*encounter_groups)[FORMATIONS_A_GROUP];
const WorldGround *world_grounds;
const EncounterSquare (*world_encounter_squares)[WORLD_SQUARES][WORLD_SQUARES];
const MapEncounter *map_encounters;
const u16 (*world_encounter_rates)[ENCOUNTER_RATES];
const u16 (*map_encounter_rates)[ENCOUNTER_RATES];
const u8 *starting_rages;
const u8 *starting_lores;
const u8 (*starting_technique_names)[6];
const u16 *starting_window_colours;
const LightWindows *light_windows;
const MapScreens *map_screens;
const u8 *mosaic_flash;
const u8 *shake_masks;
const u8 *tint_speeds;
const s16 *wave_sway;
const s16 *layer3_wave_sway;
const s8 *sine_table;
const Tile (*window_graphics)[WINDOW_ART_TILES];
const Cell (*window_frame_cells)[WINDOW_ART_COLUMNS];
const u8 *dialog_line_cells;
const u8 (*window_shades)[WINDOW_LINES];
const s8 (*window_squeeze)[WINDOW_LINES];
const s8 *window_text_scroll;
const s8 *title_text_scroll;
const u8 *soft_edge_shades;
const Tile *timer_digits;

void data_bind_field_frame(void)
{
    DATA_BIND(first_map, "first_map", 1);
    DATA_BIND(encounter_groups, "encounter_groups", 256);
    DATA_BIND(world_grounds, "world_grounds", WORLD_GROUND_KINDS);
    DATA_BIND(world_encounter_squares, "world_encounter_squares", 2);
    DATA_BIND(map_encounters, "map_encounters", 512);
    DATA_BIND(world_encounter_rates, "world_encounter_rates", 4);
    DATA_BIND(map_encounter_rates, "map_encounter_rates", 4);
    DATA_BIND(starting_rages, "starting_rages", 32);
    DATA_BIND(starting_lores, "starting_lores", 3);
    DATA_BIND(starting_technique_names, "starting_technique_names", 8);
    DATA_BIND(starting_window_colours, "starting_window_colours", 7);
    DATA_BIND(light_windows, "light_windows", 4);
    DATA_BIND(map_screens, "map_screens", 21);
    DATA_BIND(mosaic_flash, "mosaic_flash", MOSAIC_FLASH_STEPS);
    DATA_BIND(shake_masks, "shake_masks", 4);
    DATA_BIND(tint_speeds, "tint_speeds", 4);
    DATA_BIND(wave_sway, "wave_sway", 2 * WAVE_PHASES);
    DATA_BIND(layer3_wave_sway, "layer3_wave_sway", 2 * LAYER3_WAVE_PHASES);
    DATA_BIND(sine_table, "sine_table", 256);
    DATA_BIND(window_graphics, "window_graphics", WINDOW_DESIGNS);
    DATA_BIND(window_frame_cells, "window_frame_cells", WINDOW_ART_ROWS);
    DATA_BIND(dialog_line_cells, "dialog_line_cells", DIALOG_LINE_CELLS);
    DATA_BIND(window_shades, "window_shades", WINDOW_ART_ROWS / 2 + 1);
    DATA_BIND(window_squeeze, "window_squeeze", WINDOW_ART_ROWS / 2 + 1);
    DATA_BIND(window_text_scroll, "window_text_scroll", WINDOW_LINES);
    DATA_BIND(title_text_scroll, "title_text_scroll", TITLE_LINES);
    DATA_BIND(soft_edge_shades, "soft_edge_shades", 16);
    DATA_BIND(timer_digits, "timer_digits", TIMER_ART_TILES);
}
