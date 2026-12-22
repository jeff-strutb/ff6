/* From the field into the menu program and back. */
#include "ff6.h"

enum { SCRIPT_BANK = 0xCA, MOVED_BY_SCRIPT = 4 };

/* The interpreter's place and the first level of its call stack. */
static void point_script_at(u16 script)
{
    wr16(event_pointer, script);
    wr16(event_stack_begin, script);
    wr8(event_pointer + 2, SCRIPT_BANK);
    wr8(event_stack_begin + 2, SCRIPT_BANK);
}

/*
 * @routine C0:C5D4 FieldCheckMenuButton
 * WHAT IT DOES: Starts the fade out to the menu when the player presses the menu button and the
 * menu may be opened.
 * HOW: It may when no menu, battle, new map, fade or script is on its way, the leader stands
 * squarely on a tile and does nothing special, and bit 2 of $1EB8 is clear. $59 then says that
 * the menu is wanted.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldCheckMenuButton(void)
{
    enum { MENU_BUTTON = 0x40 };
    u16 leader;

    if (rd8(field_menu_wanted) != 0 || !(rd8(pad_pressed_low) & MENU_BUTTON) || rd8(battle_wanted) != 0 || rd8(map_wanted) != 0
        || rd8(field_fade_step) != 0 || rd8(touch_state) != 0) {
        return;
    }
    if (rd16(event_pointer) != 0 || rd8(event_pointer + 2) != SCRIPT_BANK) {
        return;
    }
    leader = rd16(leader_object);
    if (rd8(object_direction + leader) != 0 || rd8(object_x_part + leader) != 0 || (rd8(object_x + leader) & 0x0F) != 0
        || rd8(object_y_part + leader) != 0 || (rd8(object_y + leader) & 0x0F) != 0) {
        return;
    }
    if (rd8(event_flags + 56) & 0x04) {
        return;
    }
    wr8(field_menu_wanted, 1);
    FieldFadeOut();
}

/*
 * @routine C0:C62B FieldMenuAndLoop
 * WHAT IT DOES: The tail of the field's main loop: once the fade out is over, opens the
 * main menu if it is wanted, then goes round again.
 * HOW: The menu is told whether saving is allowed (bit 7 of $1EB7) and two bits of the map's
 * header. Its answer at $0205 can ask for an event: 2 starts the script at CA:0034, 3 the one
 * at CA:0039. Then the leader is put under the script's hand, and the map
 * is opened as a new one. Every way out jumps back into the main loop.
 * WAITS: as the menu does.
 * Entry: the accumulator (high byte only). Exit: does not come back.
 */
void FieldMenuAndLoop(u16 a)
{
    enum { MAIN_MENU = 0, SCRIPT_FOR_2 = 0x0034, SCRIPT_FOR_3 = 0x0039 };
    u16 leader, object, kept;
    u8 fading, wanted, header, answer;

    fading = rd8(field_fade_step);
    if (fading != 0) {
        FieldNextTurn(W(HI(a), fading));
        return;
    }
    wanted = rd8(field_menu_wanted);
    if (wanted == 0) {
        FieldNextTurn(W(HI(a), wanted));
        return;
    }

    wr8(field_menu_wanted, 0);
    wr8(menu_request, MAIN_MENU);
    wr8(field_scratch_1, rd8(event_flags + 55) & 0x80);
    header = rd8(map_flags) & 0x03;
    wr8(menu_operand, header | rd8(field_scratch_1));
    kept = FieldCallMenu();
    answer = rd8(menu_answer);
    if (answer == 2) {
        point_script_at(SCRIPT_FOR_2);
    } else if (answer == 3) {
        point_script_at(SCRIPT_FOR_3);
    } else {
        FieldStartMap(W(HI(kept), answer));
        return;
    }

    leader = rd16(leader_object);
    wr8(object_movement + leader, (rd8(object_movement + leader) & 0xF0) | MOVED_BY_SCRIPT);
    wr16(event_stack_return, 0);
    wr8(event_stack_return + 2, SCRIPT_BANK);
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);
    object = rd16(current_object);
    wr8(object_movement_kept + object, rd8(object_movement + object));
    wr8(object_movement + object, MOVED_BY_SCRIPT);
    wr8(field_same_map, 0);
    FieldStartMap(W(HI(kept), MOVED_BY_SCRIPT));
}

/*
 * @routine C0:C6B3 FieldCallMenuExtra
 * WHAT IT DOES: Calls the menu program's sixth door for an event script.
 * HOW: Puts the objects' state and the direct page aside and takes them back after. The screen
 * and the interrupt hooks are left as they are.
 * WAITS: as the menu does.
 * Entry: nothing; the script has left its argument at $0201. Exit: nothing.
 */
void FieldCallMenuExtra(void)
{
    (void)ObjectSaveCharacterFlags();
    FieldSaveDirectPage();
    MenuDoorEquipMember();
    FieldRestoreDirectPage();
    (void)ObjectLoadCharacterFlags();
}

/*
 * @routine C0:C6CA FieldCallMenu
 * WHAT IT DOES: Leaves the field for the menu program, in whichever of its forms $0200 asks for,
 * and makes the field ready to be drawn again.
 * HOW: Turns the screen off, puts the objects' state, palettes and places, the direct page, the
 * party's and the screen's place and the leader's object, facing and level into the
 * save block, runs the menu and takes them back. The window pattern may have been changed there,
 * so it is read again. $58 and $11FA ask for the same map again with its entrance script.
 * WAITS: as the menu does.
 * Entry: nothing; $0200 and the bytes after it hold the request. Exit: the accumulator: the bank
 * of the interrupt hooks, $C0, under the high byte of the places' restore.
 */
u16 FieldCallMenu(void)
{
    u16 leader, kept;

    FieldScreenOff();
    (void)ObjectSaveCharacterFlags();
    ObjectSavePalettes();
    (void)ObjectSavePlaces();
    FieldSaveDirectPage();
    wr16(camera_start_x, rd16(camera_tile_x));
    wr16(arrival_tile_x, rd16(leader_tile_x));
    leader = rd16(leader_object);
    wr16(saved_leader_object, leader);
    wr8(return_facing, rd8(object_facing + leader));
    wr8(arrival_level, rd8(party_level));
    MenuDoorOpen();
    FieldScreenOff();
    FieldRestoreDirectPage();
    (void)ObjectLoadCharacterFlags();
    kept = ObjectRestoreMaps();
    wr8(window_design, rd8(config_display) & 0x07);
    wr8(field_same_map, 1);
    wr8(map_open_flags, 0x80);
    FieldSetInterrupts();
    wr8(fade_brightness, 0);
    return W(HI(kept), 0xC0);
}
