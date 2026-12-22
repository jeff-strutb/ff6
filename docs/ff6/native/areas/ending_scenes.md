# The ending's scenes and THE END: what has no native form of its own

Merged into another routine:

- C3:C6BF EndingBandMoveOn: merged into EndingBandsTask (ending_flight.c)
- C3:D338 EndingCentreWrap: merged into `ending_centre_set` (ending_camera.c)
- C3:E2BF EndingMatrixFirstLine (Japanese): it makes the entry before the first good, and no line shows that one
- C3:D582 EndingGroundSeaHalves: merged into `lay_ground` (ending_ground.c), as are the maps of the grounds:
  C3:D42A EndingMapProducer, C3:D543 EndingMapDirector, C3:D59B EndingMapSea, C3:D5CB EndingMapField,
  C3:D5FB EndingMapDesigners, C3:D625 EndingMapRecede
- C3:EDCD EndingMapCopyBlock: `place_part` and `place_piece` (ending_scene_pictures.c); what it adds to the cells is 0
  wherever it is called
- C3:EF87 EndingSecondFiguresUnpack: merged into EndingEdgarPictures and EndingUmaroPictures

Several small routines that are states of one task stand together in one routine with all their tags in its header.

Hardware only:

- C3:D263 EndingMatrixSend: the matrix and its centre are written straight into `picture.mode7`
- C3:EF21 EndingSceneMapsToSend: the maps are written in place
- C3:D634 EndingSendFirstHalf, C3:D64C EndingSendSecondHalf
- C3:D518 EndingSourceUnpacked

The converter does it (tools/convert/ending_scenes.py):

- C3:D497 EndingLettersSpread
- C3:D552 EndingDotsFirstHalf, C3:D562 EndingDotsSecondHalf, C3:D74F EndingMakeDots
- C3:D664 EndingRowsLarger, C3:D66B EndingRowsSmaller, C3:D670 EndingRowsSet
- C3:D675 EndingLayoutFour, C3:D67A EndingLayoutSet, C3:D67F EndingLayoutOneOther, C3:D686 EndingLayoutAllAlike,
  C3:D68D EndingLayoutTwoRows, C3:D723 EndingMapBlock
- C3:D694 EndingTilesLarger, C3:D6B1 EndingTilesSmaller, C3:D6CE EndingUnpackPictures, C3:D6D6 EndingSendSprites
- C3:D6EE EndingCopyWords

Nothing reaches it:

- C3:C926 EndingSpriteUnused: nothing calls it
- C3:C6BA EndingBandsMove: the third state of EndingBandsTask, to which nothing leads
- C3:CABE EndingWaitThenOver: steps 18 and 19, which no scene asks for

Not in the record, and taken from the cartridge: the frame work of THE END at E5:FCDF with its helpers from E5:FA28 to
E5:FCDE. `the_end_frame` (the_end_screen.c) and `ending_stars_move` (the_end_stars.c) are its native form.

Not the same as the original: several faults of it are mended here, among them the stripes of the flight of two seconds.
They are listed in docs/ff6/native/ORIGINAL_BUGS.md.
