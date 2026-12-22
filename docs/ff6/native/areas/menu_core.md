# Menu, core: what has no native form of its own

Merged into another routine:

- C3:0012 MenuDoorC51C: a jump to EndingSceneRun (ending_steps.c), which event_screens.c calls itself
- C3:0018 MenuDoorD57F: a jump to EndingGroundForWorld (ending_scenes)
- C3:0630 MenuHandPlacesPointer: the places are an argument of MenuHandPlaceAcrossFirst and its like (menu_hand.c)
- C3:B20C MenuLetterSecondSet, C3:B213 MenuLetterThirdSet, C3:B21A MenuLetterFourthSet, C3:B221 MenuLetterAfterMark
  (Japanese version), C3:A8B0 MenuLetterSetEnd: the marks of the further sets are read by MenuLetterNext
  (description_text.c)
- C3:A94F MenuLetterShift, C3:A96F MenuLetterLeftFour, C3:A973 MenuLetterLeftThree, C3:A977 MenuLetterLeftTwo,
  C3:A97B MenuLetterLeftOne, C3:A97F MenuLetterStay, C3:A980 MenuLetterRightFour, C3:A984 MenuLetterRightThree,
  C3:A988 MenuLetterRightTwo, C3:A98C MenuLetterRightOne: a letter is drawn dot by dot at the pen (MenuLetterJoin,
  big_letters.c), so its rows are not moved within a tile
- The jump tables of steps, tasks' states, menu modes and lists: arrays of routines or a `switch` where they are
  used
- The routines of MenuFrameTiles and MenuFrameTilesOrText that build the list of frame tiles: MenuFrameTiles notes
  whose design is meant, and MenuWindow looks each tile up (menu_strings.c)

Hardware only:

- C3:00C0 MenuSetInterruptJumps, C3:13C7 MenuEmptyInterrupt: MenuOpen gives its frame work to system_frame_work
- C3:1368 MenuWaitVblank: `return flow_wait()`
- C3:1412 MenuVblankSend, C3:1463 MenuSendSprites, C3:1488 MenuSendVideoFirst, C3:14AC MenuSendVideoSecond,
  C3:14D2 MenuSendColours: the picture is drawn from `picture`, the maps and the tile sets as they stand
- All of menu_map_send.c, for the same reason: C3:0E28 MenuSendLayer1, C3:0E36 MenuSendLayer1Second,
  C3:0E44 MenuSendLayer1Third, C3:0E52 MenuSendLayer2, C3:0E60 MenuSendLayer2Third, C3:0E6E MenuSendLayer3,
  C3:0E7C MenuSendLayer3Third, C3:0E88 MenuSendMap, C3:0EE9 MenuAskLayer1Both, C3:0EFD MenuAskLayer1,
  C3:0F11 MenuAskLayer1Second, C3:0F25 MenuAskLayer3Both, C3:0F39 MenuAskLayer3, C3:0F4D MenuAskLayer3Second,
  C3:0F61 MenuAskAlsoLayer3, C3:0F75 MenuAskAlsoLayer3Second, C3:0F89 MenuAskAlsoReset
- C3:A527 MenuPadsRestore: it puts back scratch places that reading the pads used; the native reading has locals
- C3:A5F6 MenuSmallTextSendNow, C3:A600 MenuSmallTextSend, C3:A991 MenuLetterStripAsk: letters are drawn where they
  show

Nothing reaches it:

- C3:013D MenuModeFive: no part of the game asks for this menu; begin_mode (menu_run.c) leaves it at once, as it
  does mode 9
- C3:0867 MenuChosenHandSideways: no task is put into its states
- C3:7C4A MenuPortraitAskFirst, C3:7C51 MenuPortraitAskSecond, C3:7C58 MenuPortraitAskSecondEmpty,
  C3:7C5F MenuPortraitAskFromList, C3:7CC3 MenuPortraitColoursFromList

So menu_map_send.c of the record has no native file.

The saved games (saved_games.c, save_memory.c): a file for each place, with a version, its size and a check number
in front of `Game`, and one more file for what is kept beside them: whether a game was ever saved, the start of the
random numbers and the place saved to last. They are read once in a run, at the first look at them.

Plain rules in place of the machine's timing:

- What the original asks to have sent to the picture and sends one or two frames later is there in the frame it is
  written.
- The mark beside a list stands at `begin` and the first row times its step in every version; the US version's
  correction for rows from 128 on is not needed.
- MenuLoadLettersAndWindows: the 128 window tiles that the original loads before the design's own are left out, as
  the design's come before anything is seen.
- MenuModeColosseum: it also empties the marks of the kinds of skill; the colosseum's screens have variables of
  their own.
- A saved game that is brought in sets the clock's part of a second to 0.
