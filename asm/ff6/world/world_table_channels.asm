; The channels that feed the picture chip line by line on the world map, and what else the
; tilted view stands on: the slope table, the tilt of the sky and the empty layers.

; @routine EE:0569 WorldSetUpChannelsRide
; WHAT IT DOES: Sets up the seven channels that feed the picture chip line by line in the air
; and on a mount.
; HOW: Each has a table of two parts, 124 and 100 lines, with a pointer to its values. Channels
; 4 to 7 give the turned layer's factors A to D (tables at $9F, $A6, $AD, $B4; their pointers
; are filled in each frame), 1 the sky's place across (table at $BB, made elsewhere), 2 the
; added colour (values from $7E:6007) and 3 the edges of both windows (from $7E:620E).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE0569, $EE0569)
WorldSetUpChannelsRide:
    sep #$20
    lda.b #$FC
    sta.b world_matrix_a_table
    sta.b world_matrix_b_table
    sta.b world_matrix_c_table
    sta.b world_matrix_d_table
    sta.l world_shade_table
    sta.l world_window_table
    lda.b #$E4
    sta.b world_matrix_a_table+3
    sta.b world_matrix_b_table+3
    sta.b world_matrix_c_table+3
    sta.b world_matrix_d_table+3
    sta.l world_shade_table+3
    sta.l world_window_table+3
    stz.b world_matrix_a_table+6
    stz.b world_matrix_b_table+6
    stz.b world_matrix_c_table+6
    stz.b world_matrix_d_table+6
    tdc
    sta.l world_shade_table+6
    sta.l world_window_table+6
    rep #$20
    lda.w #$009F
    sta.w A1T4L
    lda.w #$00A6
    sta.w A1T5L
    lda.w #$00AD
    sta.w A1T6L
    lda.w #$00B4
    sta.w A1T7L
    lda.w #$00BB
    sta.w A1T1L
    lda.w #$6000
    sta.w A1T2L
    lda.w #$6207
    sta.w A1T3L
    lda.w #$6007
    sta.l world_shade_table+1
    lda.w #$60FF
    sta.l world_shade_table+4
    lda.w #$620E
    sta.l world_window_table+1
    lda.w #$63FE
    sta.l world_window_table+4
    sep #$20
    lda.b #$42
    sta.w DMAP4
    sta.w DMAP5
    sta.w DMAP6
    sta.w DMAP7
    lda.b #$1B
    sta.w BBAD4
    lda.b #$1C
    sta.w BBAD5
    lda.b #$1D
    sta.w BBAD6
    lda.b #$1E
    sta.w BBAD7
    stz.w A1B4
    stz.w A1B5
    stz.w A1B6
    stz.w A1B7
    stz.w DASB4
    stz.w DASB5
    stz.w DASB6
    stz.w DASB7
    lda.b #$42
    sta.w DMAP1
    lda.b #$0F
    sta.w BBAD1
    stz.w A1B1
    lda.b #$7E
    sta.w DASB1
    lda.b #$42
    sta.w DMAP2
    lda.b #$32
    sta.w BBAD2
    lda.b #$7E
    sta.w A1B2
    lda.b #$7E
    sta.w DASB2
    lda.b #$44
    sta.w DMAP3
    lda.b #$26
    sta.w BBAD3
    lda.b #$7E
    sta.w A1B3
    lda.b #$7E
    sta.w DASB3
    rts

