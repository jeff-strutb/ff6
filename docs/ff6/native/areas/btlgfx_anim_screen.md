# Lines, colours and the screen in the battle's animations: what has no native form of its own

Nothing calls them in the original, or no script has them:

- C1:6B5C BattleGfxTurnSwing: never called
- C1:6B6D BattleGfxWidenSwing: never called
- C1:6B7E BattleGfxSwingAcross: never called
- C1:6B8A BattleGfxSwingDown: never called
- C1:CB4E BattleGfxAnimSlantLines: no script has the command
- C2:DD71 BattleGfxSlantLines: only that command calls it

Done elsewhere:

- C1:6D09 BattleGfxMakeDistanceTable: the converter makes the table, `line_distances`
- C2:BBE6 BattleGfxLookRandom: the same as BattleGfxRandom, with the same count
- C2:D8DD BattleGfxRoundWindowFar: a door; its callers use BattleGfxRoundWindow
- C2:DA6D BattleGfxTriangleWindowFar: a door; its callers use BattleGfxTriangleWindow

Merged, with the tag at the routine that stands for them:

- C1:02FA, C1:0373 and C1:0347, the tables for lines that are asked for, in what BattleGfxShowLines does each frame; C1:03A2
  BattleGfxStartHdma in BattleGfxAnimScreenStart; C1:03FB BattleGfxPickScrollTables in the same frame's scrolls
- C1:0D7D BattleGfxMakeWaveTable and C1:0D91 BattleGfxWriteWave in BattleGfxMakeWaveTables
- C1:6BCC BattleGfxMultiplyFraction and C1:6BFF BattleGfxSineTimesByteForWaves in BattleGfxSineTimes; C2:DD1D BattleGfxScaledSine in
  BattleGfxSineTimesByte
- C1:E055, C1:E072, C1:E08F and C1:E0AC, the shorter way of a line, in BattleGfxAnimLineAhead
- C1:FC81 BattleGfxSpreadColourLevels in BattleGfxSubtractColour; the routines that show one group of colours lighter or darker in two
- C1:EF7D BattleGfxAnimWriteWaveWithScroll in BattleGfxAnimWriteWave
- C2:BC38, C2:BC81, C2:BC99, C2:BCB7, C2:BCE3, C2:DD53, C2:BBB4, C2:BBCF and C2:BC08, the works behind doors in the other bank, in the
  commands themselves
- C2:D86E BattleGfxRoundSecondEighth in BattleGfxRoundPlain; C2:D81E BattleGfxRoundAroundZero in BattleGfxBendWindowLines; the six routines
  that set the waves' sizes in BattleGfxDrawRoundShape
- C2:DB6A and C2:DC19, the sides of the triangle, in one

Not kept: the pause of the background's shaking (`background_shake_off`), which nobody ever sets; the angles and sizes of 15 more swings, which
nothing uses; the requests for new line tables, but for the one that ends the opening's (`line_effects_on`).

What is not the same as the original, besides the bugs in ORIGINAL_BUGS.md:

- What changes from line to line is given to the picture whole, once a frame. Nothing waits for a line of the screen.
- The colour of a line is whole. A command that lights one part alone takes the others from the line above, which comes to the same.
- Light from the edges leaves the first line of the windows alone.
- Scripts that put a picture into the fifth quarter of layer 1's map mean a second map that the layer is then switched to. Here it is the first
  quarter of the one map.
- Layer 1 shows the background's map through one put together each frame from the background's rows and its own rows for the windows.
- The shape of the effect's window has 512 lines and not 256.

What the scripts ask for: all scripts of both versions were read command by command, 650 of the later version and 649 of the Japanese one, with
the 247 bytes in each that nothing reaches. The Japanese scripts are the same but for their places, and the last, number 649, is missing. They
have no value that the others lack. In both, these are all there are:

- Layer 1's map (0x80 0x46): 0x61 is the background's; 0x28 and 0x0C are its own
- The picture's mode (0x80 0x40): 1 and 7
- Windows (0x80 0x45 and 0x80 0x57): 0x33, 0x3C and 0xCC
- Shapes of the round window (0x80 0x58): 6 and 7
- Layers shown (0x80 0x3E): 0x10, 0x11, 0x12, 0x13, 0x16, 0x17 and 0x1E
- Layer 1's tiles (0x80 0x47): 0x10 and 0x11
- Scroll patterns (0xAD): 0, 3, 6 and 8 for layer 1; 2, 5 and 7 for layer 3
- Quarters of the map (0xEA): 1, 2 and 3 for both layers, 0 and 4 for layer 1 alone; 4 is the fifth quarter told of above, in animation 219
- Slanted lines (0x80 0x6E): in no script
