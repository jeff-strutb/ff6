; The event flags: 1792 bits from $1E80 up that tell what has happened so far, and the
; bits that battles keep. Commands that set and clear them, and the ways to ask.

; @routine C0:B593 EventFlagSet0xx
; WHAT IT DOES: Event command $D0: sets one of the event flags $000 to $0FF.
; HOW: One bit at $1E80.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B593, $C0B4C8)
EventFlagSet0xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    ora.l bit_table,x
    sta.w event_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B5A7 EventFlagSet1xx
; WHAT IT DOES: Event command $D2: sets one of the event flags $100 to $1FF.
; HOW: One bit at $1EA0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B5A7, $C0B4DC)
EventFlagSet1xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+32,y
    ora.l bit_table,x
    sta.w event_flags+32,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B5BB EventFlagSet2xx
; WHAT IT DOES: Event command $D4: sets one of the event flags $200 to $2FF.
; HOW: One bit at $1EC0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B5BB, $C0B4F0)
EventFlagSet2xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+64,y
    ora.l bit_table,x
    sta.w event_flags+64,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B5CF EventFlagClear0xx
; WHAT IT DOES: Event command $D1: clears one of the event flags $000 to $0FF.
; HOW: One bit at $1E80.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B5CF, $C0B504)
EventFlagClear0xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    and.l bit_clear_table,x
    sta.w event_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B5E3 EventFlagClear1xx
; WHAT IT DOES: Event command $D3: clears one of the event flags $100 to $1FF.
; HOW: One bit at $1EA0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B5E3, $C0B518)
EventFlagClear1xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+32,y
    and.l bit_clear_table,x
    sta.w event_flags+32,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B5F7 EventFlagClear2xx
; WHAT IT DOES: Event command $D5: clears one of the event flags $200 to $2FF.
; HOW: One bit at $1EC0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B5F7, $C0B52C)
EventFlagClear2xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+64,y
    and.l bit_clear_table,x
    sta.w event_flags+64,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B60B EventFlagSet3xx
; WHAT IT DOES: Event command $D6: sets one of the event flags $300 to $3FF.
; HOW: One bit at $1EE0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B60B, $C0B540)
EventFlagSet3xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags,y
    ora.l bit_table,x
    sta.w object_shown_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B61F EventFlagSet4xx
; WHAT IT DOES: Event command $D8: sets one of the event flags $400 to $4FF.
; HOW: One bit at $1F00.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B61F, $C0B554)
EventFlagSet4xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+32,y
    ora.l bit_table,x
    sta.w object_shown_flags+32,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B633 EventFlagSet5xx
; WHAT IT DOES: Event command $DA: sets one of the event flags $500 to $5FF.
; HOW: One bit at $1F20.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B633, $C0B568)
EventFlagSet5xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+64,y
    ora.l bit_table,x
    sta.w object_shown_flags+64,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B647 EventFlagSet6xx
; WHAT IT DOES: Event command $DC: sets one of the event flags $600 to $6FF.
; HOW: One bit at $1F40.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B647, $C0B57C)
EventFlagSet6xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+96,y
    ora.l bit_table,x
    sta.w object_shown_flags+96,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B65B EventFlagClear3xx
; WHAT IT DOES: Event command $D7: clears one of the event flags $300 to $3FF.
; HOW: One bit at $1EE0.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B65B, $C0B590)
EventFlagClear3xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags,y
    and.l bit_clear_table,x
    sta.w object_shown_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B66F EventFlagClear4xx
; WHAT IT DOES: Event command $D9: clears one of the event flags $400 to $4FF.
; HOW: One bit at $1F00.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B66F, $C0B5A4)
EventFlagClear4xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+32,y
    and.l bit_clear_table,x
    sta.w object_shown_flags+32,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B683 EventFlagClear5xx
; WHAT IT DOES: Event command $DB: clears one of the event flags $500 to $5FF.
; HOW: One bit at $1F20.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B683, $C0B5B8)
EventFlagClear5xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+64,y
    and.l bit_clear_table,x
    sta.w object_shown_flags+64,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B697 EventFlagClear6xx
; WHAT IT DOES: Event command $DD: clears one of the event flags $600 to $6FF.
; HOW: One bit at $1F40.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B697, $C0B5CC)
EventFlagClear6xx:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+96,y
    and.l bit_clear_table,x
    sta.w object_shown_flags+96,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B6AB EventBattleFlagSet
; WHAT IT DOES: Event command $B8: sets one of the flags that battles keep.
; HOW: One bit at $1DC9.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B6AB, $C0B5E0)
EventBattleFlagSet:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w battle_flags,y
    ora.l bit_table,x
    sta.w battle_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B6BF EventBattleFlagClear
; WHAT IT DOES: Event command $B9: clears one of the flags that battles keep.
; HOW: One bit at $1DC9.
; WAITS: no.
; Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
    %at($C0B6BF, $C0B5F4)
EventBattleFlagClear:
    lda.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w battle_flags,y
    and.l bit_clear_table,x
    sta.w battle_flags,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:BA81 EventNoteLeaderAndButton
