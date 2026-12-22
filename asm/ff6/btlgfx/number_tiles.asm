; The numbers for damage and healing that come up over battlers.

; @routine C1:A484 BattleGfxClearNumberTiles
; WHAT IT DOES: Empties the place where the numbers shown together are built.
; HOW: 5 KB from $7F:E400 on. It also means to clear the numbers' states, but the data
; bank is still $7F, so the zeros go to $7F:7B3F and the three tables after it, and the
; real ones in bank $7E stay as they were.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A484, $C1A435)
BattleGfxClearNumberTiles:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tdc
    tax
.L1:
    sta.w layer3_frame_maps,x
    inx
    inx
    cpx.w #$1400
    bne .L1
    tdc
    tax
if !JP == 0
.L2:
    stz.w picture_ram+31551,x
else
.L2:
    stz.w picture_ram+31503,x
endif
if !JP == 0
    stz.w picture_ram+31561,x
else
    stz.w picture_ram+31513,x
endif
if !JP == 0
    stz.w picture_ram+31571,x
else
    stz.w picture_ram+31523,x
endif
if !JP == 0
    stz.w picture_ram+31581,x
else
    stz.w picture_ram+31533,x
endif
    inx
    inx
    cpx.w #$000A
    bne .L2
    sep #$20
    plb
    rts

; @routine C1:A4B0 BattleGfxShowSingleNumber
; WHAT IT DOES: Shows one number over one battler, from the scene command's own data.
; HOW: Four numbers can be on the screen at once, used in turn ($632E). If the battler
; still has one, 8 frames go by first. The tiles of the four digits, or of the word for a
; miss, are put together at $60B3 with nothing in front of the first digit, and are sent
; by the vertical blank. Before that four empty tiles go to the address from C1:A5C8, the
; row below in the sprites' tile sheet; the number itself goes to the one from C1:A5D0. If
; byte 3 of the command is $FF the old number is taken away and no new one comes.
; WAITS: yes, three frames, and 8 more when the battler has a number already.
; Entry: the high byte of `kept` is 0; byte 1 of the command is the battler, bytes 2 and 3
; the number. Exit: nothing.
    %at($C1A4B0, $C1A461)
BattleGfxShowSingleNumber:
    lda.w single_number_next
    and.b #$03
    sta.w single_number_next
    tax
    stz.w single_number_shown,x
    stz.w single_number_step,x
    jsr.w BattleGfxFrameStep
    tdc
    tax
    tay
    iny
.L1:
    lda.w single_number_shown,x
    beq .L2
    lda.b (display_command_pointer),y
    cmp.w single_number_target,x
    bne .L2
    lda.b #$08
    jsr.w BattleGfxWaitFrames
    bra .L3
.L2:
    inx
    cpx.w #$0004
    bne .L1
.L3:
    tdc
    tax
.L4:
    stz.w single_number_tiles,x
    inx
    cpx.w #$0080
    bne .L4
    lda.w single_number_next
    asl a
    tax
    lda.l number_blank_vram,x
    sta.w tile_strip_vram
    lda.l number_blank_vram+1,x
    sta.w tile_strip_vram+1
    inc.w tile_strip_asked
    jsr.w BattleGfxFrameStep
    ldy.w #$0003
    lda.b (display_command_pointer),y
    cmp.b #$FF
    bne .L5
    rts
.L5:
    sta.b display_scratch_8
    and.b #$40
    beq .L7
    rep #$20
    tdc
    tax
.L6:
    lda.l miss_tiles,x
    sta.w single_number_tiles+32,x
    inx
    inx
    cpx.w #$0040
    bne .L6
    tdc
    sep #$20
    lda.b #$08
    sta.b display_scratch_3
    bra .L12
.L7:
    dey
    rep #$20
    lda.b (display_command_pointer),y
    and.w #$3FFF
    tax
    tdc
    sep #$20
    stz.b number_zero_tile
    jsr.w BattleGfxNumberDigits
    rep #$20
    ldy.w #ver($60B3,$6083)
    lda.w #$0010
    sta.b display_scratch_3
    lda.b number_digit_tiles
    and.w #$00FF
    bne .L8
    lda.w #$000C
    sta.b display_scratch_3
    lda.b number_digit_tiles+1
    and.w #$00FF
    bne .L9
    lda.w #$0008
    sta.b display_scratch_3
    lda.b number_digit_tiles+2
    and.w #$00FF
    bne .L10
    lda.w #$0004
    sta.b display_scratch_3
    bra .L11
.L8:
    lda.b number_digit_tiles
    jsr.w BattleGfxCopyDigitLow
.L9:
    lda.b number_digit_tiles+1
    jsr.w BattleGfxCopyDigitLow
.L10:
    lda.b number_digit_tiles+2
    jsr.w BattleGfxCopyDigitLow
.L11:
    lda.b number_digit_tiles+3
    jsr.w BattleGfxCopyDigitLow
    tdc
    sep #$20
.L12:
    lda.w single_number_next
    and.b #$03
    sta.w single_number_next
    tax
    ldy.w #$0001
    lda.b (display_command_pointer),y
    sta.w single_number_target,x
    lda.b display_scratch_3
    sta.w single_number_width,x
    stz.w single_number_unused,x
    stz.w single_number_step,x
    lda.b display_scratch_8
    and.b #$80
    ora.b #$01
    sta.w single_number_shown,x
    lda.w single_number_next
    asl a
    tax
    lda.l number_send_vram,x
    sta.w tile_strip_vram
    lda.l number_send_vram+1,x
    sta.w tile_strip_vram+1
    inc.w tile_strip_asked
    jsr.w BattleGfxFrameStep
    inc.w single_number_next
    rts

