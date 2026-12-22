/* Chests the party opens with the A button, and doors that open as it walks at them. */
#include "ff6.h"

enum {
    EVENT_BANK = 0xCA,          /* the event scripts begin at CA:0000 */
    TILE_PATCH_BANK = 0xC0,
    /* Small tile patches in this bank: width, height, then the tiles. */
    PATCH_CHEST_OPEN = 0x4D0C,
    PATCH_DOOR_A_OPEN = 0x4E06,
    PATCH_DOOR_B_OPEN = 0x4E0A,
    PATCH_DOOR_WIDE_OPEN = 0x4E0E,
    REDRAW_LAYER = 4            /* layer1_redraw_stage: the first layer is to be drawn again */
};

/* Points the patch pointer at $8C at a tile patch of this bank. */
static void choose_patch(u16 patch)
{
    wr16(tile_block_data, patch);
    wr8(tile_block_data + 2, TILE_PATCH_BANK);
}

/*
 * @routine C0:4B83 FieldOpenChest
 * WHAT IT DOES: When the party faces a closed chest and A is pressed, opens
 * it: gives the gold or the item, or sets the monsters, and starts the event
 * that shows what was found.
 * HOW: Nothing happens while one of the busy marks $BA, $59 and $84 is set,
 * while an event runs, or from under a bridge. The place faced is the
 * leader's own plus the step of C0:4D0F and C0:4D13, wrapped at the map's
 * size, and no object may stand there. The map's chests are five bytes each at ED:8634, found
 * through the pointers at ED:82F4: x, y, the flag's number with the kind in
 * the high bits, and the contents. A chest whose flag is set is empty.
 *   Kind $80 is gold in hundreds, held to 9,999,999; $40 an item; $20
 * monsters; anything else is an empty chest. Bit $10 is looked at and makes
 * no difference. The event is CA:0010, CA:0008, CA:0040 or CA:0014, run on an
 * empty event stack. If the tile there is $13, the closed chest, the open one
 * is put in its place and sound $A6 played, else sound $1B.
 * WAITS: no.
 * Entry: A, whose high byte takes part in one index and is 0 in the game.
 * Exit: A, the last thing looked at, or $80 after a chest was opened.
 */
