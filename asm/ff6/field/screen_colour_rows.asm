; The field screen's rows of fixed colour and colour math, and the dialogue window's shading.

; @routine C0:3C33 FieldFixedColourPointersInit
; WHAT IT DOES: Gives every row of the screen no fixed colour.
; HOW: Points the 27 entries of the fixed colour table at the set in $8753.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03C33, $C03C33)
FieldFixedColourPointersInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$8753
    sta.w fixed_colour_table+1,x
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:3C50 FieldFixedColourSetsInit
; WHAT IT DOES: Builds the lines of fixed colour: none, the dialogue window's
; shading at each of its sizes, and two fades for a picture with soft edges.
; HOW: Sent through the work RAM port. A line's two bytes go one after the
; other to the fixed colour register, so each value is there twice. $8943 on
; holds 200 lines from ROM, the shading for a window of 9, 7, 5, 3 and 1 rows;
; $8903 16 lines from strong to weak; $8923 the same 16 the other way round.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03C50, $C03C50)
FieldFixedColourSetsInit:
    ldx.w #$8753
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldx.b zero_word
.L1:
    lda.b #$E0
    sta.w WMDATA
    lda.b #$00
    sta.w WMDATA
    inx
    cpx.w #$0008
    bne .L1
    ldx.w #$8943
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldx.b zero_word
.L2:
    lda.l window_shade_colours,x
    sta.w WMDATA
    lda.l window_shade_colours,x
    sta.w WMDATA
    inx
    cpx.w #$00C8
    bne .L2
    ldx.w #$8903
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldx.b zero_word
.L3:
    lda.l soft_edge_colours,x
    sta.w WMDATA
    sta.w WMDATA
    inx
    cpx.w #$0010
    bne .L3
    ldx.w #$8923
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$0010
.L4:
    lda.l soft_edge_colours_end_base,x
    sta.w WMDATA
    sta.w WMDATA
    dex
    bne .L4
    rts

; @routine C0:3D9F FieldColourMathPointersInit
; WHAT IT DOES: Gives every row of the screen the map's own colour math.
; HOW: Points the 27 entries of the colour math table at the set in $8C63.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03D9F, $C03D9F)
FieldColourMathPointersInit:
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b zero_word
.L1:
    lda.w #$8C63
    sta.w colour_math_table+1,x
    inx
    inx
    inx
    cpx.w #$0051
    bne .L1
    tdc
    sep #$20
    tdc
    pha
    plb
    rts

; @routine C0:3DBC FieldColourMathSetsInit
; WHAT IT DOES: Builds the lines of colour math: the map's own, the dialogue
; window's at each of its sizes, and three for text and soft edges.
; HOW: A line is two bytes, how the math works and which layers it is for.
; $8C63 has the map's, from $50 and $4E; $8C73 the same for no layer; $8C83
; adds on every layer, $8C93 subtracts. $8AD3 on is the shading of a window of
; 9, 7, 5, 3 and 1 rows: the upper half of each adds the fixed colour to layer
; 1, the lower half subtracts it, which is why the halves are counted in
; pieces of 4 lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03DBC, $C03DBC)
FieldColourMathSetsInit:
    lda.b #$7E
    pha
    plb
    ldx.b zero_word
.L1:
    lda.b colour_math_control
    sta.w colour_math_set_map,x
    sta.w colour_math_set_none,x
    lda.b colour_math_layers
    sta.w colour_math_set_map+1,x
    tdc
    sta.w colour_math_set_none+1,x
    lda.b #$20
    sta.w window_shade_math,x
    sta.w window_shade_math+16,x
    sta.w window_shade_math+32,x
    sta.w window_shade_math+48,x
    sta.w window_shade_math+64,x
    sta.w window_shade_math+80,x
    sta.w window_shade_math+96,x
    sta.w window_shade_math+112,x
    sta.w window_shade_math+128,x
    sta.w window_shade_math+144,x
    sta.w window_shade_math+160,x
    sta.w window_shade_math+176,x
    sta.w window_shade_math+192,x
    sta.w window_shade_math+208,x
    sta.w window_shade_math+224,x
    sta.w window_shade_math+240,x
    sta.w window_shade_math+256,x
    sta.w window_shade_math+272,x
    sta.w window_shade_math+288,x
    sta.w window_shade_math+304,x
    sta.w window_shade_math+320,x
    sta.w window_shade_math+336,x
    sta.w window_shade_math+352,x
    sta.w window_shade_math+368,x
    sta.w window_shade_math+384,x
    sta.w colour_math_set_add,x
    sta.w colour_math_set_subtract,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    ldx.b zero_word
.L2:
    lda.b #$01
    sta.w window_shade_math+1,x
    sta.w window_shade_math+9,x
    sta.w window_shade_math+17,x
    sta.w window_shade_math+25,x
    sta.w window_shade_math+33,x
    sta.w window_shade_math+41,x
    sta.w window_shade_math+49,x
    sta.w window_shade_math+57,x
    sta.w window_shade_math+65,x
    sta.w window_shade_math+145,x
    sta.w window_shade_math+153,x
    sta.w window_shade_math+161,x
    sta.w window_shade_math+169,x
    sta.w window_shade_math+177,x
    sta.w window_shade_math+185,x
    sta.w window_shade_math+193,x
    sta.w window_shade_math+257,x
    sta.w window_shade_math+265,x
    sta.w window_shade_math+273,x
    sta.w window_shade_math+281,x
    sta.w window_shade_math+289,x
    sta.w window_shade_math+337,x
    sta.w window_shade_math+345,x
    sta.w window_shade_math+353,x
    sta.w window_shade_math+385,x
    lda.b #$1F
    sta.w colour_math_set_add+1,x
    sta.w colour_math_set_add+9,x
    lda.b #$81
    sta.w window_shade_math+73,x
    sta.w window_shade_math+81,x
    sta.w window_shade_math+89,x
    sta.w window_shade_math+97,x
    sta.w window_shade_math+105,x
    sta.w window_shade_math+113,x
    sta.w window_shade_math+121,x
    sta.w window_shade_math+129,x
    sta.w window_shade_math+137,x
    sta.w window_shade_math+201,x
    sta.w window_shade_math+209,x
    sta.w window_shade_math+217,x
    sta.w window_shade_math+225,x
    sta.w window_shade_math+233,x
    sta.w window_shade_math+241,x
    sta.w window_shade_math+249,x
    sta.w window_shade_math+297,x
    sta.w window_shade_math+305,x
    sta.w window_shade_math+313,x
    sta.w window_shade_math+321,x
    sta.w window_shade_math+329,x
    sta.w window_shade_math+361,x
    sta.w window_shade_math+369,x
    sta.w window_shade_math+377,x
    sta.w window_shade_math+393,x
    lda.b #$9F
    sta.w colour_math_set_subtract+1,x
    sta.w colour_math_set_subtract+9,x
    inx
    inx
    cpx.w #$0008
    beq .L3
    jmp.w .L2
.L3:
    tdc
    pha
    plb
    rts
