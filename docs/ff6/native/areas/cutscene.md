# Cutscenes: what has no native form of its own

Merged into another routine:

- F0:54A5 CutsceneSine: merged into `wave_offset` (title_waves.c); it only looks the sine up
- F0:6ACF CutsceneShrinkShow: merged into CutsceneShrinkTask, which writes the scale straight into `picture`
- F0:5269 CutsceneTitleRestReturn (Japanese): merged into CutsceneTitleRest; an empty routine

Several small routines that are states of one task, or doors to one scene, stand together in one routine with all their
tags in its header.

Of the US version's title, which is not used: the title is the Japanese version's in both languages, and that one has no page
before it.

- F0:50F7 CutsceneNoticeLoop
- F0:5155 CutsceneNoticeStart
- F0:51A5 CutsceneNoticeWait
- F0:504E CutsceneScreenOff: merged into `picture_reset` where the other scenes call it

Hardware only:

- F0:5062 CutsceneSetInterrupts: `system_frame_work` in `run_scene` (scene_control.c) takes its place
- F0:7264 CutsceneEmptyInterrupt
- F0:7265 CutsceneFrameSend
- F0:72B0 CutsceneSpritesSend
- F0:72D5 CutsceneTilesSend: rows of maps are written straight into the maps
- F0:72FE CutsceneColoursSend
- F0:768B CutsceneSizeBitsAsCode
- F0:784F CutsceneVideoClear: every scene writes its own maps whole

The converter does it (tools/convert/cutscene.py):

- C2:6828 CutsceneUnpackProgram
- F0:7A01 CutsceneGraphicsUnpack
- F0:62CC CutsceneCopyWords
- F0:62DD CutsceneGroundLayMap
- F0:631B CutsceneGroundLayPiece
- F0:6348 CutsceneGroundTiles
- F0:6C7A CutsceneShrinkTiles
- F0:7A33 CutsceneMapSidesFill
- F0:7A4C CutsceneMapScreenFill

Nothing reaches it:

- F0:6FC9 CutsceneBurstMiddle, and its pictures
- F0:76A4 CutscenePicturesStepOldDoor
- F0:76AD CutscenePicturesStepOld
- the mirrored drawing in F0:75DA CutscenePictureDraw and F0:765D CutscenePiecePlace: no task ever asks for it

## Calls of others that are gone

- WorldDoorLowMemoryAside and WorldDoorLowMemoryBack, around the march and in it: they kept the caller's memory

## Not the same as the original

- What the main program changes is seen in the same frame, not after the next vertical blank: a scene is one frame
  earlier as a whole.
- The count of random bytes goes on from scene to scene. The world map, the battle and the menu of the original use the
  same place for something else, so there the title and the march can begin with another count.
- The faults of the original that are put right here are in docs/ff6/native/ORIGINAL_BUGS.md.
