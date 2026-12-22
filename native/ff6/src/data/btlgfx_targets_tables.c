/* btlgfx_targets_tables.c: the sections of btlgfx_targets_tables.h. */
#include "data/btlgfx_targets_tables.h"

const u8 (*item_names)[VER(13, 9)];
const u8 (*spell_names)[VER(7, 5)];
const u8 (*attack_names)[VER(10, 8)];
const u8 (*command_names)[VER(7, 6)];
const u8 (*state_names)[VER(10, 7)];
const u8 (*summon_act_names)[VER(10, 9)];
#if !JP
const u8 (*item_kind_names)[7];
const u8 (*swordtech_act_names)[12];
#endif
const u8 *word_row;
const u8 *word_defend;
const u8 *hands_heading;
const MarkLook (*list_mark_looks)[2];

void data_bind_btlgfx_targets(void)
{
    DATA_BIND(item_names, "item_names", ITEMS);
    DATA_BIND(spell_names, "spell_names", SPELLS);
    DATA_BIND(attack_names, "attack_names", OTHER_ATTACKS);
    DATA_BIND(command_names, "command_names", COMMAND_NAMES);
    DATA_BIND(state_names, "state_names", STATE_NAMES);
    DATA_BIND(summon_act_names, "summon_act_names", ESPERS);
#if !JP
    DATA_BIND(item_kind_names, "item_kind_names", ITEM_KIND_NAMES);
    DATA_BIND(swordtech_act_names, "swordtech_act_names", SWORDTECH_ACTS);
#endif
    DATA_BIND(word_row, "word_row", WINDOW_WORD_LETTERS);
    DATA_BIND(word_defend, "word_defend", WINDOW_WORD_LETTERS);
    DATA_BIND(hands_heading, "hands_heading", HANDS_HEADING_LETTERS);
    DATA_BIND(list_mark_looks, "list_mark_looks", LIST_MARK_KINDS);
}
