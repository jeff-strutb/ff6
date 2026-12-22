# The ending's steps, cast, credits and figures: what has no native form of its own

No native form:

- C3:C576 EndingScreenOff: only the hardware; the screen itself is `picture.off`
- C3:C586 EndingAskNothing: only the hardware
- D4:CF3B EndingMemoryKeep, D4:CF4B EndingMemoryPutBack: nothing of the caller's is overwritten
- C3:DD73 EndingClearVideo: EndingSceneRun empties the menus' three maps, menu_sprites and the names' letters
- C3:DD61 EndingUnpack: the converter unpacks
- C3:DD86 EndingSendTilesWidened: the converter makes the letters' tiles
- C3:DDB9 EndingSendWords: maps are written as cells
- C3:CFE5 EndingTaskCountDown: `task->counter--` where it was called

The converter makes the credits' words into pictures (tools/convert/ending_figures.py):

- C3:D96D EndingTextsProducer
- C3:D983 EndingTextsDirector
- C3:D999 EndingTextsPlanners
- C3:D9AF EndingTextsDesigners
- C3:D9C5 EndingTextsEngineers
- C3:D9DB EndingTextsThanks
- C3:D9E6 EndingTextsLastNames
- C3:D9F1 EndingLargeTexts
- C3:D9FA EndingSmallTexts
- C3:DBC8 EndingWordsBuildSmall
- C3:DBE8 EndingWordsBuildLarge
- C3:DC08 EndingWordsLookSmall
- C3:DC0E EndingWordsLookLarge
- C3:DCBC EndingWordBuildSmall
- C3:DCD1 EndingWordBuildLarge
- C3:DD02 EndingWordAddLetter
- C3:DD25 EndingWordWriteCount
- C3:DD31 EndingWordBegin

Nothing calls it, by the record:

- C3:CFEF EndingTaskSetCount
- C3:E88A EndingSceneDriftStep
- C3:E9DB EndingFigureStartFront

Merged into another routine:

