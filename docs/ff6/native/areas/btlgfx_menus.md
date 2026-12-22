# The battle's menus: what has no native form of its own

Every other routine of the twenty record files is named in the native file of the same name, by itself or in the header
of the routine it is merged into.

Without a native form:

- C1:54AA BattleGfxFrameMoveOn: it moved a place in a map's memory on by a row; a cell is found by its row now
- C1:8839 BattleGfxShortListDown, C1:8857 BattleGfxShortListUp, C1:886F BattleGfxShortListScrollThen: the list of tools
  never scrolls, all eight are in its window
- C1:8E45 BattleGfxHandEntryOfMember: hand_items[hand][member]
- C2:B62D BattleGfxCheckByteToSaved, C2:B6C6 BattleGfxClearSavedCursors, C2:B6DE BattleGfxSavedCursorsWrong: the kept
  cursors had a check byte that told whether they were damaged; a variable of the program needs none

Moved: C1:4B68 BattleGfxGrayBit is in btlgfx_menus.h.

Merged, several into one, with all their names in its header:

- the routines that scroll the lists of spells, lores, rages and things to throw: list_scroll_down and list_scroll_up
- the steps that only open or close a window: menu_step_window, with a table of the windows
- BattleGfxPickItems and its four parts; BattleGfxListThrow and BattleGfxListTools with their second halves
- the symbols of the three reels; a row's text into its cells (draw_row)
- C1:4903 BattleGfxDrawSlotReel: slot_reels_show
- the jump tables of the menu's steps and of the commands, and those of the two lists that were made in two parts, are
  arrays of functions or plain conditions

New here, without a routine in the record: BattleGfxMenusStart (menu_setup.c), this part's state at a battle's start;
menu_step_now (menu_steps.c); list_slide_show (menu_list_scroll.c).

Tables that are program text now: the columns of the reels, the texts' offsets, which places of a row's text are filled
in.

Other than in the original:

- The reels are not drawn once a battle as three strips of 32 rows. Only the pictures in sight are, each time they turn,
  and the columns' scrolls go by the lines of a picture. What is seen is the same.
- The next menu is not waited for when the display is busy: the next frame asks again.
- The original's bugs that are resolved here are in ORIGINAL_BUGS.md.
