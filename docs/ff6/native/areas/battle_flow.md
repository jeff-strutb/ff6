# The course of a battle, its party, clock and rewards: what has no native form of its own

Every other routine of the thirteen record files is named in the native file of the same name, by itself or in the header of
the routine it is merged into.

A door that nobody needs:

- C2:0009 BattleDoorMenuDamage: the menu calls BattleMenuWorkOutDamage (battle_rules.h) itself

Finding a record is an index:

- C2:6283 BattleLearnedSpellsOf: `game.spells[character]`
- C2:6293 BattleEsperOffset: `esper_records[esper]`

They do nothing, being only the return that others share:

- C2:11BA BattleClockNothing
- C2:47EC BattleEndNothing
- C2:606C BattleRewardDone

How it runs differs in one place: the original's jobs jump back to the beginning of BattleLoop, and its next stage and its
scenes call the loop again from inside. Here BattleLoop is the one loop. BattleCheckEnd says in `battle_course` what it has
found, and BattleSetUpAndRun sets up the next stage.

BattleOpen and BattleClearLastingState wiped the whole of the battle's memory. Here each part puts its own state as a battle
begins with it: BattleScriptClear, BattleRulesClear and BattleCommandsClear, which BattleOpen calls first of all, and
battle_start.c for this part.

Faults of the original that are put right here have their entries in the list of its bugs: learning by the whole of rate times
magic points, Terra's time after many points, spells of 255 points, the rage of monster 255, what a leap left undone, the
stages of the last battle that charged Terra's time twice, and guests' bits and records.

Small effects of the machine that are left out:

- In a later stage of a battle the numbers for the first gauges were drawn though nobody used them.
- Once the last of a thing bet in the colosseum was gone, the search went on through the empty places and left them empty.
- For a character of level 0, whom the game does not have, the search for the next level would have run through 64 KB of
  table.
