# Field, events and dialogue: what has no native form of its own

Merged into another routine:

- C0:8603 FieldDialogSendIfReady: merged into FieldDialogMakeTiles (dialog_letters.c), which writes a letter into the text's tiles when it is drawn; there is nothing left to send
- C0:879A FieldChoiceMakeCursor: the converter makes the hand and its shadow (`choice_cursor`)
- C0:883E FieldChoiceMoveCursor: merged into `choose_answer` (dialog_state.c)
- C0:BAAB FieldTestEventFlag: `event_flag` (system/game.h)
- C0:BAC1 FieldTestEventFlagFrom300: `event_flag` with FLAG_OBJECTS added
- C0:BAED FieldSplitFlagNumber: `bit_get` and `bit_put` (system/types.h)

Merged, with the tag in the header of the routine that does the work:

- C0:857E FieldDialogClearVram: DialogReset (dialog_state.c)
- C0:8609 FieldDialogSendLetter: FieldDialogMakeTiles (dialog_letters.c)
- C0:898A FieldDialogShiftLetter: FieldDialogJoinLetter (dialog_letters.c)
- C0:9B82 EventBeginLoop: EventLoopBegin (event_flow.c)
- C0:A838 EventScrollLayer1: EventScrollLayer (event_camera_commands.c)
- C0:A881 EventScrollLayer1Exact: EventScrollLayer (event_camera_commands.c)
- C0:A8CE EventScrollLayer2: EventScrollLayer (event_camera_commands.c)
- C0:A917 EventScrollLayer2Exact: EventScrollLayer (event_camera_commands.c)
- C0:A964 EventScrollLayer3: EventScrollLayer (event_camera_commands.c)
- C0:A9AD EventScrollLayer3Exact: EventScrollLayer (event_camera_commands.c)
- C0:B1A3 EventCallAfter: event_call (event_flow.c)
- C0:B23F EventWait15: EventWaitSetTime (event_flow.c)
- C0:B249 EventWait30: EventWaitSetTime (event_flow.c)
- C0:B253 EventWait45: EventWaitSetTime (event_flow.c)
- C0:B25D EventWait60: EventWaitSetTime (event_flow.c)
- C0:B267 EventWait120: EventWaitSetTime (event_flow.c)
- C0:B593 EventFlagSet0xx: EventFlagSet (event_flags.c)
- C0:B5A7 EventFlagSet1xx: EventFlagSet (event_flags.c)
- C0:B5BB EventFlagSet2xx: EventFlagSet (event_flags.c)
- C0:B5CF EventFlagClear0xx: EventFlagClear (event_flags.c)
- C0:B5E3 EventFlagClear1xx: EventFlagClear (event_flags.c)
- C0:B5F7 EventFlagClear2xx: EventFlagClear (event_flags.c)
- C0:B60B EventFlagSet3xx: EventFlagSet (event_flags.c)
- C0:B61F EventFlagSet4xx: EventFlagSet (event_flags.c)
- C0:B633 EventFlagSet5xx: EventFlagSet (event_flags.c)
- C0:B647 EventFlagSet6xx: EventFlagSet (event_flags.c)
- C0:B65B EventFlagClear3xx: EventFlagClear (event_flags.c)
- C0:B66F EventFlagClear4xx: EventFlagClear (event_flags.c)
- C0:B683 EventFlagClear5xx: EventFlagClear (event_flags.c)
- C0:B697 EventFlagClear6xx: EventFlagClear (event_flags.c)

Nothing uses what it makes:

- C0:848A FieldDialogBuildWidths (US): the table of widths it lays out is read by nobody; the letters' own widths are `letter_widths`

Nothing reaches it:

- C0:8641 FieldDialogSendNothing: an empty routine
- C0:AE0D EventTeachSpell: no command leads to it
- C0:BAB6 FieldTestEventFlagFrom100
- C0:BACC FieldTestEventFlagFrom400
- C0:BAD7 FieldTestEventFlagFrom500
- C0:BAE2 FieldTestEventFlagFrom600

Files of the record without a native one: dialog_upload.c; its routines are in dialog_letters.c and dialog_state.c, or above.

Where the plain rule was chosen:

- A drawn letter, a cleared part of a page and the choice's hand are in the tiles in the frame they are made, not in the next.
- EventChangeMagicPoints: filling up is all that the command can do. The amounts to give or take, which are all nothing, are not kept.
- EventPlaySong, EventPlaySongAtVolume, EventFadeInSong: the original waits for the picture's end before it goes on; here the next command follows at once.

The original's bugs in these routines are fixed.
