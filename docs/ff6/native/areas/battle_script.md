# Battle, formations, turns and the monsters' scripts: what has no native form of its own

Every other routine of the twelve record files is named in the native file of the same name, by itself or in the header of
the routine it is merged into.

Merged into a routine of another file:

- C2:4C54 BattleAnswerDropFirst: BattleQueueDropFirst (action_queue.c), which is given the line
- C2:0A43 BattleStateFlagsKeep: the marks are cleared where it was called, `fighter_marks[battler] &= ~MARK_`
- C2:6411 BattleDisplayCall: the display's services are called by their names (battle.h). That the command window is not asked
  for while a monster strikes first is up to BattleClockOpenWindow, its only caller

They do nothing, being only the return that others share:

- C2:01D8 BattleTurnDone
- C2:08C5 BattleSettleDone
- C2:09CD BattleMenuDone
- C2:0A49 BattleFlagsDone
- C2:1A42 BattleScriptReturn
- C2:4CC2 BattleAnswersNothing
- C2:5C1A BattleRunDone
- C2:5C53 BattleRunProgressDone

New here, without a routine in the record: BattleScriptClear (battle_formation.c), this part's share of what BattleOpen and
BattleClearLastingState wipe; BattleShowOneOrder (display_orders.c), the two orders that several places wrote over the first
ones waiting.

The converter does it (tools/convert/battle_script.py): finding where a monster's second script begins, which
BattleFindMonsterScripts did with BattleScriptSkipPart; and comparing the monsters' names, for BattleLoadMonster.

Bugs of the original that are fixed here (ORIGINAL_BUGS.md has each with what it does now):

- A monster that comes into another's place in the middle of a battle begins with its own scripts, nature and states
  (monster_setup.c), and an answer that waited there for a script it does not have is passed over (answers.c).
- A battler whose acts are thrown away leaves the line of those who make ready wherever he stands in it
  (battler_settling.c).
- The monsters' names are compared whole, ten letters in the US version and eight in the Japanese one (the converter).
- An imp's Fight ends the stance of Retort (battler_turn.c).
- There is room for 256 orders, act records and sets of numbers, so no act writes over its own first ones
  (battle_script.h).
- The fallen and those with Reflect that a script names are only those who belong to the battle (script_targets.c).

Rules of the game that look like slips:

- An imp who has a command that imps cannot give fights with one by chance of the targets he had. His own side is taken
  out first, so that he does not strike his friends (battler_turn.c).
- A monster that asks about itself is then aimed at itself. FlameEater, with Reflect, throws its fire back at the party
  that way (script_questions.c).

Left out, because nothing uses it:

- The scripts' shared variables end at 24 (battle_flow.h). The original let numbers 24 to 35 reach other places; no script of
  either version uses them.
