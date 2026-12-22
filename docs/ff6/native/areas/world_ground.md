# World map, ground: what has no native form of its own

Merged into another routine:

- EE:1978 WorldFarGroundScale: merged into WorldDoorGroundStraight (world_entry_doors.c)
- EE:A6CF WorldTwoLines: merged into WorldGroundFromLine (frame_interrupts.c), as LINES_CHOCOBO
- EE:A707 WorldLineWithColourSums: merged into WorldGroundFromLine, as LINES_BEAMS

Hardware only:

- EE:0569 WorldSetUpChannelsRide: what changes by line is written into `picture_lines`
- EE:065F WorldSetUpChannelsWalk: the same
- EE:077A WorldClearColumnShifts: the sky's shift by column is set whole in each frame
- EE:908C WorldKeepFieldState: the field has variables of its own, so none are put aside
- EE:909F WorldFieldStateBack: the same
- EE:90B2 WorldKeepDirectPage: the battle has variables of its own; WorldClearRegisters leaves the world map's as they are
- EE:90FC WorldDirectPageBack: the same
- EE:0009 WorldDoorLowMemoryAside, with EE:1990 WorldFarKeepFieldState: the door to WorldKeepFieldState
- EE:000C WorldDoorLowMemoryBack, with EE:1994 WorldFarFieldStateBack: the door to WorldFieldStateBack
- EE:A93A WorldWalkLine: it only answers an interrupt
- EE:AE29 WorldCopyThroughVram: a copy from place to place

The converter does it (tools/convert/world_ground.py):

- EE:A476 WorldUnpack

Nothing reaches it:

- EE:0006 WorldDoorGroundTurned, with EE:1980 WorldFarGroundTurned
- EE:000F WorldDoorDiscWidths, with EE:1988 WorldFarNumberTable

So kept_state.c, packed_graphics.c and world_doors.c of the record have no native file.

A part of a routine that nothing reaches:

- EE:1EAD WorldWalkPad: walking over any ground. Its mark is cleared at the start of the routine and set nowhere.

The leader's riding pictures (EE:86CC WorldLoadChocobo) are taken from `object_tiles` of data/field_objects_tables.h.
