/*
 * Where the cursors of the battle menus were, kept from one battle to the next.
 *
 * In battle they are at $890F: 23 bytes for each of the four members, the members' bytes side
 * by side, and the four numbers of the characters after them. The copy at $0280 is the same with
 * four check bytes at its end, which make each member's column add up to 0.
 */
#include "ff6.h"

enum {
    COLUMN_STEP = 4,
    NUMBER_ROW = 0x5C,     /* the row with the characters' numbers */
    CHECK_ROW = 0x60,
    SAVED = 0x0280,
    LIVE = VER(0x890F, 0x88DF)
};

/* A byte of the column a pointer at $10 or $14 stands on. */
static u32 in_column(u32 pointer, u16 row)
{
    return AT(0x7E, rd16(pointer)) + row;
}

/* What makes a column's sum 0. */
static u8 check_byte(u32 pointer)
{
    u8 sum = 0;

    for (u16 row = 0; row != CHECK_ROW; row += COLUMN_STEP) {
        sum += rd8(in_column(pointer, row));
    }
    return (u8)-sum;
}

/*
 * @routine C2:B60D BattleGfxSaveCursors
 * WHAT IT DOES: Keeps the menu cursors of all four members for the next battle.
 * HOW: One member at a time: the check byte, then the column.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSaveCursors(void)
{
    wr16(display_scratch_1, SAVED);
    wr16(display_scratch_3, LIVE);
    do {
        BattleGfxCheckByteToSaved();
        BattleGfxCopyCursorColumn();
        inc16(display_scratch_1);
    } while (inc16(display_scratch_3) != LIVE + 4);
}

/*
 * @routine C2:B62D BattleGfxCheckByteToSaved
 * WHAT IT DOES: Writes the check byte of a member's saved cursors.
 * HOW: The negative of the sum of the 24 bytes at $14, to the row after them at $10.
 * WAITS: no.
 * Entry: $14 the member's column in battle, $10 the one it is kept in. Exit: nothing.
 */
void BattleGfxCheckByteToSaved(void)
{
    u8 check = check_byte(display_scratch_3);

    wr8(in_column(display_scratch_1, CHECK_ROW), check);
}

/*
 * @routine C2:B641 BattleGfxCopyCursorColumn
 * WHAT IT DOES: Copies a member's cursors to where they are kept.
 * HOW: 24 bytes, four apart.
 * WAITS: no.
 * Entry: $14 the member's column in battle, $10 the one it is kept in. Exit: nothing.
 */
void BattleGfxCopyCursorColumn(void)
{
    for (u16 row = 0; row != CHECK_ROW; row += COLUMN_STEP) {
        wr8(in_column(display_scratch_1, row), rd8(in_column(display_scratch_3, row)));
    }
}

/*
 * @routine C2:B652 BattleGfxRestoreCursors
 * WHAT IT DOES: Brings back the menu cursors at the start of a battle.
 * HOW: Notes which characters are there, from $2EC6 and on, clears any kept column whose
 * check byte is wrong, then looks for each character among the kept ones, so that he may
 * stand at another place now.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRestoreCursors(void)
{
    wr8(cursor_characters, rd8(member_character));
    wr8(cursor_characters + 1, rd8(party_display_records + 56));
    wr8(cursor_characters + 2, rd8(party_display_records + 88));
    wr8(cursor_characters + 3, rd8(party_display_records + 120));
    wr16(display_scratch_1, SAVED);
    wr16(display_scratch_3, LIVE);
    do {
        if (BattleGfxSavedCursorsWrong()) {
            BattleGfxClearSavedCursors();
        }
        inc16(display_scratch_1);
    } while (inc16(display_scratch_3) != LIVE + 4);

    for (u16 member = 0; member != 4; member++) {
        BattleGfxCursorsOfCharacter(rd8(cursor_characters + member), member);
    }
}

/*
 * @routine C2:B69A BattleGfxCursorsOfCharacter
 * WHAT IT DOES: Gives a member the cursors that were kept for his character.
 * HOW: Looks for the number in the four at $02DC and copies that column's 23 bytes. Nothing
 * is done if the number is not there.
 * WAITS: no.
 * Entry: a the character's number, x the member. Exit: nothing. X is kept.
 */
void BattleGfxCursorsOfCharacter(u8 a, u16 x)
{
    u16 column;

    wr8(display_scratch_5, a);
    for (column = 0; column != 4; column++) {
        u8 number = rd8(saved_cursor_characters + column);

        if (number == rd8(display_scratch_5)) {
            break;
        }
    }
    if (column == 4) {
        return;
    }
    wr8(display_scratch_6, NUMBER_ROW / COLUMN_STEP);
    do {
        wr8(command_cursor + x, rd8(saved_menu_cursors + column));
        column += COLUMN_STEP;
        x += COLUMN_STEP;
    } while (dec8(display_scratch_6) != 0);
}

/*
 * @routine C2:B6C6 BattleGfxClearSavedCursors
 * WHAT IT DOES: Empties a column of the kept cursors.
 * HOW: The cursors become 0, the character's number and the check byte $FF.
 * WAITS: no.
 * Entry: $10 the column. Exit: nothing.
 */
void BattleGfxClearSavedCursors(void)
{
    for (u16 row = 0; row != NUMBER_ROW; row += COLUMN_STEP) {
        wr8(in_column(display_scratch_1, row), 0);
    }
    wr8(in_column(display_scratch_1, NUMBER_ROW), 0xFF);
    wr8(in_column(display_scratch_1, CHECK_ROW), 0xFF);
}

/*
 * @routine C2:B6DE BattleGfxSavedCursorsWrong
 * WHAT IT DOES: Tells whether a column of the kept cursors is damaged.
 * HOW: Works out the check byte again and compares.
 * WAITS: no.
 * Entry: $10 the column. Exit: true if it is wrong.
 */
bool BattleGfxSavedCursorsWrong(void)
{
    u8 check = check_byte(display_scratch_1);

    return check != rd8(in_column(display_scratch_1, CHECK_ROW));
}
