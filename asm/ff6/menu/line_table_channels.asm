; The channels that change screen registers line by line: shaded windows, and the ending's ground.

; @routine D4:CA1D MenuWindowShading
; WHAT IT DOES: Gives the menu's windows their shading, light at the top and dark at the bottom.
; HOW: Two channels change the colour sum on layer 2 down the picture. Channel 3 writes the grey to COLDATA,
; from the table that the list at D4:CA7C names; channel 4 writes CGADSUB, from the list at D4:CA71, so
; that the grey is added in the upper half of a window and taken away in the lower. The registers get
; the setting for the first line: take away, from layer 2 alone, a grey of 0.
; WAITS: no.
; Entry: A is the arrangement of windows: 0 one shading for the whole screen, 1 the four windows
; of the saved games, 2 the colosseum's. Exit: nothing.
    %at($D4CA1D, $D4CA1D)
MenuWindowShading:
    xba
    lda.b zero_word
    xba
    asl a
    tax
    rep #$20
    lda.l menu_shading_grey_tables,x
    sta.w A1T3L
    lda.l menu_shading_sum_tables,x
    sta.w A1T4L
    sep #$20
    stz.w DMAP3
    lda.b #$32
    sta.w BBAD3
    lda.b #$D4
    sta.w A1B3
    sta.w DASB3
    sta.w A1B4
    sta.w DASB4
    stz.w DMAP4
    lda.b #$31
    sta.w BBAD4
    lda.b #$18
    tsb.b menu_table_channels
    lda.b #$80
    sta.w CGWSEL
    lda.b #$82
    sta.w CGADSUB
    lda.b #$17
    sta.w TM
    lda.b #$17
    sta.w TS
    lda.b #$E0
    sta.w COLDATA
    rtl

; @routine D4:CB8F EndingGroundWholeChannels
; WHAT IT DOES: Has the ending's turning ground fill the whole picture.
; HOW: Channels 4 to 7 write the mode 7 matrix on every line, through three small tables at D4:CBE7 that
; point at the numbers from $0604 (cosines), $07C6 (sines) and $0988 (the sines' negatives).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CB8F, $D4CB8F)
EndingGroundWholeChannels:
    lda.b #$42
    sta.w DMAP4
    sta.w DMAP5
    sta.w DMAP6
    sta.w DMAP7
    lda.b #$1B
    sta.w BBAD4
    inc a
    sta.w BBAD5
    inc a
    sta.w BBAD6
    inc a
    sta.w BBAD7
    ldy.w #$CBE7
    sty.w A1T4L
    ldy.w #$CBEE
    sty.w A1T5L
    ldy.w #$CBF5
    sty.w A1T6L
    ldy.w #$CBE7
    sty.w A1T7L
    lda.b #$D4
    sta.w A1B4
    sta.w A1B5
    sta.w A1B6
    sta.w A1B7
    lda.b #$00
    sta.w DASB4
    sta.w DASB5
    sta.w DASB6
    sta.w DASB7
    lda.b #$F0
    tsb.b menu_table_channels
    rtl

; @routine D4:CBFC EndingGroundHorizonChannels
; WHAT IT DOES: Has the ending show one part of the map upright in the upper 124 lines and the ground, turned
; and slanting away, in the 100 below, with a haze that is brightest just above the line between them.
; HOW: Channels 4 to 7 write the mode 7 matrix, through the tables at D4:CD25: one set of numbers for all of
; the upper part, a new one on every line below. Channel 1 gives each part its own scroll, from
; $7E:B68D and $7E:B691, and channel 2 its own centre, from $7E:B695 and $7E:B699. Channel 3 writes CGWSEL,
; CGADSUB, COLDATA and SETINI from D4:CC98: a grey added to layer 1 that grows from line 99 on
; and fades again, and after it the ground scenes' own setting, which takes the sprites' colours away.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CBFC, $D4CBFC)
EndingGroundHorizonChannels:
    lda.b #$43
    sta.w DMAP1
    sta.w DMAP2
    lda.b #$42
    sta.w DMAP4
    sta.w DMAP5
    sta.w DMAP6
    sta.w DMAP7
    lda.b #$0D
    sta.w BBAD1
    lda.b #$1F
    sta.w BBAD2
    lda.b #$1B
    sta.w BBAD4
    inc a
    sta.w BBAD5
    inc a
    sta.w BBAD6
    inc a
    sta.w BBAD7
    ldy.w #$CD3A
    sty.w A1T1L
    ldy.w #$CD41
    sty.w A1T2L
    ldy.w #$CD25
    sty.w A1T4L
    ldy.w #$CD2C
    sty.w A1T5L
    ldy.w #$CD33
    sty.w A1T6L
    ldy.w #$CD25
    sty.w A1T7L
    lda.b #$D4
    sta.w A1B1
    sta.w A1B2
    sta.w A1B4
    sta.w A1B5
    sta.w A1B6
    sta.w A1B7
    lda.b #$00
    sta.w DASB4
    sta.w DASB5
    sta.w DASB6
    sta.w DASB7
    lda.b #$7E
    sta.w DASB1
    sta.w DASB2
    lda.b #$04
    sta.w DMAP3
    lda.b #$30
    sta.w BBAD3
    ldy.w #$CC98
    sty.w A1T3L
    lda.b #$D4
    sta.w A1B3
    sta.w DASB3
    lda.b #$FE
    tsb.b menu_table_channels
    rtl

; @routine D4:CE55 EndingGroundAndSpritesOnly
; WHAT IT DOES: Has the ending scene in which the ground draws away show layer 1 and the sprites, no more.
; HOW: Builds a table at $7E:9D89, twice 112 lines with the value $11, and lets channel 1 write it to TM. The
; table has no end mark, but its 224 lines are the whole picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CE55, $D4CE55)
EndingGroundAndSpritesOnly:
    lda.b #$70
    sta.l menu_list_entries
    sta.l menu_counted_list+1
    lda.b #$11
    sta.l menu_counted_list
    sta.l menu_counted_list+2
    stz.w DMAP1
    lda.b #$2C
    sta.w BBAD1
    ldy.w #$9D89
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    lda.b #$7E
    sta.w DASB1
    lda.b #$02
    tsb.b menu_table_channels
    rtl