u16 FieldOpenChest(u16 a)
{
    u8 high = HI(a);
    u8 v, facing, bit, tile;
    u16 leader, spot, chest, flag, event, map;
    struct r_a16_y16 drawn;

    v = rd8(dialog_window_state);
    if (v != 0) {
        return W(high, v);
    }
    v = rd8(field_menu_wanted);
    if (v != 0) {
        return W(high, v);
    }
    v = rd8(map_wanted);
    if (v != 0) {
        return W(high, v);
    }
    if (rd16(event_pointer) != 0) {
        return W(high, 0);
    }
    v = rd8(event_pointer + 2);
    if (v != EVENT_BANK) {
        return W(high, v);
    }
    if (rd8(leader_tile_floors) & 0x04) {
        v = rd8(party_level);
        if (v == 2) {
            return W(high, v);
        }
    }
    v = rd8(pad_pressed_low);
    if ((v & 0x80) == 0) {
        return W(high, v);
    }

    /* The place in front of the leader. */
    leader = rd16(leader_object);
    facing = rd8(object_facing + leader);
    v = rd8(object_tile_x + leader);
    v = (u8)(v + rd8(other_facing_step_x + W(high, facing)));
    v &= rd8(layer1_mask_x);
    wr8(field_scratch_pointer, v);
    v = rd8(object_tile_y + leader);
    v = (u8)(v + rd8(other_facing_step_y + W(high, facing)));
    v &= rd8(layer1_mask_y);
    wr8(field_scratch_pointer + 1, v);
    spot = rd16(field_scratch_pointer);
    v = rd8(object_on_tile + spot);
    if ((v & 0x80) == 0) {
        return W(high, v);
    }

    /* Is there a chest of this map there? */
    map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(map_chest_offsets + 2 + map));
    chest = rd16(map_chest_offsets + map);
    if (chest == rd16(field_scratch_3)) {
        return 0;
    }
    for (;;) {
        v = rd8(map_chests + chest);
        if (v == rd8(field_scratch_pointer)) {
            v = rd8(map_chests + 1 + chest);
            if (v == rd8(field_scratch_pointer + 1)) {
                break;
            }
        }
        chest = (u16)(chest + 5);
        if (chest == rd16(field_scratch_3)) {
            return v;
        }
    }

    wr16(field_scratch_1, rd16(map_chests + 4 + chest));
    flag = rd16(map_chests + 2 + chest);
    wr16(field_scratch_3, flag);
    bit = flag & 7;
    flag = (rd16(field_scratch_3) & 0x01FF) >> 3;
    v = rd8(chest_flags + flag);
    v &= rd8(bit_table + bit);
    if (v != 0) {
        return v;
    }
    v = rd8(chest_flags + flag);
    v |= rd8(bit_table + bit);
    wr8(chest_flags + flag, v);

    if (rd8(field_scratch_3 + 1) & 0x80) {
        u16 gold;
        u8 top;
        bool carry = false;

        wr8(WRMPYA, rd8(field_scratch_1));
        wr8(WRMPYB, 100);
        gold = rd16(RDMPYL);
        wr16(field_scratch_5, gold);
        wr8(field_scratch_6, 0);
        gold = add16(gold, rd16(party_money), &carry);
        wr16(party_money, gold);
        top = add8(0, rd8(party_money + 2), &carry);
        wr8(party_money + 2, top);
        if (top >= 0x98 && rd16(party_money) >= 0x967F) {
            wr16(party_money, 0x967F);
            wr8(party_money + 2, 0x98);
        }
        (void)FieldMoneyToDigits();
        event = 0x0010;
    } else if (rd8(field_scratch_3 + 1) & 0x40) {
        wr8(dialog_item, rd8(field_scratch_1));
        FieldAddItem();
        event = 0x0008;
    } else if (rd8(field_scratch_3 + 1) & 0x20) {
        wr8(treasure_battle_group, rd8(field_scratch_1));
        event = 0x0040;
    } else {
        (void)rd8(field_scratch_3 + 1);    /* bit $10: both ways lead here */
        event = 0x0014;
    }

    /* The event that tells of it, on an empty stack. */
    wr16(event_pointer, event);
    wr16(event_stack_begin, event);
    wr8(event_pointer + 2, EVENT_BANK);
    wr8(event_stack_begin + 2, EVENT_BANK);
    wr16(event_stack_return, 0);
    wr8(event_stack_return + 2, EVENT_BANK);
    wr8(event_stack_repeats + 3, 1);
    wr16(event_stack_depth, 3);
    leader = rd16(leader_object);
    wr8(object_movement_kept + leader, rd8(object_movement + leader));
    wr8(object_movement + leader, 4);
    high = HI(MapNameCloseWindow(4));

    spot = rd16(field_scratch_pointer);
    tile = rd8(layer1_layout + spot);
    if (tile == 0x13) {
        wr16(tile_block_x, spot);
        choose_patch(PATCH_CHEST_OPEN);
        wr16(field_scratch_pointer, 0);
        wr8(layer1_redraw_stage, REDRAW_LAYER);
        drawn = MapPutTileBlock();
        high = HI(drawn.a);
        FieldPlayEffect(W(high, 0xA6));
    } else {
        FieldPlayEffect(W(high, 0x1B));
    }
    return W(high, 0x80);       /* FieldPlayEffect leaves its last number in A */
}

