; The ending's tables that change the screen's registers from line to line.

; @routine C3:D34B EndingSplitTable
; WHAT IT DOES: Splits the picture: the backdrop in the usual way above, the turning ground below.
; HOW: Sets up the four matrix channels, then channel 1 for BGMODE: 71 lines of mode 1, then mode 7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D34B, $C3E2F6)
EndingSplitTable:
    jsl EndingGroundWholeChannels
    stz.w DMAP1
    lda.b #$05
    sta.w BBAD1
    ldy.w #ver($D36A,$E315)
    sty.w A1T1L
    lda.b #$C3
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b menu_table_channels
    rts

; @routine C3:D36F EndingHazeLayersTable
; WHAT IT DOES: Lets the haze lie on the ground but not on the backdrop.
; HOW: Channel 3 writes the pair CGWSEL and CGADSUB: one setting for the first 71 lines, another below.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D36F, $C3E31A)
EndingHazeLayersTable:
    lda.b #$01
    sta.w DMAP3
    lda.b #$30
    sta.w BBAD3
    ldy.w #ver($D3A7,$E352)
    sty.w A1T3L
    lda.b #$C3
    sta.w A1B3
    sta.w DASB3
    lda.b #$08
    tsb.b menu_table_channels
    rts

; @routine C3:D38C EndingHazeTable
; WHAT IT DOES: Makes a haze that is thickest at the horizon and thins out towards the front.
; HOW: Channel 2 writes COLDATA: nothing for 71 lines, then a grey that starts at 13 of 31 and falls to 0 in
; steps that grow longer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D38C, $C3E337)
EndingHazeTable:
    stz.w DMAP2
    lda.b #$32
    sta.w BBAD2
    ldy.w #ver($D3AE,$E359)
    sty.w A1T2L
    lda.b #$C3
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b menu_table_channels
    rts
