# Shops, saved games' screens, names, colosseum, command order: what has no native form of its own

Merged into another routine:

- C3:B469 MenuShopOpen: merged into MenuStepShopOpen; the US version's step only ran on into it
- C3:B4BC MenuShopStepEnd: gone; an empty routine
- C3:B94E ShopClearLayer1: merged into ShopDrawScreen and ShopBackToChoice by a local helper
- C3:B7A0 ShopChoiceLeave, C3:B7C7 ShopOpenSelling: merged into ShopChoiceTaken
- C3:BFD3 ShopWriteKind: merged into ShopDrawHeading; MenuStepShopOpen finds the shop's record once
- C3:C2F2 ShopPlainColour, C3:C2F7 ShopHeadingColour: ShopText and ShopHeading, which write a text in that colour
- C3:BA55 ShopPriceSame and the five rules behind it: merged into ShopChangePrice
- C3:BB81 ShopMultiply: a multiplication in ShopSumToPay and ShopSumToGet
- C3:BBC0 ShopWriteNumber, C3:BBD7 ShopWriteSum: merged into `write_number_and_sum`
- C3:BC92 ShopGoodsInBag: merged into ShopShowInBag
- C3:BAEC ShopStrengthToBuy, C3:BAF2 ShopStrengthToSell: merged into ShopWriteStrength
- C3:BCC9 ShopMayWearInLine: merged into ShopSignFor, which asks ShopMayWear
- C3:BF4F ShopClearComparison: merged into ShopCompareGoods
- C3:C1CC ShopListParty: merged into ShopFigureMark, which looks into `menu_party`
- C3:B263 MenuColosseumItemName: ShopDrawItemName (shop_goods.c) does it for both screens
- C3:B211 MenuFigurePlace: merged into MenuFighterFigure
- C3:B17D MenuFighterFirst, C3:B197 Second, C3:B1B1 Third, C3:B1CB Fourth, C3:B1E5 MenuFighterNameAndTask: merged into
  MenuFighterMembers
- C3:B2E5 MenuFighterNoName: merged into MenuFighterShowTask
- C3:B2EC MenuFighterUnderHand: merged into MenuStepFighter
- C3:AED9 MenuShadowName: merged into MenuShadowShow
- C3:AD6E MenuBetTitle, C3:AD80 MenuBetQuestion: merged into `MenuBetTexts`
- C3:B0D3 MenuMonsterFloats, C3:B0E2 RowHigher, C3:B0EA RowLower, C3:B0EE ThreeRowsHigher, C3:B0F8 MenuMonsterStands:
  merged into MenuMonsterPlace
- C3:B15A MenuMonsterColours: merged into MenuMonsterSend
- C3:171D MenuSavedGameFirst, C3:17CA Second, C3:182D Third, their three FirstMember routines (C3:174D, C3:17FA,
  C3:185D) and C3:17BE MenuTakeUpMember: merged into `write_saved_game`
- C3:6F61 MenuSavedFiguresFirst, C3:6FB8 Second, C3:6FDC Third, C3:6F84 MenuSavedFiguresNone, C3:6F97 MenuMemberPicture:
  merged into MenuSavedFiguresNote
- C3:44B4 MenuArrangeDrawFirst, C3:44ED Second, C3:4526 Third, C3:455F Fourth, and C3:4598 MenuArrangeCommandTop,
  C3:459E Left, C3:45A5 Right, C3:45AD Bottom: merged into `draw_member`
- C3:43D0 MenuArrangeResetFirst, C3:43D8 Second, C3:43E1 Third, C3:43EA Fourth, C3:43F3 MenuArrangeResetCommands: merged
  into `reset_commands`
- C3:65E8 MenuNameEdit, C3:660F MenuNameCaretPlace: merged into MenuStepName and `erase_letter`. The US version's table
  of steps names MenuNameEdit for STEP_NAME_PAGE_DOWN and STEP_NAME_PAGE_UP, which it never sets
- C3:6BA5 MenuStepNameTurning (Japanese): merged into MenuStepName

The tasks of the shop's figures (C3:C141, C3:C149, C3:C16A) and signs (C3:C253, C3:C25B, C3:C28B), of the sign between
the fighters (C3:B2F3, C3:B2FB, C3:B31E), of the caret (C3:68CB, Japanese C3:702C and C3:7034) and of the page's mark
(C3:68A3, C3:68AB, Japanese C3:6FF5) are one routine each, with all their tags in its header.

Hardware only:

- C3:1890 MenuSaveScreenSend
- C3:B3C6 MenuUnpackedSend
- C3:B10A MenuTileEmpty: empty tiles of a monster are left out of the map
- C3:B11E MenuMonsterTile, C3:B145 MenuMonsterTileWords

The converter does it (tools/convert/menu_shops.py):

- C3:B3F2 MenuUnpack
- C3:B3D8 MenuArenaMap: the arena's map is laid out for the menu's tiles; MenuArenaBackdrop puts it into the layer
- the search for a monster's tiles and stencil in C3:AF46 MenuMonsterSend, and the filling up of tiles of three planes

Another part's:

- C3:B466 in the Japanese version: this address, which the US version has MenuStepShopOpen at, draws a letter of a sword
  technique's name (it clears the strip, puts the pen to its beginning and joins letter 0x80 + n of LETTER_SET_3). It
  belongs to sword_name_drawing.c (menu_gear).

## Not the same as the original

- What is drawn while the screen is on is seen in the same frame. The original sends the lists and the texts of layer 3
  one to a few frames later, part by part.
- The figures of the saved games are lit by the place the hand has moved to, not by the one before.
- The original's bugs in these files are fixed: which, is in docs/ff6/native/ORIGINAL_BUGS.md.
