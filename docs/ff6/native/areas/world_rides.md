# World map, scripts, scenes and the Serpent Trench: what has no native form of its own

Merged into another routine:

- EE:7093 WorldRideScriptNextCommand: merged into WorldRideScriptStep (ride_script_run.c)
- EE:709C WorldRideScriptDoCommand: the same
- EE:70A6 WorldRideScriptRest: the same; it was only the way out
- EE:74A4 WorldRideScriptFarFlight: the same
- EE:7551 WorldRideScriptSplitPalette: the same; it only calls WorldPaletteSplit
- EE:7568 WorldRideScriptTwoBlasts: the same; it only calls the scene
- EE:7574 WorldRideScriptRayAndBlasts: the same
- EE:7580 WorldRideScriptFlightCrosses: the same
- EE:75BA WorldRideScriptSwingingBeams: the same
- EE:74B0 WorldRideScriptBeamOther: merged into WorldRideScriptBeam, which is told the way of the sweep
- EE:73A2 WorldRideScriptLoadMapDark: merged into WorldRideScriptLoadMap
- EE:7107 WorldRideScriptJumpIfAny, with EE:7C06 WorldWalkScriptJumpIfAny: WorldScriptJumpIfAny (world_script_branch.c)
- EE:7181 WorldRideScriptJumpIfAll, with EE:7C80 WorldWalkScriptJumpIfAll: WorldScriptJumpIfAll
- EE:7292 WorldRideScriptFlagSet, with EE:7D46 WorldWalkScriptSetFlag: WorldScriptSetFlag
- EE:72BB WorldRideScriptFlagClear, with EE:7D6F WorldWalkScriptClearFlag: WorldScriptClearFlag
- EE:727B WorldRideScriptMoveAirship, with EE:7D2F WorldWalkScriptMoveAirship: WorldScriptMoveAirship
  (world_script_orders.c)
- EE:7402 WorldRideScriptFadeIn, with EE:7F0E WorldWalkScriptFadeIn: WorldScriptFadeIn
- EE:740B WorldRideScriptFadeOut, with EE:7F17 WorldWalkScriptFadeOut: WorldScriptFadeOut
- EE:7439 WorldRideScriptHideSmallMap, with EE:7F1E WorldWalkScriptHideSmallMap: WorldScriptHideSmallMap
- EE:7461 WorldRideScriptShowSmallMap, with EE:7F33 WorldWalkScriptShowSmallMap: WorldScriptShowSmallMap
- EE:7473 WorldRideScriptWait, with EE:7F45 WorldWalkScriptPause: WorldScriptPause
- EE:7E4C WorldWalkScriptLoadMapDark: merged into WorldWalkScriptLoadMap
- EE:790D WorldWalkScriptNext, EE:7920 WorldWalkScriptFrameDone: merged into WorldWalkScriptFrame (world_script_run.c)
- EE:7DDE WorldWalkScriptShowParty, EE:7DE9 WorldWalkScriptHideParty: merged into WorldWalkScriptDispatch
- EE:7D9E WorldWalkScriptTurnUp, EE:7DAE WorldWalkScriptTurnRight, EE:7DBE WorldWalkScriptTurnDown,
  EE:7DCE WorldWalkScriptTurnLeft: one routine, WorldWalkScriptTurn
- EE:79D5 WorldWalkScriptStepUpRight, EE:7A04 WorldWalkScriptStepDownRight, EE:7A2E WorldWalkScriptStepDownLeft,
  EE:7A5D WorldWalkScriptStepUpLeft, EE:7A8C WorldWalkScriptStepUpUpRight, EE:7ABC WorldWalkScriptStepUpRightRight,
  EE:7AEE WorldWalkScriptStepDownRightRight, EE:7B19 WorldWalkScriptStepDownDownRight,
  EE:7B44 WorldWalkScriptStepDownDownLeft, EE:7B76 WorldWalkScriptStepDownLeftLeft,
  EE:7BA6 WorldWalkScriptStepUpLeftLeft, EE:7BD6 WorldWalkScriptStepUpUpLeft: one routine with a list of the twelve
  steps,
  WorldWalkScriptStepAslant (world_script_steps.c)
- EE:7D02 WorldWalkScriptSpeedSlowest, EE:7D0B WorldWalkScriptSpeedSlow, EE:7D14 WorldWalkScriptSpeedMiddle,
  EE:7D1D WorldWalkScriptSpeedFast, EE:7D26 WorldWalkScriptSpeedFastest: one routine, WorldWalkScriptSpeed
- EE:31F6 WorldTrenchOrderNone, EE:327A WorldTrenchOrderBattleFirst, EE:32C8 WorldTrenchOrderBattleSecond,
  EE:3316 WorldTrenchOrderBattleSet, EE:3356 WorldTrenchOrderEnd: one routine, WorldTrenchDoOrder (trench_orders.c)
- EE:AA35 WorldPictureLines: merged into WorldPictureVblank (bitmap_scene_interrupts.c)

The converter does it (tools/convert/world_rides.py):

- EE:9A05 WorldTunnelSpreadPictures

Nothing reaches it, as no step of the Serpent Trench's course has the order, in either version:

- EE:31F9 WorldTrenchOrderFork
- EE:3217 WorldTrenchOrderSkip
- EE:3232 WorldTrenchOrderTurnUp
- EE:3257 WorldTrenchOrderTurnDown
- EE:334A WorldTrenchOrderSpareFirst
- EE:334D WorldTrenchOrderSpareSecond
- EE:3350 WorldTrenchOrderSpareThird
- EE:3353 WorldTrenchOrderSpareFourth

The original's faults in these files are put right; each is listed with the native routine in ORIGINAL_BUGS.md. Where
the native game shows something else for it:

- The Serpent Trench keeps still at the end, and draws its two battles by chance with the
  count saved with the game.
- The pause after the castle has dived lasts its 16 rounds.
- The scene of the ray and the blasts goes dark at its end. Swinging beams and discs of light are drawn whole.
