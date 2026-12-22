/* A fresh game: the save block's starting contents and the first event script. */
#include "ff6.h"

/* Loops over a block start from the zero word at $0000, as the field code's do. */
static void clear_bytes(u32 place, u16 count)
{
    u16 i = rd16(zero_word);

    do {
        wr8(place + i, 0);
        i++;
    } while (i != count);
}

static void copy_bytes(u32 place, u32 table, u16 count)
{
    u16 i = rd16(zero_word);

    do {
        wr8(place + i, rd8(table + i));
        i++;
    } while (i != count);
}

/*
 * @routine C0:BD8D FieldNewGameInit
 * WHAT IT DOES: Fills the part of memory that a save holds with its state at the start of a
 * new game, and sets the opening event script going.
 * HOW: Clears the 16 characters' records and marks each empty ($FF in the two bytes at +0 and
 * +30), empties the item bag ($FF, count 0), clears spells, espers, the formations met and the
 * event bits, and copies the starting technique names, rages, lores and window colours out of
 * ROM. The script pointer is put at CA:0003 both in the interpreter's own place and in the
 * first level of its call stack, with CA:0000 as the place to return to. Object 0's
 * kind of movement to go back to is set to 2.
 * WAITS: no.
 * Entry: nothing. Exit: the accumulator, low byte 2, high byte as the object offset table's
 * routine left it.
 */
u16 FieldNewGameInit(void)
{
    enum { CHARACTERS_END = 0x250, CHARACTER_SIZE = 0x25, OPENING_SCRIPT = 0xCA0003, SCRIPT_BANK_START = 0xCA0000 };
    u16 i, zero, kept;
    u8 empty;

    clear_bytes(character_number, CHARACTERS_END);
    i = rd16(zero_word);
    do {
        wr8(character_number + i, 0xFF);
        wr8(character_step_healing_stat + 2 + i, 0xFF);
        i = (u16)(i + CHARACTER_SIZE);
    } while (i != CHARACTERS_END);
    clear_bytes(character_flags, 0x10);

    i = rd16(zero_word);
    empty = rd8(all_ones_word);
    do {
        wr8(bag_counts + i, 0);
        wr8(bag_items + i, empty);
        i++;
    } while (i != 0x100);

    clear_bytes(spells_known, 0x288);
    clear_bytes(morph_time, 0x57);
    copy_bytes(sword_technique_names, starting_technique_names, 0x30);
    wr8(espers_owned, 0);
    wr8(espers_owned + 1, 0);
    wr8(espers_owned + 2, 0);
    wr8(espers_owned + 3, 0);
    clear_bytes(battle_flags, 0x54);
    copy_bytes(rages_known, starting_rages, 0x20);
    wr8(lores_known, rd8(starting_lores));
    wr8(lores_known + 1, rd8(starting_lores + 1));
    wr8(lores_known + 2, rd8(starting_lores + 2));
    wr8(window_design, 0);
    wr16(text_colour_chosen, 0x7FFF);
    copy_bytes(window_design_colours, starting_window_colours, 0x0E);
    wr8(saved_party_levels, 1);
    wr8(saved_party_levels + 1, 1);
    wr8(saved_party_levels + 2, 1);
    wr8(saved_party_levels + 3, 1);

    /* Four records of six bytes. */
    zero = rd16(zero_word);
    wr16(timer_1_frames, zero);
    wr16(timer_2_frames, zero);
    wr16(timer_3_frames, zero);
    wr16(timer_4_frames, zero);
    wr16(timer_script, zero);
    wr16(timer_2_script, zero);
    wr16(timer_3_script, zero);
    wr16(timer_4_script, zero);
    wr8(timer_script + 2, 0);
    wr8(timer_2_script + 2, 0);
    wr8(timer_3_script + 2, 0);
    wr8(timer_4_script + 2, 0);

    kept = ObjectBuildOffsetTable();
    wr8(reload_wanted, 0);
    EventReset();
    wr8(field_same_map, 0);
    wr8(camera_held, 0);
    FieldClearEventFlags();
    ObjectResetShownFlags();
    FieldClearChestFlags();

    wr16(event_pointer, PTR(OPENING_SCRIPT));
    wr16(event_stack_begin, PTR(OPENING_SCRIPT));
    wr8(event_pointer + 2, BANK(OPENING_SCRIPT));
    wr8(event_stack_begin + 2, BANK(OPENING_SCRIPT));
    wr16(event_stack_return, PTR(SCRIPT_BANK_START));
    wr8(event_stack_return + 2, BANK(SCRIPT_BANK_START));
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);
    wr8(object_movement_kept, 2);
    wr8(object_frame_count, 0);
    return W(HI(kept), 2);
}
