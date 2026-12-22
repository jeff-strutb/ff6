/* Tables the battle display makes once, and the picture's opening at the start. */
#include "ff6.h"

enum { LINE = 4 };  /* a line of a scroll table: a word across, a word down */

/*
 * @routine C2:AFA3 BattleGfxBuildSpriteBitTables
 * WHAT IT DOES: Makes four tables of 512 bytes that help to pack the sprites' high bits.
 * HOW: For each byte of the sprite list: at $A17F the byte of the high table its sprite is
 * in, at $A37F, $A57F and $A77F its bits there: the size, size and ninth bit of the place, and
 * the ninth bit alone. The bits come from C2:AF97 by the sprite's number in its group of four.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte written.
 */
u16 BattleGfxBuildSpriteBitTables(void)
{
    enum { SPRITE_BYTES = 4, LIST_BYTES = 0x0200 };
    u8 group, bits = 0;
    u16 in_group;

    wr8(display_scratch_1, 0);
    for (u16 i = 0; i != LIST_BYTES; i += SPRITE_BYTES) {
        group = rd8(display_scratch_1) >> 2;
        wr8(sprite_high_group + i, group);
        wr8(sprite_high_group + 1 + i, group);
        wr8(sprite_high_group + 2 + i, group);
        wr8(sprite_high_group + 3 + i, group);
        in_group = rd8(display_scratch_1) & 0x03;
        bits = rd8(sprite_large_bits + in_group);
        wr8(sprite_high_large + i, bits);
        wr8(sprite_high_large + 1 + i, bits);
        wr8(sprite_high_large + 2 + i, bits);
        wr8(sprite_high_large + 3 + i, bits);
        bits = rd8(sprite_large_left_bits + in_group);
        wr8(sprite_high_large_left + i, bits);
        wr8(sprite_high_large_left + 1 + i, bits);
        wr8(sprite_high_large_left + 2 + i, bits);
        wr8(sprite_high_large_left + 3 + i, bits);
        bits = rd8(sprite_left_bits + in_group);
        wr8(sprite_high_left + i, bits);
        wr8(sprite_high_left + 1 + i, bits);
        wr8(sprite_high_left + 2 + i, bits);
        wr8(sprite_high_left + 3 + i, bits);
        inc8(display_scratch_1);
    }
    return bits;
}

/* Goes on to the next value for down, 4 more, when the count of lines at $12 runs out. */
static void count_line(bool again)
{
    enum { TEXT_LINES = 0x000C };

    if (dec16(display_scratch_2) == 0) {
        if (again) {
            wr16(display_scratch_2, TEXT_LINES);
        }
        wr16(display_scratch_1, rd16(display_scratch_1) + 4);
    }
}

/* Lines of a table that shows the map's right half, with the value at $10 for down. */
static void spread_rows(u32 across, u32 down, u16 bytes, bool again)
{
    for (u16 i = 0; i != bytes; i += LINE) {
        wr16(across + i, 0x0100);
        wr16(down + i, rd16(display_scratch_1));
        count_line(again);
    }
}

