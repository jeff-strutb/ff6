# The battle's frame, the party's figures, setting up: what has no native form of its own

Every other routine of the twenty-five record files is named in the native file of the same name, by itself or in the
header of the routine it is merged into. Doors from one bank to another are merged with what they lead to.

Merged into another routine:

- C1:1BC7 BattleGfxDrawRoundWindow: a call to C2:D8DD; the animations call BattleGfxRoundWindow (btlgfx_anim_screen)
  themselves
- C1:1BCC BattleGfxDrawTriangleWindow: the same for C2:DA6D and BattleGfxTriangleWindow
- C1:0640 BattleGfxSendTileStrip: sent the tiles of a damage number; who makes the number (btlgfx_acts) writes them
  where they are shown
- C1:1867 BattleGfxMultiplyWordByByte: a multiplication is written as one
- C1:18B0 BattleGfxMultiplyBytesByShifts: the same
- C1:18CA BattleGfxStartMultiply: the same
- C1:18D5 BattleGfxMultiplyBytesFar: the same
- C1:18D9 BattleGfxMultiplyBytes: the same
- C1:18F4 BattleGfxMultiplyWordByByteLow: the same
- C2:B8F3 BattleGfxDivideWords: a division is written as one
- C1:1A09 BattleGfxBitOfNumber: a shift
- C1:1A0F BattleGfxNumberOfBit: the number itself is kept

Hardware only:

- Parts of routines that are named: the settings of screen, memory and transfers in BattleGfxStartDisplay,
  BattleGfxSetUpBattle, BattleGfxSendFrame and BattleGfxFrameInterrupt; the lock that kept the interrupt from running
  inside itself; the nine sprites that all stood on one spot behind the others.

Nothing reaches it:

- C1:1889 BattleGfxMultiplyWords
- C1:1928 BattleGfxFillMapTile1EEByScratch
- C1:30C0 BattleGfxOutlineKeptPicture

New here, without a routine in the record:

- The start routines of the files (video_memory_start, figure_places_start and so on). BattleGfxStartDisplay calls
  them, then the start routine of every other part of the display.
- frame_has_passed (frame_services.c): lets the main program go on after the frame's work.

In another form:

- The routines that put together a pose while a member vanishes or comes back are one, which goes line by line.
- The frame's work is one plain routine (system_frame_work). It runs before the main program in each frame, and never
  inside it.
- Tiles, maps and colours are written where they are shown. What is meant to be seen coming in over several frames
  still does: a row of a window, a member's pose, a piece of the moving signs.
- The note that a sound command is under way is gone: a request to the sound is whole.

Left out, since nothing reads it: bit 6 of the settings at $1D4F, and the note that the first set of targets is in use.

Other than in the original:

- Sprites have places with a sign, so that nothing that leaves the screen on one side comes in on the other.
- The bugs that are fixed are in ORIGINAL_BUGS.md.
