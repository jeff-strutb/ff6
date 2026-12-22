; The battle's HDMA channels: scrolling, windows and colour, line by line.

; @routine C1:02FA BattleGfxLoadHdma3And5
; WHAT IT DOES: Gives HDMA channels 3 and 5 new tables when that was asked for.
; HOW: $7B95 asks for channel 3, with 1 for its one entry and anything else for the
; other; $7B96 asks for channel 5. The entries are in the list at C2:D368.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the first index. Exit: $7E or 0.
    %at($C102FA, $C102FA)
BattleGfxLoadHdma3And5:
    lda.w hdma3_asked
    beq .L4
    cmp.b #$01
    beq .L1
    ldx.w #$000F
    bra .L2
.L1:
    ldx.w #$0023
.L2:
    stz.w hdma3_asked
    phb
    lda.b #$00
    pha
    plb
    tay
.L3:
    lda.l battle_hdma_setups,x
    sta.w DMAP3,y
    iny
    inx
    cpy.w #$0005
    bne .L3
    lda.b #$7E
    sta.w DASB3
    plb
.L4:
    lda.w hdma5_asked
    beq .L6
    stz.w hdma5_asked
    tdc
    tax
.L5:
    lda.l battle_hdma_setups+50,x
    sta.l DMAP5,x
    inx
    cpx.w #$0005
    bne .L5
    lda.b #$7E
    sta.l DASB5
.L6:
    rts

; @routine C1:0347 BattleGfxLoadHdma7
; WHAT IT DOES: Sets HDMA channel 7 up again and marks it to run.
; HOW: Channel 7 also does the ordinary transfers of the vertical blank, so this comes
; each frame after them.
; WAITS: no.
; Entry: nothing. Exit: the channels that run.
    %at($C10347, $C10347)
BattleGfxLoadHdma7:
    rep #$20
    lda.l battle_hdma_setups+45
    sta.l DMAP7
    lda.l battle_hdma_setups+47
    sta.l A1T7L
    tdc
    sep #$20
    lda.l battle_hdma_setups+49
    sta.l A1B7
    lda.b #$7E
    sta.l DASB7
    lda.w battle_hdma_channels
    ora.b #$80
    sta.w battle_hdma_channels
    rts

; @routine C1:0373 BattleGfxLoadHdma6
; WHAT IT DOES: Gives HDMA channel 6 a new table when that was asked for.
; HOW: $7B97 asks, with 1 for one entry of the list at C2:D368 and anything else for
; the other.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
    %at($C10373, $C10373)
BattleGfxLoadHdma6:
    lda.w hdma6_asked
    beq .L4
    cmp.b #$01
    beq .L1
    ldx.w #$001E
    bra .L2
.L1:
    ldx.w #$0028
.L2:
    stz.w hdma6_asked
    phb
    lda.b #$00
    pha
    plb
    tay
.L3:
    lda.l battle_hdma_setups,x
    sta.w DMAP6,y
    iny
    inx
    cpy.w #$0005
    bne .L3
    lda.b #$7E
    sta.w DASB6
    plb
.L4:
    rts

; @routine C1:03A2 BattleGfxStartHdma
; WHAT IT DOES: Sets up HDMA channels 0 to 6 for the start of a battle and marks them to
; run.
; HOW: Seven entries of five bytes from C2:D368, the registers 16 bytes apart. The three
; scroll layers take tables 3, 4 and 5; the background may then change the second.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C103A2, $C103A2)
BattleGfxStartHdma:
    phb
    lda.b #$00
    pha
    plb
    tdc
    tax
    tay
.L1:
    lda.b #$05
    sta.b display_scratch_1
.L2:
    lda.l battle_hdma_setups,x
    sta.w DMAP0,y
    inx
    iny
    dec.b display_scratch_1
    bne .L2
    lda.b #$7E
    sta.w A1T0L,y
    tya
    clc
    adc.b #$0B
    tay
    cpx.w #$0023
    bne .L1
    plb
    lda.b #$03
    sta.w scroll_table_choice
    lda.b #$04
    sta.w scroll_table_choice+1
    lda.b #$05
    sta.w scroll_table_choice+2
    jsr.w BattleGfxPickScrollTables
    lda.b #$7F
    sta.w battle_hdma_channels

; @routine C1:03E2 BattleGfxPickBackgroundScroll
; WHAT IT DOES: Picks the second layer's scroll table for the three backgrounds that
; need their own.
; HOW: Backgrounds $0F and $2C take table $0A, $2E takes $0B; the others change nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C103E2, $C103E2)
BattleGfxPickBackgroundScroll:
    lda.w battle_background_shown
    cmp.b #$0F
    beq .L1
    cmp.b #$2C
    beq .L1
    cmp.b #$2E
    bne .L3
    lda.b #$0B
    bra .L2
.L1:
    lda.b #$0A
.L2:
    sta.w scroll_table_choice+1
.L3:
    rts

; @routine C1:03FB BattleGfxPickScrollTables
; WHAT IT DOES: Points HDMA channels 0, 1 and 2, the three layers' scrolling, at new
; tables where one was picked, and switches the HDMA on for the frame.
; HOW: $800C, $800D and $800E hold a table's number; bit 7, set here, says that it is
; already in the channel. The third's number has $7B8A added. The addresses are the
; words at C2:D150.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the indexes. Exit: nothing.
    %at($C103FB, $C103FB)
BattleGfxPickScrollTables:
    lda.w scroll_table_choice
    bmi .L1
    ora.b #$80
    sta.w scroll_table_choice
    and.b #$7F
    asl a
    tax
    lda.l scroll_table_addresses,x
    sta.l A1T0L
    lda.l scroll_table_addresses+1,x
    sta.l A1T0H
.L1:
    lda.w scroll_table_choice+1
    bmi .L2
    ora.b #$80
    sta.w scroll_table_choice+1
    and.b #$7F
    asl a
    tax
    lda.l scroll_table_addresses,x
    sta.l A1T1L
    lda.l scroll_table_addresses+1,x
    sta.l A1T1H
.L2:
    lda.w scroll_table_choice+2
    bmi .L3
    ora.b #$80
    sta.w scroll_table_choice+2
    clc
    adc.w layer3_scroll_table_add
    and.b #$7F
    asl a
    tax
    lda.l scroll_table_addresses,x
    sta.l A1T2L
    lda.l scroll_table_addresses+1,x
    sta.l A1T2H
.L3:
    lda.w battle_hdma_channels
    sta.l HDMAEN
    rts
