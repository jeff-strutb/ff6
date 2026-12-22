; echo_delay.asm: changing the length of the echo without a burst of noise.
;
; The DSP picks a new echo length up only when it has gone round the old
; one, and writes to the buffer all the while. So writes are switched off,
; the old length is waited out, then the new.

org !AT_WaitEchoTime

; @routine SPC:0FEF WaitEchoTime
; WHAT IT DOES: Waits as long as an echo delay takes to go round.
; HOW: Timer 1 ticks every 16 ms, as long as one unit of delay. It is stopped, its
; count emptied, and restarted; then its ticks are counted up to the delay. Of several
; ticks read at once only one counts, and a delay of 0 would wait for 256.
; WAITS: for timer 1.
; Entry: X the zero page address of the delay. Exit: X kept.
WaitEchoTime:
    mov !CONTROL,#$05
    mov.b a,!COUNTER1
    mov !CONTROL,#$07
    mov a,#$00
.wait:
    mov.b y,!COUNTER1
    beq .wait
    inc a
    cmp a,(x)
    bne .wait
    ret

; @routine SPC:1002 SetEchoDelay
; WHAT IT DOES: Command $FC, and part of the driver's start: sets the length of the
; echo.
; HOW: 0 to 15 units of 16 ms, each 2 KB of memory. BeginEchoDelay sets it with writes
; off, FinishEchoDelay lets the echo sound again. With no music the echo volume goes to
; 0.
; WAITS: for the echo to go round at the old and at the new length, and everything
; stands still meanwhile.
; Entry: zParam1 the delay. Exit: nothing kept.
SetEchoDelay:
    and !zParam1,#$0F
    mov !zEchoDelay,!zParam1
    call BeginEchoDelay
    call FinishEchoDelay
    mov.b a,!zMusicVoices
    bne .done
    mov.b !zEchoVolume+1,a
.done:
    ret

; @routine SPC:1015 BeginEchoDelay
; WHAT IT DOES: Switches the echo's writes off and sets its new length and place.
; HOW: The old length is read back from the DSP. The buffer ends at $F500, just below
; the per-track words, and starts eight pages a unit before. Then the old length is
; waited out; an old length of 0 waits for 256 ticks, four seconds.
; WAITS: for timer 1.
; Entry: zEchoDelay the length. Exit: nothing kept.
BeginEchoDelay:
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    or a,#$20
    mov.b !DSP_DATA,a
    mov y,#$7D
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$0F
    mov.b !zEchoDelayOld,a
    mov.b a,!zEchoDelay
    call WriteDsp
    asl a
    asl a
    asl a
    eor a,#$FF
    inc a
    clrc
    adc a,#$F5
    mov y,#!DSP_ECHO_PAGE
    call WriteDsp
    mov x,#$81
    call WaitEchoTime
    ret

; @routine SPC:1041 FinishEchoDelay
; WHAT IT DOES: Waits the new echo length out and switches the echo's writes on again.
; HOW: A length of 0 needs no wait.
; WAITS: for timer 1.
; Entry: zEchoDelay the length. Exit: nothing kept.
FinishEchoDelay:
    mov.b a,!zEchoDelay
    beq .writes_on
    mov x,#$80
    call WaitEchoTime
.writes_on:
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    and a,#$DF
    mov.b !DSP_DATA,a
    ret