- C3:C5A5 EndingLoop: EndingSceneRun (ending_steps.c)
- C3:E269 EndingStop: EndingStepGone (ending_steps.c)
- C3:E08F EndingFullNameTaskStart: EndingFullNameStart (ending_cast_names.c)
- C3:E2B2 EndingShadowOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E319 EndingCyanOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E364 EndingEdgarOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E3FD EndingMogOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E459 EndingGogoOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E513 EndingGauOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E564 EndingTerraOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E5B7 EndingLockeOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E651 EndingRelmOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E69C EndingStragoOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E794 EndingSetzerOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E804 EndingUmaroOwnName: EndingOwnNameStep (ending_cast_scene_steps.c)
- C3:E2C1 EndingShadowFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E328 EndingCyanFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E40C EndingMogFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E47C EndingGogoFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E660 EndingRelmFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E6AB EndingStragoFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E7A3 EndingSetzerFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E813 EndingUmaroFullName: EndingFullNameStep (ending_cast_scene_steps.c)
- C3:E373 EndingEdgarFullName: EndingFullNameStepFirst (ending_cast_scene_steps.c)
- C3:E5C6 EndingLockeFullName: EndingFullNameStepFirst (ending_cast_scene_steps.c)
- C3:E337 EndingCyanOut: EndingOutStep (ending_cast_scene_steps.c)
- C3:E3CD EndingSabinOut: EndingOutStep (ending_cast_scene_steps.c)
- C3:E48B EndingGogoOut: EndingOutStep (ending_cast_scene_steps.c)
- C3:E6BA EndingStragoOut: EndingOutStep (ending_cast_scene_steps.c)
- C3:E2D0 EndingShadowOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E41B EndingMogOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E534 EndingGauOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E585 EndingTerraOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E61E EndingCelesOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E66F EndingRelmOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E822 EndingUmaroOut: EndingOutStepDrifting (ending_cast_scene_steps.c)
- C3:E3A2 EndingEdgarNameGone: EndingFirstNameGone (ending_cast_scene_steps.c)
- C3:E5F5 EndingLockeNameGone: EndingFirstNameGone (ending_cast_scene_steps.c)
- C3:DA03 EndingCardProducer: show_cards (ending_credits.c)
- C3:DA0E EndingCardDirector: show_cards (ending_credits.c)
- C3:DA19 EndingCardMainProgrammer: show_cards (ending_credits.c)
- C3:DA24 EndingCardGraphicDirectorFirst: show_cards (ending_credits.c)
- C3:DA2F EndingCardGraphicDirectorSecond: show_cards (ending_credits.c)
- C3:DA3A EndingCardMusic: show_cards (ending_credits.c)
- C3:DA45 EndingCardImageDesign: show_cards (ending_credits.c)
- C3:DA50 EndingCardBattlePlanner: show_cards (ending_credits.c)
- C3:DA5B EndingCardFieldPlanner: show_cards (ending_credits.c)
- C3:DA66 EndingCardEventPlanner: show_cards (ending_credits.c)
- C3:DA71 EndingCardEffectProgrammer: show_cards (ending_credits.c)
- C3:DA7C EndingCardBattleProgrammer: show_cards (ending_credits.c)
- C3:DA87 EndingCardSoundProgrammer: show_cards (ending_credits.c)
- C3:DA92 EndingCardEffectDesigner: show_cards (ending_credits.c)
- C3:DA9D EndingCardFieldDesignerFirst: show_cards (ending_credits.c)
- C3:DAA8 EndingCardFieldDesignerSecond: show_cards (ending_credits.c)
- C3:DAB3 EndingCardFieldDesignerThird: show_cards (ending_credits.c)
- C3:DABE EndingCardMonsterDesigner: show_cards (ending_credits.c)
- C3:DAC9 EndingCardObjectDesigner: show_cards (ending_credits.c)
- C3:DAD4 EndingCardSoundEngineer: show_cards (ending_credits.c)
- C3:DADF EndingCardSoundEffectFirst: show_cards (ending_credits.c)
- C3:DAEA EndingCardSoundEffectSecond: show_cards (ending_credits.c)
- C3:DAF5 EndingCardRemakePlanner: show_cards (ending_credits.c)
- C3:DB00 EndingCardSystemEngineerFirst: show_cards (ending_credits.c)
- C3:DB0B EndingCardSystemEngineerSecond: show_cards (ending_credits.c)
- C3:DB16 EndingCardExecutiveProducer: show_cards (ending_credits.c)
- C3:DB21 EndingCardTestCoordinator: show_cards (ending_credits.c)
- C3:DB2C EndingCardThanksFirst: show_cards (ending_credits.c)
- C3:DB37 EndingCardThanksSecond: show_cards (ending_credits.c)
- C3:DB42 EndingCardThanksThird: show_cards (ending_credits.c)
- C3:DB4D EndingCardThanksFourth: show_cards (ending_credits.c)
- C3:DB58 EndingCardThanksFifth: show_cards (ending_credits.c)
- C3:DB63 EndingCardThanksSixth: show_cards (ending_credits.c)
- C3:DB6E EndingCardLastFirst: show_cards (ending_credits.c)
- C3:DB79 EndingCardLastSecond: show_cards (ending_credits.c)
- C3:DB84 EndingCardLastThird: show_cards (ending_credits.c)
- C3:DB8F EndingCardLastFourth: show_cards (ending_credits.c)
- C3:DB9A EndingWordsLastGroup: show_cards (ending_credits.c)
- C3:DC4C EndingWordsLineBegin: EndingWordsTask (ending_credit_words.c)
- C3:DC84 EndingWordsLineRun: EndingWordsTask (ending_credit_words.c)
- C3:DE8C EndingDriftTimedBegin: EndingDriftTimedTask (ending_drifting_sprites.c)
- C3:DE94 EndingDriftTimedRun: EndingDriftTimedTask (ending_drifting_sprites.c)
- C3:DEB3 EndingDriftBegin: EndingDriftTask (ending_drifting_sprites.c)
- C3:DEBB EndingDriftRun: EndingDriftTask (ending_drifting_sprites.c)
- C3:DEFD EndingFullNameEnd: EndingFullNameTask (ending_drifting_sprites.c)
- C3:DEFF EndingFullNameBegin: EndingFullNameTask (ending_drifting_sprites.c)
- C3:DF13 EndingFullNameRun: EndingFullNameTask (ending_drifting_sprites.c)
- C3:DF1B EndingFullNameRise: EndingFullNameTask (ending_drifting_sprites.c)
- C3:DF23 EndingFullNameStand: EndingFullNameTask (ending_drifting_sprites.c)
- C3:DF2A EndingFullNameLeave: EndingFullNameTask (ending_drifting_sprites.c)
- C3:EA68 EndingFigureSetDown: start_standing (ending_figures_start.c)
- C3:EA6C EndingFigureWithLayer: start_standing (ending_figures_start.c)
- C3:E97A EndingSetzerFigureStart: EndingSetzerFigures (ending_figures_start.c)
- C3:EAF5 EndingSmallFigureWalksAtOnce: EndingUmaroSmallFigures (ending_figures_start.c)
- C3:E4AB EndingGogoColoursWait: EndingGogoColoursTask (ending_figures_tasks.c)
- C3:E4BA EndingGogoColoursIn: EndingGogoColoursTask (ending_figures_tasks.c)
- C3:E4DF EndingGogoColoursOut: EndingGogoColoursTask (ending_figures_tasks.c)
- C3:EBF0 EndingSmallFigureHopStep: EndingSmallFigureHop (ending_figures_tasks.c)
- C3:EB97 EndingSmallFigureWalk: EndingSmallFigureTask (ending_figures_tasks.c)
- C3:EBD0 EndingSmallFigureStand: EndingSmallFigureTask (ending_figures_tasks.c)
- C3:EC3F EndingRowFigureStart: row_of_figures (ending_figures_tasks.c)
- C3:EC50 EndingRelmFiguresBegin: row_of_figures (ending_figures_tasks.c)
- C3:EC67 EndingRelmFiguresRun: row_of_figures (ending_figures_tasks.c)
- C3:ECB6 EndingCyanFiguresBegin: row_of_figures (ending_figures_tasks.c)
- C3:ECCD EndingCyanFiguresRun: row_of_figures (ending_figures_tasks.c)
- C3:ED1C EndingPlayOnceBegin: EndingPlayOnceTask (ending_figures_tasks.c)
- C3:ED29 EndingPlayOnceRun: EndingPlayOnceTask (ending_figures_tasks.c)
- C3:ED41 EndingEdgarFigureBegin: EndingEdgarFigureTask (ending_figures_tasks.c)
- C3:ED6D EndingEdgarFigureRun: EndingEdgarFigureTask (ending_figures_tasks.c)
- C3:E85A EndingMosaicBegin: EndingMosaicTask (ending_scene_drift.c)
- C3:E865 EndingMosaicRun: EndingMosaicTask (ending_scene_drift.c)
- C3:CB70 EndingSwayerBegin: EndingSwayerTask (ending_sprites.c)
- C3:CB87 EndingSwayerMove: EndingSwayerTask (ending_sprites.c)
- C3:CB5F EndingSwayerStart: start_swayers (ending_sprites.c)
- C3:CBCE EndingBobberBegin: EndingBobberTask (ending_sprites.c)
- C3:CBE6 EndingBobberMove: EndingBobberTask (ending_sprites.c)
- C3:CC81 EndingArcBegin: EndingArcTask (ending_sprites.c)
- C3:CCA8 EndingArcMove: EndingArcTask (ending_sprites.c)
- C3:CE00 EndingFlyerBegin: EndingFlyerTask (ending_sprites.c)
- C3:CE1F EndingFlyerMove: EndingFlyerTask (ending_sprites.c)
- C3:CE33 EndingFlyerLeave: EndingFlyerTask (ending_sprites.c)
- C3:D000 EndingFloaterBegin: EndingFloaterTask (ending_sprites.c)
- C3:D00B EndingFloaterMove: EndingFloaterTask (ending_sprites.c)