/*
 * @routine C0:4D17 FieldRedrawOpenDoors
 * WHAT IT DOES: Puts the open doors back into the map when it is loaded
 * again, as after a battle.
 * HOW: Goes through the list of opened doors at $1129, two bytes each, $1127
 * long. The tile at a door's place in the map tells which of the three kinds
 * it is: $05, $07 or the wide one for anything else.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldRedrawOpenDoors(void)
{
    u16 door;

    for (door = rd16(zero_word); door != rd16(open_doors_length); door = (u16)(door + 2)) {
        u16 place = rd16(open_doors + door);
        u8 tile;

        wr16(tile_block_x, place);
        tile = rd8(layer1_layout + place);
        if (tile == 0x05) {
            choose_patch(PATCH_DOOR_A_OPEN);
        } else if (tile == 0x07) {
            choose_patch(PATCH_DOOR_B_OPEN);
        } else {
            choose_patch(PATCH_DOOR_WIDE_OPEN);
        }
        wr16(field_scratch_pointer, 0);
        (void)MapPutTileBlock();
    }
}

/*
 * @routine C0:4D51 FieldOpenDoorAhead
 * WHAT IT DOES: Opens a door the party walks up or down against. The step
 * itself is not made this time.
 * HOW: Doors open only to a leader who faces up or down and is not under a
 * bridge. The tile ahead must be $15, $17 or $1C and its properties must say
 * door ($20), and not solid ($F7). The place where the open door goes in is
 * the door's upper left corner. If an object stands there nothing happens.
 * Else the place goes on the list at $1129, the open door into the map, and
 * sound $2C is played. When the list's 24 places are used up the count stays,
 * so each further door takes the last place.
 * WAITS: no.
 * Entry: Y the leader's object. Exit: Z clear and A 1 when a door opened, Y
 * then as the drawing left it; else Z set, A 0 and Y as it came.
 */
struct r_a16_y16_z FieldOpenDoorAhead(u16 y)
{
    const struct r_a16_y16_z no_door = { 0, y, true };
    struct r_a16_y16 drawn;
    u8 facing, tile, props, row, column;
    u16 patch, list;

    if ((rd8(leader_tile_floors) & 0x04) && rd8(party_level) == 2) {
        return no_door;
    }
    facing = rd8(object_facing + y);
    if (facing & 1) {
        return no_door;
    }
    if (facing == 0) {
        wr8(tile_block_y, (u8)(rd8(leader_tile_y) - 2));
        tile = rd8(tiles_round_leader + 4);
    } else {
        wr8(tile_block_y, rd8(leader_tile_y));
        tile = rd8(tiles_round_leader + 10);
    }

    switch (tile) {
    case 0x15:
        props = rd8(tile_floors + 21);
        if (props == 0xF7 || (props & 0x20) == 0) {
            return no_door;
        }
        wr8(tile_block_x, rd8(leader_tile_x));
        patch = PATCH_DOOR_A_OPEN;
        break;
    case 0x17:
        props = rd8(tile_floors + 23);
        if (props == 0xF7 || (props & 0x20) == 0) {
            return no_door;
        }
        wr8(tile_block_x, rd8(leader_tile_x));
        patch = PATCH_DOOR_B_OPEN;
        break;
    case 0x1C:
        props = rd8(tile_floors + 28);
        if (props == 0xF7 || (props & 0x20) == 0) {
            return no_door;
        }
        wr8(tile_block_x, (u8)(rd8(leader_tile_x) - 1));
        patch = PATCH_DOOR_WIDE_OPEN;
        break;
    default:
        return no_door;
    }
    wr16(tile_block_data, patch);

    row = (u8)(rd8(tile_block_y) + 1);
    column = rd8(leader_tile_x);
    if (rd8(object_on_tile + W(row, column)) != 0xFF) {
        return no_door;
    }

    list = rd16(open_doors_length);
    wr16(open_doors + list, rd16(tile_block_x));
    list = (u16)(list + 2);
    if (list < 0x30) {
        wr16(open_doors_length, list);
    }

    wr8(tile_block_data + 2, TILE_PATCH_BANK);
    wr16(field_scratch_pointer, 0);
    wr8(layer1_redraw_stage, REDRAW_LAYER);
    drawn = MapPutTileBlock();
    FieldPlayEffect(0x2C);
    return (struct r_a16_y16_z){ W(HI(drawn.a), 1), drawn.y, false };
}
