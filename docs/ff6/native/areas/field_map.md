# Field, the map: what has no native form of its own

Merged into another routine:

- C0:02E5 FieldMoneyToDigits: merged into FieldOpenChest (chests_doors.c), which gives the dialogue
  the number
- C0:2154 MapLayer1BuildRow, C0:22CF MapLayer2BuildRow, C0:244E MapLayer3BuildRow: one MapBuildRow (map_strips.c)
- C0:215D MapLayer1BuildBottomRow, C0:22D8 MapLayer2BuildBottomRow, C0:2457 MapLayer3BuildBottomRow: one
  build_bottom_row
- C0:2168 MapLayer1BuildTopRow, C0:22E3 MapLayer2BuildTopRow, C0:2466 MapLayer3BuildTopRow: one build_top_row
- C0:2171 MapLayer1BuildRowAt, C0:22EC MapLayer2BuildRowAt, C0:2473 MapLayer3BuildRowAt: one build_row_at
- C0:2210 MapLayer1BuildColumn, C0:238B MapLayer2BuildColumn, C0:2559 MapLayer3BuildColumn: one MapBuildColumn
- C0:249A MapLayer3BuildLine: MapBuildTileRow, for all three layers
- C0:1CF3 MapSendLayer1Upper, C0:1D24 MapSendLayer1Lower, C0:1D5F MapSendLayer2Upper, C0:1D90 MapSendLayer2Lower,
  C0:1DCB MapSendLayer3Upper, C0:1DFC MapSendLayer3Lower: one count_last_steps (map_redraw.c)
- C0:26D8 MapSendGraphicsSet: merged into MapLoadGraphics (map_graphics_load.c)
- C0:2980 MapSpreadLayout, C0:29A3 MapSpreadLayout64, C0:29CC MapSpreadLayout32, C0:29F5 MapSpreadLayout16,
  C0:2A1E MapSpreadLayout128: one spread_layout (map_layout_load.c)
- C0:8EDC MapTileAnimationLoad, C0:8FB1 MapLayer3AnimationLoad: merged into MapAnimationLoad (tile_animation.c)
- C0:C72A MapCopyOverlayPictures, C0:C880 MapUnpackOverlay: merged into MapLoadOverlay (overlay_sprites.c)

MapSendRedrawnLayers (map_redraw.c) turns the pages itself, which FieldLayer1FlipPage, FieldLayer2FlipPage and
FieldLayer3FlipPage of screen_layer_rows.c did.

A redrawn layer is drawn whole on its other page at the moment it is shown (MapSendRedrawnLayers). MapBuildLayer1Half,
MapBuildLayer2Half and MapLayer3BuildHalfScreen, which built it in halves, and the routines that sent the halves only
keep the time that a change of tiles takes, for scripts and the party's steps wait for its end.

The converter does it (tools/convert/field_map.py):

- C0:046C FieldUnpack: every block is unpacked beforehand
- C0:27DA MapLoadTileSets: the tile sets are cells already and are read where they stand (MapTileCells)

Nothing reaches it:

- C0:2998 MapSpreadLayout64Unused
- C0:3040 FieldSaveWindowBand

So field_unpack.c and treasure_digits.c of the record have no native file.

Left out:

- FieldOpenMap: the call of FieldDialogBuildWidths (US), which laid out the letters' widths in memory. That routine is
  the dialogue's, and has no form in field_events.h.

The layers that are higher than their layouts, whose rows past the end are empty (MapLoadLayouts). None of these rows
can be on the screen, in either version:

- maps 6, 10, 13 (layer 1), 362 and 364 (layers 1 and 2): the camera's limits keep to the sixteen rows there are, and
  no event moves it up or down past them; the earthquakes on 13 and 362 are too weak to show more
- map 56 (layer 1): it has no limits, but its two scenes begin at the camera's row 7 and only move across
- maps 71 and 108 (layer 2): layer 1 lets it be seen in rows 16 to 25 only; the party cannot get above row 48, and the
  screen not above row 41
- maps 118 and 414 (layers 1 and 2): no way out and no event leads to them

The faults of the original that are put right here are in docs/ff6/native/ORIGINAL_BUGS.md.
