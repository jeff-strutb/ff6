# The display's orders, strikes and damage numbers: what has no native form of its own

Every other routine of the fifteen record files is named in the native file of the same name, by itself or in the header of
the routine it is merged into.

The battle's rules call the display's routines by name (battle.h), so the door between the two programs is gone:

- C1:0000 BattleGfxRequest and its tables: the jump by a request's number
- C1:0024 BattleGfxRequestReadMenuQueue: the rules read the menus' records themselves
- C1:00AB BattleGfxRequestTakeQueuedItem: BattleGfxTakeItemChanges (menus)
- C1:0170 BattleGfxRequestNothing: the requests that do nothing

Merged in a way that the names alone do not tell:

- C1:9566 BattleGfxDoDisplayCommand and C1:C270 BattleGfxWeaponEffectTable are a `switch`, and so is the table of the battle
  commands. The order or the command that did nothing is its last line
- The routines that only opened another one to the second program bank (C1:9A9B, C1:9BAF, C1:AA9E, C1:B87D) are that other one
- C1:1AFC BattleGfxCountPowerOfTen: digits are found by division

Tables that are gone: where a figure's slots, a member's hands, a number's tiles and a digit's picture stand in memory, the
powers of ten, and the bit of each figure's number. They follow from the figure's or the digit's number.

New here, without a routine in the record: BattleGfxActsStart (display_requests.c), this part's state at a battle's start.

Other than in the original:

- Who looks to whom is decided by the places as they are. The original kept nine bits of them, which made a difference only
  for a figure off the screen.
- The order that shows the dice stays as it is. The original changed it afterwards; nobody reads it again.
- The slots of a swing and of a hit are wiped whole when they are started.
- A single number's tiles are written at once, where they were asked for and sent in the next frame. The frames that
  go by are the same.
- A number that has sunk to the windows is cut there with everything else of the figures' sprites (party).
- The one enemy of the arena is put in his place before the lists for the target hand are made and not after. With one
  enemy they are the same.
- The bugs of the original that are resolved here are in ORIGINAL_BUGS.md.
