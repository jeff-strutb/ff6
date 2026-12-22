; Putting the battle's menu windows together in work RAM from the texts already drawn.

; @routine C1:468C BattleGfxClearPartyMap
; WHAT IT DOES: Clears the map the party's window is drawn in.
; HOW: Tile $1EE.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1468C, $C14647)
BattleGfxClearPartyMap:
    ldy.w #$01EE

; @routine C1:468F BattleGfxFillPartyMap
; WHAT IT DOES: Fills the map the party's window is drawn in with one tile.
; HOW: $280 bytes from $5855.
; WAITS: no.
; Entry: the map word; $0000 is zero. Exit: nothing.
    %at($C1468F, $C1464A)
BattleGfxFillPartyMap:
    rep #$20
    ldx.b zero_word
    tya
.L1:
    sta.w party_window_map,x
    inx
    inx
    cpx.w #$0280
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:46D7 BattleGfxCopyTextBlock
; WHAT IT DOES: Copies a block of drawn text into a window's map.
; HOW: Line by line; the text's lines follow each other, the map's are 32 tiles apart.
; WAITS: no.
; Entry: $0010 from, $0012 to, $0014 bytes to a line, $0016 lines; $0000 is zero.
; Exit: 0; $0010 and $0012 have moved past the block.
    %at($C146D7, $C14692)
BattleGfxCopyTextBlock:
    sep #$10
    rep #$20
    ldx.b display_scratch_4
.L1:
    ldy.b zero_word
.L2:
    lda.b (display_scratch_1),y
    sta.b (display_scratch_2),y
    iny
    iny
    cpy.b display_scratch_3
    bne .L2
    lda.b display_scratch_1
    clc
    adc.b display_scratch_3
    sta.b display_scratch_1
    lda.b display_scratch_2
    clc
    adc.w #$0040
    sta.b display_scratch_2
    dex
    bne .L1
    tdc
    rep #$10
    sep #$20
    rts

; @routine C1:4701 BattleGfxPlaceTextBlock
; WHAT IT DOES: Puts one of the listed blocks of drawn text into its window.
; HOW: Four words from C2:DF9E, from, to, width and height, go to $0010 for the copying.
; WAITS: no.
; Entry: the block's number; the high byte of A is 0; $0000 is zero.
; Exit: the block's number again.
    %at($C14701, $C146BC)
BattleGfxPlaceTextBlock:
    pha
    asl a
    asl a
    asl a
    tax
    ldy.b zero_word
.L1:
    lda.l text_blocks,x
    sta.w display_scratch_1,y
    inx
    iny
    cpy.w #$0008
    bne .L1
    jsr.w BattleGfxCopyTextBlock
    pla
    rts

; @routine C1:471B BattleGfxSendPartyMap
; WHAT IT DOES: Gives the map at $5855 as the next to go to video memory.
; HOW: Runs into the general routine.
; WAITS: until the map before it has been sent.
; Entry: which of four places in video memory. Exit: 0.
    %at($C1471B, $C146D6)
BattleGfxSendPartyMap:
    ldy.w #$5855

; @routine C1:471E BattleGfxSendWindowMap
; WHAT IT DOES: Gives a drawn map as the next to go to video memory.
; HOW: Notes length, target and source. The caller raises $7BBB, and the interrupt then
; sends it a row at a time.
; WAITS: until the map before it has been sent.
; Entry: A the entry of the list at C1:4746, Y where in work RAM the map is. Exit: 0.
    %at($C1471E, $C146D9)
BattleGfxSendWindowMap:
    phy
    pha
.L1:
    lda.w window_send_asked
    beq .L2
    jsr.w BattleGfxWaitFrame
    bra .L1
.L2:
    pla
    asl a
    asl a
    tax
    rep #$20
    lda.l window_map_transfers,x
    sta.w window_send_bytes
    lda.l window_map_transfers+2,x
    sta.w window_send_vram
    ply
    sty.w window_send_from
    tdc
    sep #$20
    rts

; @routine C1:4756 BattleGfxLayoutPartyMap
; WHAT IT DOES: Puts the battle's main window together: enemies, names, hit points and
; gauges.
; HOW: The first four blocks, then the map is made ready to go to $7800.
; WAITS: until the map before it has been sent.
; Entry: nothing. Exit: 0.
    %at($C14756, $C14711)
