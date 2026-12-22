# Equipment, relics, status, members' panels and sword names: what has no native form of its own

Merged into another routine:

- C3:32EB, C3:3337, C3:3383, C3:33CF MenuPanelFirstEmpty to MenuPanelFourthEmpty and C3:32F1, C3:333D, C3:3389,
  C3:33D5 MenuPanelFirst to MenuPanelFourth: MenuPanel, by the member's place
- C3:34D2 MenuNameDrawOf: MenuNameDraw; the Japanese C3:3583 MenuCallingDrawOf: MenuCallingDraw. A place is given with
  every text, so none is begun beforehand
- C3:2F42 MenuMainHandTask and C3:2FC0 MenuMemberHandTask choose their two states themselves; so do C3:9DDD
  MenuSlotHandTask (with C3:9DE5 MenuSlotHandBegin) and the Japanese C3:C312 MenuSwordPlaceMarkTask (with C3:C31A) and
  C3:C357 MenuSwordHalfMarkTask (with C3:C35F and C3:C382)
- C3:8E88 MenuGearListLongHandLayout, C3:8E97 MenuGearListShortHandLayout: MenuGearListHandLayout; both took the same
  table
- C3:8F1C, C3:8F36, C3:8F52, C3:8F6E MenuGearOfFirst to MenuGearOfFourth: `gear_of`
- C3:9479 MenuGearNameWrite: MenuGearNameDraw, with C3:8FE1 MenuBuildGearName
- C3:93FC MenuEquipHandsWrite, C3:9435 MenuEquipHeadWrite, C3:9443 MenuEquipBodyWrite, C3:946D MenuGearNameAt:
  `write_equipment`
- C3:9451 MenuRelicFirstWrite, C3:945F MenuRelicSecondWrite: MenuRelicWornDraw
- C3:9371 MenuGearPowerNew, C3:93AB MenuGearPowerKept: MenuGearPower, for either sums
- C3:998F MenuEquipHandNamesPlain, C3:99A6 MenuEquipHandNamesFirstEmpty, C3:99CA MenuEquipHandNamesSecondEmpty:
  MenuEquipHandNames; C3:9998 MenuTextFirstHand, C3:999F MenuTextSecondHand: `write_hand_names`
- C3:99E8 MenuEquipNoteHands: MenuEquipOneWeaponInBothHands answers for one weapon in both hands; the gift of two
  weapons is a bit of `worn`
- C3:9A42 MenuEquipMayTakeChosen: MenuEquipMayTake, with the entry and the slot given; C3:9A4A MenuEquipSlotPlace: an
  index into `gear`
- C3:A187 MenuListSortPasses: MenuListSort
- C3:9E6F MenuRelicFinish: MenuStepRelicOpen; C3:9EA8 MenuRelicSlotsCursor, C3:9EB3 MenuRelicFinishOpening:
  `open_slots`
- C3:922E MenuGearAbilityColour: a colour given in MenuGearAbilitiesWrite (Japanese)
- C3:5F8D MenuStatusMember stands for C3:5F9D, C3:5FA7, C3:5FB1, C3:5FBB, the four members' routines
- C3:6379 MenuLookTakeCharacter: MenuLookDraw
- C3:61E6 MenuStatusPortraitPlace: MenuStatusPortraitStart; C3:6306 MenuStatusWordBlank: MenuStatusAilments, which
  shares the signs with MenuAilmentsDraw (`menu_ailments`)
- C3:638E MenuLookPortraitPlace: MenuLookPortraitStart
- C3:5EE6 MenuCommandName, C3:5F06 MenuCommandNameEnd, C3:5F0C MenuCommandNameBlank: MenuCommandNameAt
- Japanese C3:C06E MenuSwordNameOffset: an index into `game.swordtech_names`; C3:C27C MenuSwordLetterTiles:
  MenuSwordLetterRow; C3:C2DE MenuSwordLetterDraw and what the Japanese version has at C3:B466 (one letter drawn):
  MenuSwordLettersSend

Hardware only, or empty:

- C3:3519 MenuTextBegin: a text built in work RAM through its port
- C3:9E0F MenuEquipSend, C3:9E14 MenuRelicSend, C3:9E23 MenuSendSecondLayer3, C3:9E37 MenuSendFirstLayer1, C3:5D77
  MenuStatusSend: maps sent to video memory
- C3:34E5 MenuCallingDrawNothing, C3:922D MenuGearAbilitiesNone, C3:BE79 MenuSwordNameStepEnd (Japanese): empty
  routines

Not carried over:

- C3:A1C3 MenuRelicDescribeWorn: nothing calls it

Not the same as in the original:

- Another member on the open status screen is there whole at once. The original sends the lower half of layer 3 a
  frame after the rest; the two frames that takes are kept.
- The signs of ailments and the list of relics' descriptions are drawn when they are worked out; the relic screen of
  the original sends its letters and the words of layer 3 in turns, every second frame.
- The old thing that the comparing of figures takes out of a slot for a moment is not left in `menu_number_kept`.

Where the original was wrong, the native game does what was meant: the wiped column of figures, the bag's last place, the
notice's colour, emptied slots that are empty, B on the relic screen's choices, Interceptor and floating, the two searches
without an end, and in the Japanese version the letters' scrolling and the technique's text.

A fallen member's strokes, name and numbers in his panel are grey, like the word for him.
