/* cursor_memory.c: where the cursors of the battle menus were, kept from one battle to the next. */
#include <string.h>

#include "btlgfx/btlgfx_menus.h"

MenuCursors menu_cursors[MEMBERS];

static u8 cursor_characters[MEMBERS];   /* $896B: whose menu_cursors are, as at the battle's start */

/* Kept while the game runs; the battle's start does not clear them. */
static MenuCursors saved_menu_cursors[MEMBERS];         /* $0280 */
static u8 saved_cursor_characters[MEMBERS];             /* $02DC: whose they are */

/*
 * @routine C2:B60D BattleGfxSaveCursors
 * @routine C2:B641 BattleGfxCopyCursorColumn
 * WHAT IT DOES: Keeps the menu cursors of all four members for the next battle, with the
 * characters they belong to.
 */
void BattleGfxSaveCursors(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        saved_menu_cursors[member] = menu_cursors[member];
        saved_cursor_characters[member] = cursor_characters[member];
    }
}

/*
 * @routine C2:B69A BattleGfxCursorsOfCharacter
 * WHAT IT DOES: Gives a member the cursors that were kept for his character; nothing if there
 * are none.
 */
static void BattleGfxCursorsOfCharacter(u8 character, u8 member)
{
    for (u8 saved = 0; saved < MEMBERS; saved++) {
        if (saved_cursor_characters[saved] == character) {
            menu_cursors[member] = saved_menu_cursors[saved];
            return;
        }
    }
}

/*
 * @routine C2:B652 BattleGfxRestoreCursors
 * WHAT IT DOES: Brings back the menu cursors at the start of a battle. They go by character,
 * so he may stand at another place now.
 */
void BattleGfxRestoreCursors(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        cursor_characters[member] = member_looks[member].character;
        BattleGfxCursorsOfCharacter(cursor_characters[member], member);
    }
}

void BattleGfxForgetCursors(void)
{
    memset(menu_cursors, 0, sizeof menu_cursors);
    memset(saved_menu_cursors, 0, sizeof saved_menu_cursors);
}
