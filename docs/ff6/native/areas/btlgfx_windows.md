# The battle's windows, their texts and motion: what has no native form of its own

Every other routine of the ten record files is named in the native file of the same name, by itself or in the header of
the routine it is merged into.

Merged into a routine of another part:

- C1:4B1A BattleGfxDrawText: BattleGfxDrawLineHp, BattleGfxDrawLineMp and BattleGfxDrawLineGauge (targets); the texts had
  numbers only because they were all drawn by one routine

Left out, nothing calls them:

- C1:410B BattleGfxLoadGreys
- C1:4127 BattleGfxLoadTurnedColours
- C1:4140 BattleGfxBlackTextColours

New here, without a routine in the record: BattleGfxWindowsStart (window_look.c), this part's state at a battle's start,
with the shade of the windows' rows that the display's setting up made; window_ready_map_ask (window_frames.c), which
takes the place of a number the frame's work looked at; finish_window_send (window_layout.c).

Tables that are program text now: the frames' sizes and places, the outlines' lines, the places of the text blocks and
the list of window jobs.

Other than in the original:

- A window that is put together while the one before is still on its way to the screen no longer waits for that. The one
  before is put there whole at once. A redrawn menu can so come some frames sooner.
- Row and Def. at the first command reached one row above their window's map, a blank one. That row is left out.
- The Japanese routine for wide attack names, which no code leads to, is the same as the US one.
- The original's bugs that are resolved here are in ORIGINAL_BUGS.md.