/*
 * @routine C2:B6F7 BattleGfxBuildScrollTables
 * WHAT IT DOES: Fills in the line by line scroll tables of the battle's layers and windows as
 * they are to begin with, and an empty piece of map.
 * HOW: The tables of the first three layers are cleared; their lowest part, where the menus
 * are, gets fixed values. Lists have rows of 8 lines in the map and of 12 on the screen, so
 * the scroll goes up by 4 every 12 lines. The table at $4D51, made before, is copied three
 * times for other windows and moved on by $40, $80 and $78 in the part that scrolls. The
 * table at $5475 steps on only once, as its counter is not set again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBuildScrollTables(void)
{
    enum { LAYER_TABLE = 0x0380, MENU_LINES = 0x025C, LIST_LINES = 0x027C };
    u16 v;

    for (u16 i = 0; i != 0x0080; i += 2) {
        wr16(column_scroll_table + i, 0x2000);
    }
    for (u16 i = 0; i != LAYER_TABLE; i += 2) {
        wr16(scroll_table_a + i, 0);
        wr16(scroll_table_b + i, 0);
        wr16(scroll_table_c + i, 0);
    }

    wr16(display_scratch_2, 0xFFA9);
    wr16(display_scratch_3, 0xFF66);
    for (u16 i = MENU_LINES; i != LAYER_TABLE; i += LINE) {
        wr16(scroll_table_b + 2 + i, rd16(display_scratch_2));
        wr16(scroll_table_c + 2 + i, rd16(display_scratch_3));
        dec16(display_scratch_2);
        dec16(display_scratch_3);
    }
    wr16(display_scratch_1, 0x0064);
    wr16(display_scratch_2, 0x000C);
    for (u16 i = LIST_LINES; i != 0x033C; i += LINE) {
        wr16(scroll_table_c + 2 + i, rd16(display_scratch_1));
        count_line(true);
    }
    for (u16 i = MENU_LINES; i != 0x035C; i += LINE) {
        wr16(scroll_table_b + 2 + i, 0x0068);
    }

    for (u16 i = 0; i != 0x0140; i += 2) {
        v = rd16(scroll_table_c + 604 + i);
        if (i < 0x0100) {
            wr16(command_scroll_table + i, v);
        }
        if (i < 0x0120) {
            wr16(side_scroll_table + i, v);
        }
        wr16(conditions_scroll_table + i, v);
    }
    for (u16 i = 0; i != 0x00C0; i += LINE) {
        v = rd16(scroll_table_c + 638 + i) + 0x0040;
        wr16(command_scroll_table + 34 + i, v);
        v += 0x0040;
        wr16(side_scroll_table + 34 + i, v);
        v -= 0x0008;
        wr16(conditions_scroll_table + 34 + i, v);
    }
    for (u16 i = 0; i != 0x0020; i += LINE) {
        wr16(conditions_scroll_table + 2 + i, rd16(scroll_table_c + 606 + i) - 0x0008);
        wr16(conditions_scroll_table + 226 + i, rd16(list_slide_shown + 176 + i) - 0x0008);
    }

    for (u16 i = 0; i != 0x00A0; i += LINE) {
        wr16(cost_scroll_table + i, 0);
        wr16(cost_scroll_table + 2 + i, 0x013C);
    }
    wr16(display_scratch_2, 0x0018);
    wr16(display_scratch_1, 0x00DC);
    spread_rows(hands_scroll_table, hands_scroll_table + 2, 0x00C0, false);
    wr16(display_scratch_1, 0x0060);
    wr16(display_scratch_2, 0x0014);
    spread_rows(list_scroll_table, list_scroll_table + 2, 0x00E0, true);
    for (u16 i = 0x00E0; i != 0x0100; i += 2) {
        wr16(list_scroll_table + i, 0);
        wr16(list_scroll_table + 2 + i, 0);
    }
    wr16(display_scratch_1, 0x0060);
    wr16(display_scratch_2, 0x000C);
    spread_rows(list_scroll_start, list_scroll_start + 2, 0x00F0, true);
}

/*
 * @routine C2:B8A4 BattleGfxOpenPictureStep
 * WHAT IT DOES: A frame's step of the picture opening at the start of a battle: the light
 * grows from the middle line up and down.
 * HOW: While $E9F6 is set. The brightness goes up by one to 15. From line $E9F7 of the upper
 * table at $EA31 upward, and from line $E9F8 of the lower at $EACB downward, the values from
 * $E0 to $FF are written, each to two lines; then both edges move on by two. When the upper
 * one reaches 0 the opening is over.
 * WAITS: no.
 * Entry: the carry, handed back if there is nothing to do.
 * Exit: the carry of the last compare: true if the last value was $FF.
 */
bool BattleGfxOpenPictureStep(bool c)
{
    enum { FULL_LIGHT = 0x0F, FIRST = 0xE0, LAST = 0xFF };
    u8 light, up, down, value;

    if (rd8(opening_effect_on) == 0) {
        return c;
    }
    light = rd8(battle_brightness) & 0x0F;
    if (light != FULL_LIGHT) {
        wr8(battle_brightness, light + 1);
    }
    up = (u8)(rd8(opening_upper_edge) << 1);
    down = (u8)(rd8(opening_lower_edge) << 1);
    value = FIRST;
    do {
        wr8(blitz_wanted + 19 + up, value);
        wr8(opening_light_lines + 1 + up, value);
        wr8(opening_light_lines + 153 + down, value);
        wr8(opening_light_lines + 155 + down, value);
        c = value == LAST;
        if (!c) {
            value++;
        }
        down += 4;
        up -= 4;
    } while (up != 0);
    inc8(opening_lower_edge);
    inc8(opening_lower_edge);
    dec8(opening_upper_edge);
    if (dec8(opening_upper_edge) == 0) {
        wr8(opening_effect_on, 0);
    }
    return c;
}
