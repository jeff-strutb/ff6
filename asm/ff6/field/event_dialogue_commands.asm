; Event commands that open the text window and hold the script for it.

; @routine C0:A475 EventShowText
; WHAT IT DOES: Event command $48: opens the text window and lets the script go on.
; HOW: Notes the text's number, where the window goes and whether it has a frame, finds
; the text and sets the window's state to 1.
; WAITS: no.
; Entry: the text word after the command. Exit: what the script's next commands leave.
    %at($C0A475, $C0A3AA)
EventShowText:
    rep #$20
    lda.b event_parameters
    and.w #$1FFF
    sta.b dialog_message
    tdc
    sep #$20
    lda.b event_parameters+1
    bmi .L1
    lda.b #$01
    bra .L2
.L1:
    lda.b #$12
.L2:
    sta.b dialog_window_first_row
    lda.b event_parameters+1
    and.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w dialog_text_only
    jsr.w DialogOpenMessage
    lda.b #$01
    sta.b dialog_window_state
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A4A6 EventHoldForTextEnd
; WHAT IT DOES: Event command $49: holds the script until the text window has closed.
; HOW: Leaves without moving the script on while $BA is not zero, so the command comes
; round again on the next pass.
; WAITS: no; the script is held, not the program.
; Entry: nothing of its own. Exit: the window's state while held, else what the script's
; next commands leave.
    %at($C0A4A6, $C0A3DB)
EventHoldForTextEnd:
    lda.b dialog_window_state
    beq .L1
    rts
.L1:
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A4B0 EventHoldForTextKey
; WHAT IT DOES: Event command $4A: holds the script until the text stands still for a key.
; HOW: Leaves without moving the script on until $D3 is 1, which is when the text code
; looks for a new press.
; WAITS: no; the script is held, not the program.
; Entry: nothing of its own. Exit: the state while held, else what the script's next
; commands leave.
    %at($C0A4B0, $C0A3E5)
EventHoldForTextKey:
    lda.b dialog_key_wait
    cmp.b #$01
    beq .L1
    rts
.L1:
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A4BC EventShowTextAndHold
; WHAT IT DOES: Event command $4B: opens the text window and holds the script until it has closed.
; HOW: Opens it as command $48 does, then calls the event at CA:0001 as a subroutine by
; writing that address over the command's own bytes; the script goes on when it returns.
; WAITS: no; the script is held, not the program.
; Entry: the text word after the command. Exit: what the called event's commands leave.
    %at($C0A4BC, $C0A3F1)
EventShowTextAndHold:
    rep #$20
    lda.b event_parameters
    and.w #$1FFF
    sta.b dialog_message
    tdc
    sep #$20
    lda.b event_parameters+1
    bmi .L1
    lda.b #$01
    bra .L2
.L1:
    lda.b #$12
.L2:
    sta.b dialog_window_first_row
    lda.b event_parameters+1
    and.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w dialog_text_only
    jsr.w DialogOpenMessage
    lda.b #$01
    sta.b dialog_window_state
    lda.b #$01
    sta.b event_parameters
    lda.b #$00
    sta.b event_parameters+1
    lda.b #$00
    sta.b event_parameters+2
    lda.b #$03
    jmp.w EventCallAfter