; @routine C1:A5D8 BattleGfxCopyDigitLow
; WHAT IT DOES: Copies a digit's tile to where a single number is put together.
; HOW: 32 bytes from the place in bank $7F that C1:A732 gives for the digit.
; WAITS: no.
; Entry: the digit, where in bank $7E it goes. Exit: the place after it.
    %at($C1A5D8, $C1A589)
BattleGfxCopyDigitLow:
    and.w #$00FF
    asl a
    tax
    lda.l digit_tiles,x
    tax
    lda.w #$0010
    sta.b display_scratch_2
.L1:
    lda.l picture_ram,x
    sta.w zero_word,y
    inx
    inx
    iny
    iny
    dec.b display_scratch_2
    bne .L1
    rts

; @routine C1:A5F7 BattleGfxShowNumbers
; WHAT IT DOES: Shows the numbers of all battlers who were hit together.
; HOW: Takes the next row ($7B3D) of the lists at $2BCE: ten words, party first, $FF in
; the high byte for none. Each number's tiles are built at $7F:E400, at the places
; C1:A746 gives, 128 bytes each, and all are sent to word address $2600 at once. A number
; is switched on ($7B3F) only if its battler can be seen; $7B53 is half its width in
; dots and $7B5D its age. The width of a miss stays 0.
; WAITS: yes, frame by frame while the tiles go to video memory.
; Entry: nothing. Exit: 0 in the high byte.
    %at($C1A5F7, $C1A5A8)
BattleGfxShowNumbers:
    jsr.w BattleGfxClearNumberTiles
    stz.w numbers_ready
    lda.w number_row
    inc.w number_row
    xba
    lda.b #$14
    jsr.w BattleGfxStartMultiply
    lda.l RDMPYL
    tay
    lda.b #$0A
    sta.b display_scratch_1
    stz.b display_scratch_4
    stz.b display_scratch_9
.L1:
    stz.b display_scratch_3
    lda.w number_sets+1,y
    sta.b display_scratch_8
    cmp.b #$FF
    bne .L2
    jmp.w .L12
.L2:
    and.b #$40
    beq .L4
    phb
    lda.b #$7F
    pha
    plb
    phy
    lda.b display_scratch_9
    asl a
    tax
    rep #$20
    lda.l number_places,x
    tax
    tdc
    tay
.L3:
    lda.w miss_tiles,y
    sta.w picture_ram+32,x
    inx
    inx
    iny
    iny
    cpy.w #$0040
    bne .L3
    tdc
    sep #$20
    ply
    plb
    jmp.w .L9
.L4:
    rep #$20
    lda.w number_sets,y
    and.w #$3FFF
    tax
    tdc
    sep #$20
    stz.b number_zero_tile
    jsr.w BattleGfxNumberDigits
    phb
    lda.b #$7F
    pha
    plb
    phy
    lda.b display_scratch_9
    asl a
    tax
    rep #$20
    lda.l number_places,x
    tax
    tdc
    tay
    lda.w #$0010
    sta.b display_scratch_3
    lda.b number_digit_tiles
    and.w #$00FF
    bne .L5
    lda.w #$000C
    sta.b display_scratch_3
    lda.b number_digit_tiles+1
    and.w #$00FF
    bne .L6
    lda.w #$0008
    sta.b display_scratch_3
    lda.b number_digit_tiles+2
    and.w #$00FF
    bne .L7
    lda.w #$0004
    sta.b display_scratch_3
    bra .L8
.L5:
    lda.b number_digit_tiles
    jsr.w BattleGfxCopyDigitHigh
.L6:
    lda.b number_digit_tiles+1
    jsr.w BattleGfxCopyDigitHigh
.L7:
    lda.b number_digit_tiles+2
    jsr.w BattleGfxCopyDigitHigh
.L8:
    lda.b number_digit_tiles+3
    jsr.w BattleGfxCopyDigitHigh
    tdc
    sep #$20
    ply
    plb
.L9:
    lda.b display_scratch_9
    tax
    cpx.w #$0004
    bcc .L10
    lda.l battler_enemy_bits,x
    and.w enemies_in_battle
    and.w enemies_shown
    beq .L12
    bra .L11
.L10:
    lda.l number_bits,x
    and.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    beq .L12
.L11:
    lda.b display_scratch_8
    and.b #$80
    ora.b #$01
    sta.w number_shown,x
.L12:
    lda.b display_scratch_9
    tax
    lda.b display_scratch_3
    sta.w number_half_width,x
    stz.w number_age,x
    inc.b display_scratch_9
    iny
    iny
    dec.b display_scratch_1
    beq .L13
    jmp.w .L1
.L13:
    ldx.w #$0C00
    stx.b display_scratch_1
    ldx.w #$E400
    ldy.w #$2600
    lda.b #$7F
    jsr.w BattleGfxSendInPieces
    inc.w numbers_ready
    rts

; @routine C1:A712 BattleGfxCopyDigitHigh
; WHAT IT DOES: Copies a digit's tile to where the numbers shown together are built.
; HOW: 32 bytes from the place in bank $7F that C1:A732 gives for the digit.
; WAITS: no.
; Entry: the digit, where in bank $7F it goes. Exit: the place after it.
    %at($C1A712, $C1A6C3)
BattleGfxCopyDigitHigh:
    phx
    and.w #$00FF
    asl a
    tax
    lda.l digit_tiles,x
    tay
    plx
    lda.w #$0010
    sta.b display_scratch_2
.L1:
    lda.w picture_ram,y
    sta.w picture_ram,x
    inx
    inx
    iny
    iny
    dec.b display_scratch_2
    bne .L1
    rts