## Steps that no scene of the story asks for

The original's table of steps names a routine for every number from 0 to 138. The native table leaves out 6, 7, 8,
14, 15, 18, 19, 22, 23, 25 to 27, 29 to 31, 34 to 39, 44, 49, 54, 55, 57 to 59, 78, 84 to 89, 94 to 99, 107 to 109,
114 to 119 and 124 to 129. They name EndingBandsTask, EndingLettersFadeOut, EndingSceneDesignersOpen,
EndingWaitThenOver, EndingFlyerTask, EndingSceneLastNamesOpen, EndingColoursAlike, EndingDrawAwayTask and, for most,
EndingSceneCredits.

How this is known:

- A scene's first step is the byte behind event command 0xBA, and nothing else sets it. In both cartridges the command
  stands 24 times in the events of the ending, from CA:138D to CA:2C6C and at CA:36EA, at the same places in both, with
  45, 50, 130, 64, 60, 135, 70, 80, 100, 90, 110, 40, 120, 74, 2, 4, 5, 9, 12, 16, 20, 24, 28 and 32.
- Every other byte 0xBA in the events' banks (CA:0000 to CC:E5FF) with a number up to 138 behind it, 84 in the US
  cartridge and 72 in the Japanese, was looked at with the bytes before it: each reads as part of another command (a
  sound's or a message's number, a flag, the place of a jump or a call). The scripts were not followed command by
  command from their beginnings, so this is a reading and not a proof.
- From these 24 the steps go on by themselves: each routine of the record that writes the step was followed, and none
  leads to a number left out.

A number that is left out ends the scene at once. In the original it would run the routine named.

## Not the same as the original

- What the main program changes is seen in the same frame, not after the next vertical blank.
- The original's bugs are fixed. Those of this part: Gogo's figure waits its 180 frames, the arc of the designers' scene
  begins where it should, the four figures of Setzer's scene have their places and are not in step, and the puffs and
  the names begin with nothing of an earlier task in their numbers.
- The small swaying sprites begin at bytes of the original's own program, picked by their tasks' places. The converter
  takes the six bytes for the places they have when they are the first tasks of their group, as they are in all three
  scenes.
