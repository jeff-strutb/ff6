# The battle's commands: what has no native form of its own

Merged into another routine, or a table's form:

- C2:5217 BattleBitInTable: `bit_get` (system/types.h)
- C2:2B63 BattleItemRecordOffset: an item's record is `item_records[item]`
- C2:054F BattleCommandStrikeOut: what draws a command's attack answers false (random_commands.c)
- C2:2B59 BattleToolSetEffect: a line in each tool that has an effect (item_effects.c)
- C2:50D3 BattleCommandShow: the two commands that show something add their order themselves (system_commands.c)
- C2:5432 BattleMenuStrikeIf, C2:5434 BattleMenuStrike, C2:5438 BattleMenuKeep: the answer of `stays_in_menu` (member_commands.c)
- C2:5445 BattleMenuUsesPoints: a variable of BattleMenuCommandsSetUp (member_commands.c)

Merged, with its tag at the routine that stands for it: C2:1512 BattleJumpSpearCheck in BattleCommandJump, C2:4D6D BattleCommandTargets
in BattleCommandKeep.

Bare returns:

- C2:2B2F BattleToolPlain: the tools that add nothing
- C2:3665 BattleAttackReturn
- C2:4FDF BattleCommandNothing

Nothing reaches it:

- C2:643E BattleHeldButtonsAct (held_buttons_act.c, which has no native file)

Tables that are a `switch` now: the commands' starts (C2:19C7), Umaro's ways, the tools, the menu's tests and which commands stay in it, the
attacks drawn for a command, how monsters come and go, the kinds of item in the battle's list. The places of the members' menus and lists
are indexes.

Where the plain rule was chosen:

- Orders for the display have 0 in what a command does not set; the original leaves there what the order before had. The order for a new
  formation does not say who was there before, because the display puts that in itself.

Without a routine in the original: BattleCommandsClear (command_carry.c), and BattleItemTakeInHand (command_lines.c), which puts back in the
bag what a member still holds before he takes another item.