; @routine EE:065F WorldSetUpChannelsWalk
; WHAT IT DOES: The same for the view on foot, which has no sky to move.
; HOW: As WorldSetUpChannelsRide, without channel 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE065F, $EE065F)
WorldSetUpChannelsWalk:
    sep #$20
    lda.b #$FC
    sta.b world_matrix_a_table
    sta.b world_matrix_b_table
    sta.b world_matrix_c_table
    sta.b world_matrix_d_table
    sta.l world_shade_table
    sta.l world_window_table
    lda.b #$E4
    sta.b world_matrix_a_table+3
    sta.b world_matrix_b_table+3
    sta.b world_matrix_c_table+3
    sta.b world_matrix_d_table+3
    sta.l world_shade_table+3
    sta.l world_window_table+3
    stz.b world_matrix_a_table+6
    stz.b world_matrix_b_table+6
    stz.b world_matrix_c_table+6
    stz.b world_matrix_d_table+6
    tdc
    sta.l world_shade_table+6
    sta.l world_window_table+6
    rep #$20
    lda.w #$009F
    sta.w A1T4L
    lda.w #$00A6
    sta.w A1T5L
    lda.w #$00AD
    sta.w A1T6L
    lda.w #$00B4
    sta.w A1T7L
    lda.w #$6000
    sta.w A1T2L
    lda.w #$6207
    sta.w A1T3L
    lda.w #$6007
    sta.l world_shade_table+1
    lda.w #$60FF
    sta.l world_shade_table+4
    lda.w #$620E
    sta.l world_window_table+1
    lda.w #$63FE
    sta.l world_window_table+4
    sep #$20
    lda.b #$42
    sta.w DMAP4
    sta.w DMAP5
    sta.w DMAP6
    sta.w DMAP7
    lda.b #$1B
    sta.w BBAD4
    lda.b #$1C
    sta.w BBAD5
    lda.b #$1D
    sta.w BBAD6
    lda.b #$1E
    sta.w BBAD7
    stz.w A1B4
    stz.w A1B5
    stz.w A1B6
    stz.w A1B7
    stz.w DASB4
    stz.w DASB5
    stz.w DASB6
    stz.w DASB7
    lda.b #$42
    sta.w DMAP2
    lda.b #$32
    sta.w BBAD2
    lda.b #$7E
    sta.w A1B2
    lda.b #$7E
    sta.w DASB2
    lda.b #$44
    sta.w DMAP3
    lda.b #$26
    sta.w BBAD3
    lda.b #$7E
    sta.w A1B3
    lda.b #$7E
    sta.w DASB3
    rts

; @routine EE:073D WorldBuildSlopeTable
; WHAT IT DOES: Makes the table of slanting lines with which the horizon leans when the airship
; turns: 31 slopes, for each how far the line has gone down at 32 places across.
; HOW: Draws each line with whole numbers: twice the slope is added to an error that starts at
; -32, and when it is 32 or more the line goes one down and 64 is taken off. Every value is
; stored as a word though the places are a byte apart, so the last store clears one byte more.
; WAITS: no.
; Entry: nothing. Exit: nothing; the table is at $7E:B862.
    %at($EE073D, $EE073D)
WorldBuildSlopeTable:
    rep #$20
    rep #$10
    lda.w #$0001
    sta.b world_loop_count_1
    ldx.w #$0000
.L1:
    ldy.w #$0020
    lda.w #$FFE0
    sta.b world_scratch_1
    stz.b world_scratch_2
.L2:
    lda.b world_loop_count_1
    asl a
    clc
    adc.b world_scratch_1
    cmp.w #$0020
    bmi .L3
    inc.b world_scratch_2
    sec
    sbc.w #$0040
.L3:
    sta.b world_scratch_1
    lda.b world_scratch_2
    sta.l world_slopes,x
    inx
    dey
    bne .L2
    inc.b world_loop_count_1
    lda.b world_loop_count_1
    cmp.w #$0020
    bne .L1
    rts

; @routine EE:077A WorldClearColumnShifts
; WHAT IT DOES: Clears the table in video memory that shifts the sky's columns one by one.
; HOW: Writes high bytes only, from $4C00: 32 of 0 for the shifts across, then 32 of $40, which
; says that the shift down of the column is for the second layer. The low bytes come each frame.
; WAITS: no.
; Entry: the picture off. Exit: nothing.
    %at($EE077A, $EE077A)
WorldClearColumnShifts:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4C00
    stx.w VMADDL
    lda.b #$40
    ldx.w #$0020
.L1:
    stz.w VMDATAH
    dex
    bne .L1
    ldx.w #$0020
.L2:
    sta.w VMDATAH
    dex
    bne .L2
    rts

; @routine EE:079E WorldClearSkyLayer
; WHAT IT DOES: Empties a layer's map and the first of its tiles in video memory.
; HOW: 1024 words of 0 from $4000, then 32 from $5000.
; WAITS: no.
; Entry: the picture off, the address going up after a high byte. Exit: nothing.
    %at($EE079E, $EE079E)
WorldClearSkyLayer:
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #$0000
    ldy.w #$0400
.L1:
    stx.w VMDATAL
    dey
    bne .L1
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #$0000
    ldy.w #$0020
.L2:
    stx.w VMDATAL
    dey
    bne .L2
    rts
