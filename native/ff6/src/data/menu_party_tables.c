/* menu_party_tables.c: the sections of menu_party_tables.h. */
#include "data/menu_party_tables.h"
#include "menu/menu_party.h"

const MenuBox *party_boxes;
const HandLayout *party_hand_layouts;
const HandPlace *party_hand_places;
const LineRun *main_menu_lines;
const LineRun *group_vitals_lines;
const MaskRun *config_mask_lines;
const MaskRun *pads_mask_lines;
#if JP
const LineRun *buttons_lines;
#endif
const u16 *config_bar_colours;
const u16 (*window_first_colours)[7];
const u8 (*magic_kind_names)[MAGIC_KIND_LETTERS + 1];
const u8 (*config_magic_orders)[MAGIC_KINDS];
const u8 *group_columns_down;
const u8 *group_columns_up;
const HandPlace *group_pool_figures;
const HandPlace *group_figures;
const VitalsPlaces *group_vitals_places;
MenuTexts party_texts;
MenuPictures party_pictures;

void data_bind_menu_party(void)
{
    menu_texts_bind(&party_texts, "party_texts", PARTY_TEXTS);
    menu_pictures_bind(&party_pictures, "party_pictures", PARTY_PICTURES);
    DATA_BIND(party_boxes, "party_boxes", PARTY_BOXES);
    DATA_BIND(party_hand_layouts, "party_hand_layouts", PARTY_HANDS);
    DATA_BIND(party_hand_places, "party_hand_places", PARTY_HAND_PLACES);
    DATA_BIND(main_menu_lines, "main_menu_lines", 0);
    DATA_BIND(group_vitals_lines, "group_vitals_lines", 0);
    DATA_BIND(config_mask_lines, "config_mask_lines", 0);
    DATA_BIND(pads_mask_lines, "pads_mask_lines", 0);
#if JP
    DATA_BIND(buttons_lines, "buttons_lines", 0);
#endif
    DATA_BIND(config_bar_colours, "config_bar_colours", 16);
    DATA_BIND(window_first_colours, "window_first_colours", 8);
    DATA_BIND(magic_kind_names, "magic_kind_names", MAGIC_KINDS);
    DATA_BIND(config_magic_orders, "config_magic_orders", CONFIG_MAGIC_ORDERS);
    DATA_BIND(group_columns_down, "group_columns_down", 8);
    DATA_BIND(group_columns_up, "group_columns_up", 6);
    DATA_BIND(group_pool_figures, "group_pool_figures", 16);
    DATA_BIND(group_figures, "group_figures", 4);
    DATA_BIND(group_vitals_places, "group_vitals_places", 1);
}
