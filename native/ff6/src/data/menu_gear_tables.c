/* menu_gear_tables.c: the sections of menu_gear_tables.h. */
#include "data/menu_gear_tables.h"

const u16 *level_experience;
const u8 *items_not_chosen;
const CommandChange *relic_command_changes;
const HandLayout *menu_gear_hand_layouts;
const HandPlace *menu_gear_hand_places;
const MenuBox *menu_gear_boxes;
MenuTexts menu_gear_texts;
const u8 *text_fallen;
const VitalsPlaces *menu_gear_vitals;
const WornPlace *menu_worn_places;
const LineRun *menu_gear_spacing_lines;
const LineRun *menu_gear_across_lines;
const LineRun *menu_gear_list_lines;
MenuPictures menu_gear_pictures;
#if JP
const u8 (*character_titles)[TITLE_LETTERS];
const SwordLetterRow *sword_letter_rows;
const u8 *sword_gauge_pieces;
const LineRun *sword_letters_down_lines;
const LineRun *sword_letters_across_lines;
#endif

void data_bind_menu_gear(void)
{
    DATA_BIND(level_experience, "level_experience", LEVELS_TO_GAIN);
    DATA_BIND(items_not_chosen, "items_not_chosen", ITEMS_NOT_CHOSEN);
    DATA_BIND(relic_command_changes, "relic_command_changes", COMMAND_CHANGES);
    DATA_BIND(menu_gear_hand_layouts, "menu_gear_hand_layouts", GEAR_HANDS);
    DATA_BIND(menu_gear_hand_places, "menu_gear_hand_places", GEAR_HAND_PLACES);
    DATA_BIND(menu_gear_boxes, "menu_gear_boxes", GEAR_BOXES);
    menu_texts_bind(&menu_gear_texts, "menu_gear_texts", GEAR_TEXTS);
    DATA_BIND(text_fallen, "text_fallen", FALLEN_LETTERS + 1);
    DATA_BIND(menu_gear_vitals, "menu_gear_vitals", GEAR_VITALS);
    DATA_BIND(menu_worn_places, "menu_worn_places", GEAR_PLACES);
    DATA_BIND(menu_gear_spacing_lines, "menu_gear_spacing_lines", 0);
    DATA_BIND(menu_gear_across_lines, "menu_gear_across_lines", GEAR_ACROSS_RUNS + 1);
    DATA_BIND(menu_gear_list_lines, "menu_gear_list_lines", 6 + 3 * 9 + 2);
    menu_pictures_bind(&menu_gear_pictures, "menu_gear_pictures", GEAR_PICTURES);
#if JP
    DATA_BIND(character_titles, "character_titles", CHARACTER_TITLES);
    DATA_BIND(sword_letter_rows, "sword_letter_rows", SWORD_LETTER_ROWS);
    DATA_BIND(sword_gauge_pieces, "sword_gauge_pieces", SWORD_GAUGE_PIECES);
    DATA_BIND(sword_letters_down_lines, "sword_letters_down_lines", 0);
    DATA_BIND(sword_letters_across_lines, "sword_letters_across_lines", 0);
#endif
}
