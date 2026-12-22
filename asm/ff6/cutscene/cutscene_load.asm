; Bringing in the cutscene program, which is packed in ROM and runs from work RAM.

; @routine C2:6800 CutsceneDoorSecond
; WHAT IT DOES: Door to the cutscene program's second entry.
; HOW: A jump, so that the caller's address does not depend on what follows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26800, $C26800)
CutsceneDoorSecond:
    jmp.w CutsceneRunSecond

; @routine C2:6803 CutsceneDoorFirst
; WHAT IT DOES: Door to the cutscene program's first entry.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26803, $C26803)
CutsceneDoorFirst:
    jmp.w CutsceneRunFirst

; @routine C2:6806 CutsceneDoorThird
; WHAT IT DOES: Door to the cutscene program's third entry.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26806, $C26806)
CutsceneDoorThird:
    jmp.w CutsceneRunThird

; @routine C2:6809 CutsceneDoorFourth
; WHAT IT DOES: Door to the cutscene program's fourth entry.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26809, $C26809)
CutsceneDoorFourth:
    jmp.w CutsceneRunFourth

; @routine C2:680C CutsceneRunFirst
; WHAT IT DOES: Unpacks the cutscene program and starts it at its first entry.
; HOW: Loads it, then jumps to $7E:5000; the program returns to the field code itself.
; WAITS: as the cutscene does.
; Entry: nothing. Exit: nothing.
    %at($C2680C, $C2680C)
CutsceneRunFirst:
    jsr.w CutsceneUnpackProgram
    jml CutsceneEntryFirst

; @routine C2:6813 CutsceneRunSecond
; WHAT IT DOES: Unpacks the cutscene program and starts it at its second entry.
; HOW: Loads it, then jumps to $7E:5003.
; WAITS: as the cutscene does.
; Entry: nothing. Exit: nothing.
    %at($C26813, $C26813)
CutsceneRunSecond:
    jsr.w CutsceneUnpackProgram
    jml CutsceneEntrySecond

; @routine C2:681A CutsceneRunThird
; WHAT IT DOES: Unpacks the cutscene program and starts it at its third entry.
; HOW: Loads it, then jumps to $7E:5006.
; WAITS: as the cutscene does.
; Entry: nothing. Exit: nothing.
    %at($C2681A, $C2681A)
CutsceneRunThird:
    jsr.w CutsceneUnpackProgram
    jml CutsceneEntryThird

; @routine C2:6821 CutsceneRunFourth
; WHAT IT DOES: Unpacks the cutscene program and starts it at its fourth entry.
; HOW: Loads it, then jumps to $7E:5009.
; WAITS: as the cutscene does.
; Entry: nothing. Exit: nothing.
    %at($C26821, $C26821)
CutsceneRunFourth:
    jsr.w CutsceneUnpackProgram
    jml CutsceneEntryFourth

; @routine C2:6828 CutsceneUnpackProgram
; WHAT IT DOES: Unpacks the cutscene program from C2:686C to $7E:5000, where it runs.
; HOW: Hands the unpacker its two 24-bit pointers, the source at $F3 and the
; destination at $F6, with the direct page and the zero word at its start put
; in order first. Every register, the data bank and the direct page are saved
; and put back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26828, $C26828)
CutsceneUnpackProgram:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    rep #$10
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    phx
    pld
    ldx.w #$0000
    stx.b zero_word
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$686C
    sty.b cutscene_unpack_from
    lda.b #$C2
    sta.b cutscene_unpack_from+2
    ldy.w #$5000
    sty.b cutscene_unpack_to
    lda.b #$7E
    sta.b cutscene_unpack_to+2
    phb
    lda.b #$7E
    pha
    plb
    jsl BattleGfxUnpack
    plb
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rts
