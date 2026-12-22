; Far ways into the world map's own routines, for the other parts of the program.

; @routine EE:1978 WorldFarGroundScale
; WHAT IT DOES: Far door to the routine that works out the ground's scale for each screen line
; when the view does not turn.
; HOW: Calls it and puts the register widths back.
; WAITS: no.
; Entry: the view in $87 to $90. Exit: nothing.
    %at($EE1978, $EE1978)
WorldFarGroundScale:
    jsr.w WorldGroundMatrixLevel
    sep #$20
    rep #$10
    rtl

; @routine EE:1980 WorldFarGroundTurned
; WHAT IT DOES: Far door to the routine that works out the ground's scale and turn for each screen
; line.
; HOW: Calls it and puts the register widths back.
; WAITS: no.
; Entry: the view in $73 and $87 to $90. Exit: nothing.
    %at($EE1980, $EE1980)
WorldFarGroundTurned:
    jsr.w WorldGroundPerspective
    sep #$20
    rep #$10
    rtl

; @routine EE:1988 WorldFarNumberTable
; WHAT IT DOES: Far door to the routine at EE:AC18, which works out the table at $7E:BC62 from the
; number in $58.
; HOW: Calls it and puts the register widths back.
; WAITS: no.
; Entry: the number in $58. Exit: nothing.
    %at($EE1988, $EE1988)
WorldFarNumberTable:
    jsr.w WorldCircleWidths
    sep #$20
    rep #$10
    rtl

; @routine EE:1990 WorldFarKeepFieldState
; WHAT IT DOES: Far door to the routine that puts the field program's variables aside.
; HOW: Calls the copy of $0520 to $0BFF to $7E:F120.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE1990, $EE1990)
WorldFarKeepFieldState:
    jsr.w WorldKeepFieldState
    rtl

; @routine EE:1994 WorldFarFieldStateBack
; WHAT IT DOES: Far door to the routine that brings the field program's variables back.
; HOW: Calls the copy of $7E:F120 to $0520 and on, $06E0 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE1994, $EE1994)
WorldFarFieldStateBack:
    jsr.w WorldFieldStateBack
    rtl
