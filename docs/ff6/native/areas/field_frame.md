# Field, main loop and screen: what has no native form of its own

Merged into another routine:

- C0:0179 FieldNextTurn, C0:0564 FieldWaitVblank: merged into FieldMainLoop (field_loop.c)
- C0:0262 FieldTimerInterrupt, C0:056D FieldReadPads, C0:0FBF FieldSendSprites, C0:1001 FieldSendColours: merged
  into FieldVblank (field_loop.c). The moving tiles, which went at the end of a picture, go first in the frame after it
- C0:FF00 FieldSoftReset: merged into FieldReloadKeepExperience (game_over_reload.c); `system_restart` does the work
- C0:0B6E FieldLightEmptyLines: merged into FieldLightClear (screen_lights.c). A drawing begins with every line dark
- C0:104D FieldColourFadeSet: `start_colour_fade` (screen_fade.c)
- C0:4032 FieldScrollTablesInit: merged into FieldScrollUpdate (screen_scroll_rows.c), which works out every line anew
- C0:3A05 FieldLayersPointersInit, C0:3A28 FieldLayersSetsInit, C0:3EE7 FieldTilemapRowsInit: one FieldLayerLines
  (screen_layer_rows.c)
- C0:3C33 FieldFixedColourPointersInit, C0:3C50 FieldFixedColourSetsInit, C0:3D9F FieldColourMathPointersInit,
  C0:3DBC FieldColourMathSetsInit: one FieldColourLines (screen_colour_rows.c)
- C0:3F5E FieldLayer1FlipPage, C0:3F7E FieldLayer2FlipPage, C0:3F9E FieldLayer3FlipPage: MapSendRedrawnLayers
  (map_redraw.c) turns `map_layers[n].page`, and FieldVblank shows that page

What a line of the screen shows is asked of `field_line_part` (screen_tables.c). The record kept the lines a window
covers aside and put them back; here nothing is kept, because the lines are worked out anew in every frame.

Hardware only:

- C0:0505 FieldSaveDirectPage, C0:0515 FieldRestoreDirectPage: no two programs share their variables
- C0:0573 FieldSetInterrupts: `system_frame_work` in FieldScreenOn and FieldScreenOff takes its place

Nothing reaches it:

- C0:000E FieldDoorUnused: room for two more doors
- C0:0299 FieldCheckRom, and the checksum it looks at
- C0:04F8 FieldClearDirectPage
- C0:0D5D FieldColourRowsPatch, and its table of colour rows
- C0:0F95 FieldSendToVram
- C0:396B FieldSpareTableInit: it is called, but nothing shows the table it fills
- C0:3FBA FieldAllLayersFlipPage
- C0:4007 FieldTextMosaicFlicker

Tables with no native form: the window's steps, which FieldLayerLines and FieldScrollUpdate work out; the places of the
window's graphics and the tiles of the timer's digits, which are counted from the first one; a row of greys that nothing
reads.

Small effects of the machine that are left out:

- FieldMainLoop measured how much of a frame its work took; nothing read it.
- A side of the beam that is no lines high was divided by nothing; it shows no line, and here it is not worked out.

The original's bugs in this part are fixed; they are listed with those of the other parts in ORIGINAL_BUGS.md.
