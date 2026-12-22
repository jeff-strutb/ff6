/* menu_items_tables.c: the tables of menu_items_tables.h and menu_items_screens.h, bound to their sections. */
#include "data/menu_items_screens.h"

const ItemRecord *item_records;
const EsperRecord *esper_records;
BlockSet item_texts;
BlockSet rare_item_texts;
BlockSet spell_texts;
BlockSet lore_texts;
BlockSet swordtech_texts;
BlockSet blitz_texts;
BlockSet esper_texts;
BlockSet esper_bonus_texts;
const u8 *arrange_kinds;
const u8 (*rare_item_names)[RARE_NAME_LETTERS];
const u8 *skill_kind_commands;
const u8 (*magic_orders)[4];
const u8 *esper_list_order;
const u8 (*esper_bonus_names)[BONUS_NAME_LETTERS];
const Cell (*blitz_signs)[BLITZ_SIGNS];
MenuTexts menu_items_texts;
const u8 *item_users_words;
const u8 *esper_worn_words;
const u8 *esper_bonus_words;
const ItemsHandRecord *menu_items_hands;
const HandPlace *menu_items_hand_places;
const MenuBox *menu_items_boxes;
const MenuPlace *item_user_places;
const VitalsPlaces *skills_vitals;
const LineRun *item_across_lines, *item_list_lines, *item_letter_lines;
const LineRun *skill_across_lines, *skill_list_lines, *skill_letter_lines;
const s16 (*list_slides)[2 * SLIDE_FRAMES];

void data_bind_menu_items(void)
{
    DATA_BIND(item_records, "item_records", ITEMS);
    DATA_BIND(esper_records, "esper_records", ESPERS);

    item_texts = data_blocks("item_texts", ITEMS);
    rare_item_texts = data_blocks("rare_item_texts", RARE_ITEMS);
    spell_texts = data_blocks("spell_texts", SPELLS);
    lore_texts = data_blocks("lore_texts", 24);
    swordtech_texts = data_blocks("swordtech_texts", 8);
    blitz_texts = data_blocks("blitz_texts", 8);
    esper_texts = data_blocks("esper_texts", ESPERS);
    esper_bonus_texts = data_blocks("esper_bonus_texts", ESPER_BONUSES);

    DATA_BIND(arrange_kinds, "arrange_kinds", ARRANGE_KINDS);
    DATA_BIND(rare_item_names, "rare_item_names", RARE_ITEMS);
    DATA_BIND(skill_kind_commands, "skill_kind_commands", 7);
    DATA_BIND(magic_orders, "magic_orders", MAGIC_ORDERS);
    DATA_BIND(esper_list_order, "esper_list_order", ESPERS);
    DATA_BIND(esper_bonus_names, "esper_bonus_names", ESPER_BONUSES);
    DATA_BIND(blitz_signs, "blitz_signs", 8);

    menu_texts_bind(&menu_items_texts, "menu_items_texts", ITEMS_TEXTS);
    DATA_BIND(item_users_words, "item_users_words", 0);
    DATA_BIND(esper_worn_words, "esper_worn_words", 0);
    DATA_BIND(esper_bonus_words, "esper_bonus_words", 0);

    DATA_BIND(menu_items_hands, "menu_items_hands", ITEMS_HANDS);
    DATA_BIND(menu_items_hand_places, "menu_items_hand_places", 0);
    DATA_BIND(menu_items_boxes, "menu_items_boxes", ITEMS_BOXES);
    DATA_BIND(item_user_places, "item_user_places", ITEM_USERS);
    DATA_BIND(skills_vitals, "skills_vitals", 1);

    DATA_BIND(item_across_lines, "item_across_lines", 0);
    DATA_BIND(item_list_lines, "item_list_lines", 0);
    DATA_BIND(item_letter_lines, "item_letter_lines", 0);
    DATA_BIND(skill_across_lines, "skill_across_lines", 0);
    DATA_BIND(skill_list_lines, "skill_list_lines", 0);
    DATA_BIND(skill_letter_lines, "skill_letter_lines", 0);
    DATA_BIND(list_slides, "list_slides", 3);
}
