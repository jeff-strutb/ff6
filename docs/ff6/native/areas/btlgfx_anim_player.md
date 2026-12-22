# The battle's animations: what has no native form of its own

Merged into another routine, or a table's form:

- C1:B11B BattleGfxClearSpareMap: `battle_map_empty`
- C1:CFC3 BattleGfxAnimSkipOne: inline in btlgfx_anim_player.h
- C1:AFFD BattleGfxSetColourMathFar: its callers use `BattleGfxFillColourArithmetic`

Doors to a command in the other bank; the table of commands names the command itself (anim_script_flow.c):

- C1:CB45 BattleGfxAnimSkipUnlessFlagged: BattleGfxSkipIfAsDrawn
- C1:CA35 BattleGfxAnimationEnemyAway: BattleGfxMoveEnemyAway
- C1:CAB5 BattleGfxAnimationSkipUnlessHome: BattleGfxSkipUnlessHome
- C1:CABA BattleGfxAnimationSkipIfEC10: BattleGfxSkipIfEC10
- C1:CABF BattleGfxAnimationPartyUp: BattleGfxPartyStepsDown
- C1:CAC4 BattleGfxAnimationPartyDown: BattleGfxPartyStepsUp
- C1:CAC9 BattleGfxAnimationPartyAbout: BattleGfxTurnParty
- C1:CACE BattleGfxAnimationSwapEnds: BattleGfxSwapEnds
- C1:CAD3 BattleGfxAnimationBendLayer: BattleGfxBendLinesUpward
- C1:CAD8 BattleGfxAnimationMemberCarried: BattleGfxCarryMember
- C1:CADD BattleGfxAnimationMemberPutDown: BattleGfxPutMemberDown

Nothing to do in the native game:

- C1:B004 BattleGfxWaitLowLine: a frame is drawn whole, so no change waits for a line of it
- C1:DB4D BattleGfxAnimWaitForLine: the same; the command only goes over its parameter
- C2:C0F2 BattleGfxScriptClearFlag2F52: nobody looks at the flag

No script has the command BattleGfxAnimSlantLines, so its place in the table is empty.

Merged, with its tag at the routine that stands for it: C1:9E37 and C1:9E7D, the middle of a layer's frames, in one; C1:A188
BattleGfxReadAnimationHeader in BattleGfxOpenAnimation; the ways to send tiles (C1:A1EC, C1:A3C5, C1:A46D) in animation_tiles.c; C1:B277,
C1:B2A1 and C1:B396 in the start of a slot; C1:C870, C1:C875 and C2:C081 in BattleGfxAnimRunCommand; C1:CA82 in BattleGfxAnimationDarken;
the far doors C1:9EC3, C1:B07B, C1:B106 and C1:B1BD.

Tables that are an index or a `switch` now: the columns of a mirrored map, the bit of each target, the first slot of each figure. The three
tables of commands are arrays of functions. The scripts' places are in `anim_pictures[].script`. Not kept: the number of the loaded
animation record, the pause between two starts (an argument now), and the mark that a slot's target is struck.

What is not the same as the original, besides the bugs in ORIGINAL_BUGS.md:

- A frame of an animation may have 32 sprites. The original's lists hold 20, and three animations of a single frame have 24, 27 and 32; they
  ran into the next list, which is empty then, so it did not show.
- Frames that belong to no animation are read as empty by the converter. Two of them have no end in the cartridge.
- Entries of the tile lists from number 0x2000 on are read as the original reads them, from too low a place. No frame uses one.
- A figure NOBODY is placed at 0, 0.
- An animation started past the last slot is left out. The original has no check there; no animation of the game does it.