BattleGfxLayoutPartyMap:
    tdc
    jsr.w BattleGfxPlaceTextBlock
    inc a
    jsr.w BattleGfxPlaceTextBlock
    inc a
    jsr.w BattleGfxPlaceTextBlock
    inc a
    jsr.w BattleGfxPlaceTextBlock
    tdc
    jmp.w BattleGfxSendPartyMap

; @routine C1:477D BattleGfxMarkActingName
; WHAT IT DOES: Turns all four names white and gives one another color.
; HOW: Attributes $21 for every line, then those given for the one.
; WAITS: no.
; Entry: A the attributes, X the line. Exit: the attributes.
    %at($C1477D, $C14738)
BattleGfxMarkActingName:
    pha
    phx
    tdc
    tax
.L1:
    lda.b #$21
    jsr.w BattleGfxColorName
    inx
    cpx.w #$0004
    bne .L1
    plx
    pla

; @routine C1:478E BattleGfxColorName
; WHAT IT DOES: Gives the drawn name on one line other attributes.
; HOW: Writes the high byte of the name's 14 cells, both rows; the table at C1:476A says
; where each name starts.
; WAITS: no.
; Entry: A the attributes, its high byte 0; X the line. Exit: nothing.
    %at($C1478E, $C14749)
BattleGfxColorName:
    phx
    pha
    txa
    and.b #$03
    tax
    lda.l name_offsets,x
    tax
    lda.b #$0E
    sta.b display_scratch_2
    pla
.L1:
    sta.w drawn_party_names+1,x
    inx
    inx
    dec.b display_scratch_2
    bne .L1
    plx
    rts

; @routine C1:47A9 BattleGfxDrawCommandWindow
; WHAT IT DOES: Draws the command window of the member whose turn it is.
; HOW: There are three. The usual one has the names beside it with the member's in yellow
; and lists his four commands from $202E. With the short command setting ($2F2E) they are
; laid out as a cross and the names stay as they are. A member asked for with the other
; kind of menu ($62CC) gets the commands at $205E. The map then goes to $7900.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is passed on. Exit: 0.
    %at($C147A9, $C14764)
BattleGfxDrawCommandWindow:
    ldx.w menu_member
    lda.w menu_kind,x
    bne .L2
    lda.w command_menu_short
    beq .L4
    lda.b #$1F
    jsr.w BattleGfxLoadText
    ldx.w menu_member
    lda.l member_commands_at,x
    tax
    tdc
    tay
.L1:
    lda.w member_commands,x
    sta.w fixed_text_codes+5,y
    lda.w member_commands+1,x
    jsr.w BattleGfxGrayBit
    ora.w fixed_text_codes+3,y
    sta.w fixed_text_codes+3,y
    inx
    inx
    inx
    tya
    clc
    adc.b #$09
    tay
    cmp.b #$24
    bne .L1
    jsr.w BattleGfxDrawWindowText
    lda.b #$01
    jmp.w BattleGfxSendPartyMap
.L2:
    jsr.w BattleGfxFindActingLine
    lda.b #$29
    jsr.w BattleGfxMarkActingName
    lda.b #$01
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$20
    jsr.w BattleGfxLoadText
    ldx.w menu_member
    lda.l member_commands_at,x
    tax
    tdc
    tay
.L3:
    lda.w control_commands,x
if !JP == 0
    sta.w fixed_text_codes+4,y
else
    sta.w fixed_text_codes+5,y
endif
    lda.w control_commands+1,x
    jsr.w BattleGfxGrayBit
if !JP == 0
    ora.w fixed_text_codes+2,y
else
    ora.w fixed_text_codes+3,y
endif
if !JP == 0
    sta.w fixed_text_codes+2,y
else
    sta.w fixed_text_codes+3,y
endif
    inx
    inx
    inx
    tya
    clc
if !JP == 0
    adc.b #$08
else
    adc.b #$09
endif
    tay
if !JP == 0
    cmp.b #$20
else
    cmp.b #$24
endif
    bne .L3
    jsr.w BattleGfxDrawWindowText
    lda.b #$01
    jmp.w BattleGfxSendPartyMap
.L4:
    jsr.w BattleGfxFindActingLine
    lda.b #$29
    jsr.w BattleGfxMarkActingName
    lda.b #$01
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$04
    jsr.w BattleGfxLoadText
    ldx.w menu_member
    lda.l member_commands_at,x
    tax
    tdc
    tay
