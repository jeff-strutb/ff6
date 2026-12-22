; The number that counts down over a condemned party member's head.

; @routine C2:BF53 BattleGfxShowCountdown
; WHAT IT DOES: Every fourth frame brings the countdown over one party member's head up to
; date, one member after the other.
; HOW: Bits 2 and 3 of the counter at $E9DB pick the member. $202A has his count, one more
; than the number shown; with 0 his two tiles are blanked, for both ways he can face.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: 0 when a member was seen to, else the
; counter's two low bits.
    %at($C2BF53, $C2BEF5)
BattleGfxShowCountdown:
    lda.w countdown_turn
    and.b #$03
    bne .L3
    lda.w countdown_turn
    lsr a
    lsr a
    and.b #$03
    tax
    lda.w member_countdown,x
    beq .L1
    jsr.w BattleGfxDrawCountdown
    bra .L3
.L1:
    txa
    asl a
    tax
    rep #$20
    lda.l countdown_places,x
    tax
    tdc
    ldy.w #$0020
.L2:
    sta.l picture_ram,x
    sta.l picture_ram+256,x
    inx
    inx
    dey
    bne .L2
    tdc
    sep #$20
.L3:
    inc.w countdown_turn
    rtl

; @routine C2:BF8E BattleGfxDrawCountdown
; WHAT IT DOES: Puts a member's count over his head as two digits, ready for both ways he
; can face.
; HOW: Tens by taking off ten again and again. For the usual way tens and units go to the
; place from C2:BF43; for the other way the mirrored digits go to the place from C2:BF4B
; in the turned order, as the whole picture is mirrored later.
; WAITS: no.
; Entry: the high byte of a, always 0; x, the member. Exit: 0.
    %at($C2BF8E, $C2BF30)
BattleGfxDrawCountdown:
    ldy.w #$0000
    lda.w member_countdown,x
    dec a
.L1:
    sec
    sbc.b #$0A
    bcc .L2
    iny
    bra .L1
.L2:
    clc
    adc.b #$0A
    sta.b display_scratch_1
    sty.b display_scratch_2
    phb
    lda.b #$7F
    pha
    plb
    txa
    asl a
    tax
    rep #$20
    phx
    lda.l countdown_places,x
    tax
    lda.b display_scratch_2
    jsr.w BattleGfxCopyDigit
    lda.b display_scratch_1
    jsr.w BattleGfxCopyDigit
    plx
    lda.l countdown_places_mirrored,x
    tax
    lda.b display_scratch_1
    jsr.w BattleGfxCopyMirroredDigit
    lda.b display_scratch_2
    jsr.w BattleGfxCopyMirroredDigit
    tdc
    sep #$20
    plb
    rts

; @routine C2:BFD3 BattleGfxCopyMirroredDigit
; WHAT IT DOES: Copies the mirrored picture of a digit into a figure.
; HOW: The digit's place comes from the table at C2:C013.
; WAITS: no.
; Entry: a, the digit; x, where to, in bank $7F. Exit: the place after it.
    %at($C2BFD3, $C2BF75)
BattleGfxCopyMirroredDigit:
    phx
    and.w #$00FF
    asl a
    tax
    lda.l digit_tile_places_mirrored,x
    bra BattleGfxCopyDigitTile

; @routine C2:BFDF BattleGfxCopyDigit
; WHAT IT DOES: Copies the picture of a digit into a figure.
; HOW: The digit's place comes from the table at C2:BFFF.
; WAITS: no.
; Entry: a, the digit; x, where to, in bank $7F. Exit: the place after it.
    %at($C2BFDF, $C2BF81)
BattleGfxCopyDigit:
    phx
    and.w #$00FF
    asl a
    tax
    lda.l digit_tile_places,x

; @routine C2:BFE9 BattleGfxCopyDigitTile
; WHAT IT DOES: Copies one tile of 16 colours inside bank $7F.
; HOW: 16 words, counted down at $14.
; WAITS: no.
; Entry: a, where from; s1, where to. Exit: the place after the copy.
    %at($C2BFE9, $C2BF8B)
BattleGfxCopyDigitTile:
    tay
    plx
    lda.w #$0010
    sta.b display_scratch_3
.L1:
    lda.w picture_ram,y
    sta.w picture_ram,x
    inx
    inx
    iny
    iny
    dec.b display_scratch_3
    bne .L1
    rts
