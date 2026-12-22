; level_report.asm: telling the S-CPU how loud each voice is at this moment.

org !AT_ReportLevels

; @routine SPC:10DF ReportLevels
; WHAT IT DOES: In report mode (command $FF, 1) answers the S-CPU with a level meter of
; the voices in place of the usual answers: four voices each tick, voices 0 to 3 and 4
; to 7 in turn.
; HOW: Each port gets one voice: the DSP's output of the voice times its left volume in
; bits 4 to 6 and its right in bits 0 to 2. Bit 7 is set for voices 4 to 7. zTemp to
; zTemp + 3 collect the answer, zTemp + 5 and zTemp + 6 walk through it and through
; zVoiceLevels. The output is signed, but is multiplied as if it were not.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
ReportLevels:
    mov a,#!zTemp
    mov.b !zTemp+5,a
    mov a,#!zVoiceLevels
    mov !zTemp2,#$00
    bbs !zModeFlags.4,.upper_half
    mov !zVoiceBit,#$09
    bra .set_ends
.upper_half:
    mov !zVoiceBit,#$49
    clrc
    adc a,#$08
    set1 !zTemp2.7
.set_ends:
    mov.b !zTemp+6,a
    clrc
    adc a,#$08
    mov.b !zVoiceQueue,a
.next_voice:
    mov.b x,!zTemp+6
    mov.b y,!zVoiceBit
    mov.b !DSP_ADDRESS,y
    mov.b y,!DSP_DATA
    push y
    mov a,(x+)
    asl a
    mul ya
    mov a,y
    and a,#$70
    mov.b !zTemp+4,a
    pop y
    mov a,(x+)
    asl a
    mul ya
    mov a,y
    mov.b !zTemp+6,x
    mov.b x,!zTemp+5
    xcn a
    and a,#$07
    or.b a,!zTemp+4
    or.b a,!zTemp2
    mov (x+),a
    mov.b !zTemp+5,x
    clrc
    adc !zVoiceBit,#$10
    cmp !zTemp+6,!zVoiceQueue
    bne .next_voice
    movw ya,!zTemp
    movw !PORT0,ya
    movw ya,!zTemp+2
    movw !PORT2,ya
    not1 !zModeFlags.4
    ret