.L5:
    lda.w member_commands,x
    sta.w fixed_text_codes+5,y
    lda.w member_commands+1,x
    jsr.w BattleGfxGrayBit
    ora.w fixed_text_codes+3,y
    sta.w fixed_text_codes+3,y
    inx
    inx
    inx
    tya
    clc
    adc.b #$08
    tay
    cmp.b #$20
    bne .L5
    jsr.w BattleGfxDrawWindowText
    lda.b #$01
    jmp.w BattleGfxSendPartyMap

; @routine C1:486F BattleGfxLayoutTechWindow
; WHAT IT DOES: Puts the SwdTech window together, with the figures of the techniques that
; are known in white and the rest in gray.
; HOW: Colors the eight drawn figures from the run of attributes at C2:A860, begun the
; sooner the fewer are known ($2020 is that number less one), and places hit points,
; gauges and scale. The map goes to $7A00.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is 0. Exit: 0.
    %at($C1486F, $C1482A)
BattleGfxLayoutTechWindow:
    ldx.w menu_member
    lda.b #$07
    sec
    sbc.w swordtechs_beyond_first
    tax
    tdc
    tay
.L1:
    lda.l tech_figure_colors,x
    sta.w swordtech_bar_upper+1,y
    inx
    iny
    iny
    cpy.w #$0010
    bne .L1
    lda.b #$0C
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$0D
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$0E
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$02
    ldy.w #ver($8D53,$8D23)
    jmp.w BattleGfxSendWindowMap

; @routine C1:48A1 BattleGfxLayoutDefendWindow
; WHAT IT DOES: Puts the small window with the word Def. together.
; HOW: Block 8 and on by the cursor's row, or block $10 with the short command setting.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is passed on. Exit: nothing.
    %at($C148A1, $C1485C)
BattleGfxLayoutDefendWindow:
    lda.b #$0C
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$0D
    jsr.w BattleGfxPlaceTextBlock
    lda.w command_menu_short
    beq .L1
    lda.b #$10
    bra .L2
.L1:
    ldx.w menu_member
    lda.w command_cursor,x
    clc
    adc.b #$08
.L2:
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$02
    ldy.w #ver($8D53,$8D23)
    jmp.w BattleGfxSendWindowMap

; @routine C1:48C8 BattleGfxLayoutRowWindow
; WHAT IT DOES: Puts the small window with the word Row together.
; HOW: Block 4 and on by the cursor's row, or block $0F with the short command setting.
; WAITS: until the map before it has been sent.
; Entry: the high byte of A is passed on. Exit: 0.
    %at($C148C8, $C14883)
BattleGfxLayoutRowWindow:
    lda.b #$0C
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$0D
    jsr.w BattleGfxPlaceTextBlock
    lda.w command_menu_short
    beq .L1
    lda.b #$0F
    bra .L2
.L1:
    ldx.w menu_member
    lda.w command_cursor,x
    clc
    adc.b #$04
.L2:
    jsr.w BattleGfxPlaceTextBlock
    lda.b #$02
    ldy.w #ver($8D53,$8D23)
    jmp.w BattleGfxSendWindowMap

; @routine C1:48EF BattleGfxResetSideMap
; WHAT IT DOES: Makes the side windows' map like the main window's again.
; HOW: Copies 512 bytes from $5855.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C148EF, $C148AA)
BattleGfxResetSideMap:
    phb
    rep #$20
    ldx.w #$5855
    ldy.w #ver($8D53,$8D23)
    lda.w #$01FF
    mvn $7E,$7E
    tdc
    sep #$20
    plb
    rts

; @routine C1:4EBF BattleGfxSetMenuColorMath
; WHAT IT DOES: Sets on which layers color arithmetic works in the 72 lines from $8BF1, in
; the menu's part of the screen.
; HOW: Every fourth byte of the table that HDMA carries to the registers from TMW on; the
; third of each four is CGADSUB. The callers give $83, first and second layer, or $82, the
; second alone; both subtract.
; WAITS: no.
; Entry: the byte; $0000 is zero. Exit: nothing; A is kept.
    %at($C14EBF, $C14EA6)
BattleGfxSetMenuColorMath:
    ldx.b zero_word
.L1:
    sta.w battle_line_arithmetic+606,x
    sta.w battle_line_arithmetic+678,x
    sta.w battle_line_arithmetic+750,x
    sta.w battle_line_arithmetic+822,x
    inx
    inx
    inx
    inx
    cpx.w #$0048
    bne .L1
    rts