; WHAT IT DOES: Puts where the party's leader looks, and whether the A button is down, among
; the event flags, where scripts can ask for them.
; HOW: Event flags $1B0 to $1B3 are the four ways to look, of which one is set, and $1B4 is
; the button. The event loop calls this before each command.
; WAITS: no.
; Entry: acc, whose high byte is that of the table's index (0). Exit: nothing.
    %at($C0BA81, $C0B9B6)
EventNoteLeaderAndButton:
    ldy.w leader_object
    lda.w object_facing,y
    tax
    lda.w event_leader_flags
    and.b #$F0
    ora.l bit_table,x
    sta.w event_leader_flags
    lda.b pad_pressed_low
    bpl .L1
    lda.w event_leader_flags
    ora.b #$10
    sta.w event_leader_flags
    bra .L2
.L1:
    lda.w event_leader_flags
    and.b #$EF
    sta.w event_leader_flags
.L2:
    rts

; @routine C0:BAAB FieldTestEventFlag
; WHAT IT DOES: Asks for an event flag, any of them by its whole number.
; HOW: The number's low three bits pick the bit, the rest the byte from $1E80 up. It makes no
; difference if the accumulator comes in with 16 bits: the routine that splits the number
; leaves it at 8, so one byte of flags is read either way.
; WAITS: no.
; Entry: number, the flag. Exit: a, the flag's bit where it stands in its byte, or 0; z, true
; if the flag is clear. The other width hands back a alone.
    %at($C0BAAB, $C0B9E0)
FieldTestEventFlag:
    jsr.w FieldSplitFlagNumber
    lda.w event_flags,y
    and.l bit_table,x
    rts

; @routine C0:BAB6 FieldTestEventFlagFrom100
; WHAT IT DOES: Asks for an event flag counted from $100. Nothing calls it.
; HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
; WAITS: no.
; Entry: number, the flag less $100. Exit: nothing.
    %at($C0BAB6, $C0B9EB)
FieldTestEventFlagFrom100:
    jsr.w FieldSplitFlagNumber
    lda.w event_flags+32,y
    and.l bit_table,x
    rts

; @routine C0:BAC1 FieldTestEventFlagFrom300
; WHAT IT DOES: Asks for an event flag counted from $300, the ones that say whether an
; object is on its map.
; HOW: One bit at $1EE0.
; WAITS: no.
; Entry: number, the flag less $300. Exit: its bit where it stands in its byte, or 0.
    %at($C0BAC1, $C0B9F6)
FieldTestEventFlagFrom300:
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags,y
    and.l bit_table,x
    rts

; @routine C0:BACC FieldTestEventFlagFrom400
; WHAT IT DOES: Asks for an event flag counted from $400. Nothing calls it.
; HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
; WAITS: no.
; Entry: number, the flag less $400. Exit: nothing.
    %at($C0BACC, $C0BA01)
FieldTestEventFlagFrom400:
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+32,y
    and.l bit_table,x
    rts

; @routine C0:BAD7 FieldTestEventFlagFrom500
; WHAT IT DOES: Asks for an event flag counted from $500. Nothing calls it.
; HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
; WAITS: no.
; Entry: number, the flag less $500. Exit: nothing.
    %at($C0BAD7, $C0BA0C)
FieldTestEventFlagFrom500:
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+64,y
    and.l bit_table,x
    rts

; @routine C0:BAE2 FieldTestEventFlagFrom600
; WHAT IT DOES: Asks for an event flag counted from $600. Nothing calls it.
; HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
; WAITS: no.
; Entry: number, the flag less $600. Exit: nothing.
    %at($C0BAE2, $C0BA17)
FieldTestEventFlagFrom600:
    jsr.w FieldSplitFlagNumber
    lda.w object_shown_flags+96,y
    and.l bit_table,x
    rts

; @routine C0:BAED FieldSplitFlagNumber
; WHAT IT DOES: Finds where a flag is: which byte of its block, and which bit of that.
; HOW: Splits the number at its third bit. The bit goes into the tables of masks at
; C0:BAFC (the bit alone) and C0:BB04 (all but the bit).
; WAITS: no.
; Entry: number, the flag. Exit: x and a, the bit's number; y, the byte's.
    %at($C0BAED, $C0BA22)
FieldSplitFlagNumber:
    rep #$20
    tax
    lsr a
    lsr a
    lsr a
    tay
    tdc
    sep #$20
    txa
    and.b #$07
    tax
    rts

; @routine C0:BB0C FieldClearEventFlags
; WHAT IT DOES: Clears the event flags $000 to $2FF for a new game.
; HOW: 96 bytes from $1E80.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BB0C, $C0BA41)
FieldClearEventFlags:
    ldx.b zero_word
.L1:
    stz.w event_flags,x
    inx
    cpx.w #$0060
    bne .L1
    rts

; @routine C0:BB18 FieldClearChestFlags
; WHAT IT DOES: Clears the flags of the chests that have been opened, for a new game.
; HOW: 48 bytes from $1E40.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BB18, $C0BA4D)
FieldClearChestFlags:
    ldx.b zero_word
.L1:
    stz.w chest_flags,x
    inx
    cpx.w #$0030
    bne .L1
    rts
