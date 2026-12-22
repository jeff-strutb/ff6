/* The scripts that start when the party steps on a tile. */
#include "ff6.h"

enum {
    EVENT_BANK = 0xCA,
    TRIGGER_SIZE = 5,
    CONTROL_BUTTONS = 2,    /* an object moved by the buttons */
    CONTROL_SCRIPT = 4      /* one that an event holds */
};

/* Whether the map is running, no event is, and the leader, moved by the buttons, stands
   square on a tile. */
static bool leader_has_arrived(u16 *leader)
{
    u16 object;

    if (rd8(map_wanted) != 0 || rd8(field_menu_wanted) != 0) {
        return false;
    }
    object = rd16(leader_object);
    *leader = object;
    if ((rd8(object_x + object) & 0x0F) != 0 || rd8(object_x_part + object) != 0) {
        return false;
    }
    if ((rd8(object_y + object) & 0x0F) != 0 || rd8(object_y_part + object) != 0) {
        return false;
    }
    if (rd16(event_pointer) != 0 || rd8(event_pointer + 2) != EVENT_BANK) {
        return false;
    }
    return (rd8(object_movement + object) & 0x0F) == CONTROL_BUTTONS;
}

/*
 * @routine C0:BC6F FieldTileTriggerStartEvent
 * WHAT IT DOES: Starts the script that belongs to the tile the party has stepped on, if there is one.
 * HOW: Bank C4 opens with one word for each map, the offset of the map's list; the next
 * map's word is the list's end. An entry is five bytes: column, row, and a script address
 * whose bank counts from $CA. On a hit the interpreter's stack is set up with one level
 * that returns to CA:0000, the idle script, the leader is stopped and put under the
 * script's control, and $078E is set, for the test of doors that comes after.
 * WAITS: no.
 * Entry: nothing. Exit: the accumulator: 0, or what the last call leaves.
 */
u16 FieldTileTriggerStartEvent(void)
{
    u16 leader = 0;
    u16 map, trigger, script;
    struct r_a16_y16 left;
    u8 bank;

    if (!leader_has_arrived(&leader)) {
        return 0;
    }
    map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(map_trigger_lists + 2 + map));
    trigger = rd16(map_trigger_lists + map);
    if (trigger == rd16(field_scratch_3)) {
        return 0;
    }
    for (;;) {
        u16 tile = rd16(map_trigger_lists + trigger);

        if (tile == rd16(leader_tile_x)) {
            break;
        }
        trigger += TRIGGER_SIZE;
        if (trigger == rd16(field_scratch_3)) {
            return 0;
        }
    }

    script = rd16(map_trigger_lists + 2 + trigger);
    wr16(event_pointer, script);
    wr16(event_stack_begin, script);
    wr16(object_speed_x + leader, 0);
    wr16(object_speed_y + leader, 0);
    wr8(object_direction + leader, 0);
    wr8(tile_event_started, 1);
    bank = (u8)(rd8(map_trigger_lists + 4 + trigger) + EVENT_BANK);
    wr8(event_pointer + 2, bank);
    wr8(event_stack_begin + 2, bank);
    wr16(event_stack_return, 0x0000);
    wr8(event_stack_return + 2, EVENT_BANK);
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);
    wr8(object_movement_kept + leader, rd8(object_movement + leader));
    wr8(object_movement + leader, CONTROL_SCRIPT);
    left = ScrollFollowObject(CONTROL_SCRIPT, leader);
    return MapNameCloseWindow(left.a);
}
