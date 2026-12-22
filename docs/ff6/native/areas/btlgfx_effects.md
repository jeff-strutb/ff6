# Screen effects and effect pieces of the battle: what has no native form of its own

Every other routine of the thirteen record files is named in the native file of the same name, by itself or in the
header of the routine it is merged into.

Merged:

- the 18 BattleGfxBlend routines (C2:F96E to C2:FA46): effect_blend and effect_blend_half, which are told the layers
- C2:F6E1, EF5B, EEFE, F590 and F011, the BattleGfxTrail routines with a fixed number of copies: effect_trail
- C2:F674 BattleGfxTrailShareByEight: BattleGfxTrailShare(8)
- C2:F5A1 BattleGfxEffectHaste2: the same as C2:F59E BattleGfxEffectMerton
- C2:F498 BattleGfxEffectPummelFar, C2:FA52 BattleGfxShutWindowsFar, C1:CBC7 BattleGfxAnimSetBehind: doors to the
  routine beside them
- C1:F554 to C1:F719, the sixteen steps of members and enemies: figure_takes_step; C1:F568 to C1:F67E, the eight of
  the slot's place: move_slot_end
- C1:F4AF BattleGfxAnimOwnerTakesStep: BattleGfxAnimStepOwner
- C1:41E1 BattleGfxSpreadAmount: BattleGfxLightenColour, which works on each part of the colour by itself
- C1:E7B4 BattleGfxAnimFindOwnerRecord: BattleGfxSlotActingMember (anim_member_places.c)

Left out:

- C2:EA54 BattleGfxWaitLine160: it kept changes out of the part of the picture being drawn; the engine draws a whole
  frame at a time
- C2:F986 BattleGfxBlend3With12: nothing calls it
- the list of the screen effects' addresses at C2:E8D8 and the two lists of steps: screen_effects in effect_slots.c,
  and step_dots (anim_slot_steps.c)

New here, without a routine in the record: BattleGfxEffectsStart (effect_slots.c), this part's state at a battle's
start; effect_darken and layers_in_window (effect_colour_math.c).

Other than in the original:

- Pictures of effects do not come in again at the other side when they are more than 512 dots off.
- The turned pictures and the plane are empty outside their own 32 by 32 cells.
- A turned picture's tiles are in place at once. The frames that sending them took still pass: 8, as a plain number.
- When a picture on the plane begins, everything set for one frame is set before it, in no order that could be seen.
- A colour fade that is done is ready to begin again by itself.

The original's bugs that are fixed here are in docs/ff6/native/ORIGINAL_BUGS.md.
