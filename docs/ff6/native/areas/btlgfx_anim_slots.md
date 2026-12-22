# What animations do to figures, and flights: what has no native form of its own

Every other routine of the eleven record files is named in the native file of the same name, by itself or in the header
of the routine it is merged into. Doors from one bank to another are merged with what they lead to: those of
anim_figure_commands.c stand there, those to BattleGfxAlignTops, BattleGfxAlignBottoms and BattleGfxClearSlotOffset in
anim_slot_paths.c.

Merged into a routine of another part:

- C1:D865 BattleGfxAnimSine: BattleGfxSineTimesByte (anim_screen), which gives a signed number

Left out:

- C1:DE79 BattleGfxAnimEnemyOnArc: nothing calls it

New here, without a routine in the record: BattleGfxAnimSlotsStart (anim_member_places.c), this part's state at a
battle's start; seen_place (btlgfx_anim_slots.h); step_dots (anim_slot_steps.c), which takes the place of the original's
eight routines and two tables of them.

Other than in the original, with no difference on the screen expected:

- The flight's distance, a circle's radius and the slant of bent lines were one place in a slot. They are apart. The US
  version's scripts were looked through for one that uses what another left there, and none was found; scripts reached
  only by calls from others were not followed to the end.
- The circle a member goes on round the slot was kept in the slot's place; it has fields of its own. The one script with
  it shows no picture meanwhile.
- A straight flight no longer leaves its step behind as the angle of a circle, nor a leap's line a 0.
- What says that a picture is behind the figure is only yes or no.
- BattleGfxAnimSetPriority and BattleGfxAnimSetPictureBits take only the bits that say priority and palette. The scripts
  give no others.

The original's bugs that are fixed here are in docs/ff6/native/ORIGINAL_BUGS.md.
