# Enemies' pictures, backgrounds, scenes: what has no native form of its own

Every other routine of the seventeen record files is named in the native file of the same name, by itself or in the header of the
routine it is merged into. Doors from one bank to another are merged with what they lead to.

Done by the converter:

- C2:FF6D BattleGfxUnpack: tiles and maps are unpacked when the data is made (so packed_data.c has no native file)
- C1:1E2F BattleGfxUnpackToBuffer: with it
- C1:20FF BattleGfxAddPictureBase: a picture names its first tile
- C1:2153 BattleGfxReadShape: a picture has its size and its rows

Hardware only:

- C2:AFA3 BattleGfxBuildSpriteBitTables: packed the sprites' high bits
- C1:B04F BattleGfxWaitLowLineOnce: waited for a line of the screen; a frame is shown whole

Left out:

- C2:B13D BattleGfxBackgroundStill: did nothing; the default of the switch in BattleGfxBackgroundFrame
- C1:FFF6 BattleGfxSceneNothing: did nothing; the converter leaves its command out
- C1:1FE1 BattleGfxClearLayerMap1EE: emptied the map for layer 3; BattleGfxSendLayer3Map (anim_player) does so itself
- C2:E7A7 BattleGfxScriptStartThread: no script of leaving or coming has its command

New here, without a routine in the record: BattleGfxEnemiesClear (saved_looks.c), this part's state at a battle's start;
BattleGfxOpenPictureStart (battle_tables.c), which the setting up did in place; scene_act_set (scene_script.c), who acts on whom.

In another form:

- The short scripts of enemies who leave or come were each: get ready, load one attack, play it. They are rows of a table now
  (EnemyMotion), and enemy_leave_and_come.c has one routine for them.
- A scene is a list of steps (SceneStep) with their operands in fields.
- The four lists of sprites for each enemy, plain and mirrored, are one, and enemy_part_place turns a part over.
- The mask of sprite bits at the depth order was always full and is gone.
- In mode 7 a picture's tiles and map are there at once; the eight frames that sending them took still pass.

Other than in the original, with no difference on the screen expected:

- Cells that are to show nothing name the one empty tile (TILE_EMPTY); the original used tiles that happened to be empty. A
  background's cell that names a tile the background does not have is empty too.
- A next background has tiles of its own, and does not lie over the sprites' or the windows'.
- The colours of the party are put to full once more at the end of their return from black; the figures' own work did so before.

The bugs that were fixed are in build/ff6/native/bugs/btlgfx_enemies.md.
