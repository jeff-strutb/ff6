# The battle's rules: what has no native form of its own

Every other routine of the eighteen record files is named in the native file of the same name, by itself or in the
header of the routine it is merged into.

Merged into another routine:

- C2:4781 BattleMultiplyBytes: a product
- C2:0DD1 BattleProductShift: the shift in BattleTakeSixteenths and BattleDamageByHealth (damage_apply.c)
- C2:0DDD BattleRowsForPoints: `points_now` and `points_most`, which pick hit or magic points (damage_apply.c)
- C2:0792 BattleFlagsKeep: the marks are cleared where it was called, `fighter_marks[battler] &= ~MARK_`
- C2:4656 BattleBattlerFlagsSet: likewise `fighter_marks[battler] |= MARK_` (status_changes.c)
- C2:5BAB BattleTurnFlagSet: likewise in BattleTimedEffectQueue (timed_effects.c)
- C2:4671 BattleStatusSpeedReplaced: in BattleStatusSlowSet and BattleStatusHasteSet (status_changes.c)
- C2:3A8A BattleHitMissNear, C2:3C75 BattleHitMissNearTwo: steps on the way to BattleHitMiss, which is called itself
  (hit_effects.c)
- C2:409C BattleAttackNoTargets: `no_targets` (attack_effects.c)
- C2:40D6 BattleAttackMessage: `act_message` is set

They do nothing, being only the return that others share, or the entry for an effect with nothing to do:

- C2:0E20 BattleDrainDone, C2:133B BattleNothingLost, C2:133C BattleDamageReturn
- C2:23BE BattleRollStaminaEnd, C2:2707 BattleLoadCommandEnd
- C2:388C BattleHitNoEffect, C2:38FD BattleHitReturn, C2:3C5A BattleHitReturnTwo, C2:3C90 BattleHitNothing
- C2:3E8A BattleAttackNoEffect, C2:3FB6 BattleAttackEffectReturn, C2:40BA BattleAttackEffectReturnTwo, C2:424A
  BattleAttackEffectReturnThree
- C2:469B BattleStatusNothingMore
- C2:5AE8 BattleClockStepNone, C2:5AE9 BattleClockDone, C2:5B4E BattleTimedEffectNone

Tables that are a `switch` now: the effects before a blow (C2:42E1) and on each target (C2:3DCD), what comes with each
state, the ways an attack is announced, the ticks and steps of the clock.

New here, without a routine in the record: BattleRulesClear (states_in_force.c), this part's share of what BattleOpen
and BattleClearLastingState wipe.

Where the original had a fault, the native game does what was meant. The faults of this part, each with its routine, are
in ../ORIGINAL_BUGS.md.

Where the plain rule was chosen:

- BattleMenuForControlled: an attack is barred when it costs more than the enemy has. For an enemy with exactly 65535
  magic points the original's sum starts over.
- BattleTargetsByFormation: a spell thrown back goes to the actor of the record before it. Only after exactly sixteen
  records in one act did the original read a damage number instead.
- BattleAttackMpBlowMayBreak: an enemy whose weapon breaks only loses its strength; he has no hands in the menu to
  empty.
- hands_changed is yes or no; the original counts, and nobody reads the count.
- BattleAttackGiveSelfForOthers: the one who gives himself up is noted as his own attacker as of no act; in the
  original that hangs on a comparison made before. Whoever is his own attacker is never answered.
- BattleAttackLevelOfOne: without a target it draws nobody and leaves the damage as it is; it reaches nobody then.
- An order for the display has 0 in what it does not set.
