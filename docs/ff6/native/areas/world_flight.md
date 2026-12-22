# World map, flight: what has no native form of its own

Merged into another routine:

- EE:4032 WorldSpriteSizesMapBoot: merged into WorldSpriteSizesMap (sprite_table.c)
- EE:4AD6 WorldPictureFlierDraw: merged into WorldPictureFlier (flight_pictures.c)
- EE:4F6B WorldPictureSprayDraw: merged into WorldPictureSpray (airship_spray.c)
- EE:5213 WorldBreakupFrame: merged into WorldBreakupStep (breakup_effect.c)
- EE:5396 WorldLoneFlyerFrame: merged into WorldLoneFlyerStep (lone_flyer_effect.c)
- EE:540F WorldBeamPuffsFrame: merged into WorldBeamPuffsStep (smoke_puff_effects.c)
- EE:5586 WorldAirshipAwayFrame: merged into WorldAirshipAwayStep (smoke_puff_effects.c)

The converter does it (tools/convert/world_flight.py):

- EE:5711 WorldSpritePicturesLoad: it copied the pictures' parts to where they are read; they are `world_picture_shapes`
  and `world_picture_parts`. So sprite_pictures.c of the record has no native file.

Nothing reaches it:

- EE:1C80 WorldTurnToNorth

Rules of its own, where the original read something that is no table of the game:

- WorldBreakupStep: the jolts and the pieces came from bytes of four programs. They come from `random_table` here, with
  the same limits and the same odds, from its first number on, so that the scene is the same each time.

Taken in by the converter as the original read it:

- `flight_shakes`: the shaken flight takes a byte in two from the start of another bank of data, 271 of them.

Small things that are left out, as nothing of them can be seen:

- WorldPictureRoutinesRun: four routines could run in one frame; the game only ever sets one.
- WorldAirshipAwayStep: its puffs, whose pictures are all empty. The game's place in the random table still moves on.
- WorldFlightStep: the tile's number and place below the vehicle, which nothing reads.
- WorldRideLoop, WorldWalkLoop: a second copy of the ground's scale and a setting that nothing reads.
- WorldPicturesDrawMap, WorldPicturesDrawCut: they worked out places across differently; the engine places a sprite that
  is partly or wholly off the screen by itself.
- WorldWalkLoop: the colour mathematics for a walk along the sea floor, which there is not.

The faults of the original that are fixed here are in docs/ff6/native/ORIGINAL_BUGS.md.
