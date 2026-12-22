; The picture hardware and the battle display's own memory at the start of a battle.

; @routine C2:D3D5 BattleGfxStartDisplay
; WHAT IT DOES: Puts the picture hardware and the memory of the battle display in order
; before a battle: screen dark, no interrupt, no transfer, everything else empty.
; HOW: Direct page and data bank 0 are set first. The jump at $1500 is made to go to the
; battle's frame interrupt at C1:0BA7, the one at $1504 to an interrupt that only returns.
; Then $00 to $9B, the display's variables from $6178 to $8D12 and the 512 bytes of the
; colours are zeroed.
; WAITS: no.
; Entry: nothing. Exit: nothing; the data bank is $7E.
    %at($C2D3D5, $C2D377)
BattleGfxStartDisplay:
    lda.b #$00
    pha
    plb
    sta.w NMITIMEN
    ldx.w #$0000
    phx
    pld
    lda.b #$80
    sta.w INIDISP
    lda.b #$61
    sta.w OBSEL
    lda.b #$80
    sta.w VMAIN
    lda.b #$00
    tax
    sta.w BG4HOFS
    sta.w BG4HOFS
    sta.w BG4VOFS
    sta.w BG4VOFS
    sta.w TMW
    sta.w TSW
    sta.w MDMAEN
    sta.w HDMAEN
    sta.w CGADSUB
    sta.w SETINI
    sta.w CGWSEL
    sta.w WH2
    sta.w WH3
    lda.b #$C1
    sta.w vblank_jump+3
    lda.b #$C1
    sta.w timer_jump+3
    ldx.w #ver($0BA7,$0B8A)
    stx.w vblank_jump+1
    ldx.w #ver($0D4A,$0D2D)
    stx.w timer_jump+1
    lda.b #$5C
    sta.w vblank_jump
    sta.w timer_jump
    lda.b #$01
    sta.l MEMSEL
    lda.b #$33
    sta.w W12SEL
    sta.w W34SEL
    sta.w WOBJSEL
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
.L1:
    stz.w zero_word,x
    inx
    cpx.w #$009C
    bne .L1
    ldx.w #ver($6178,$6148)
.L2:
    stz.w zero_word,x
    inx
    cpx.w #ver($8D13,$8CE3)
    bne .L2
    tdc
    tax
.L3:
    sta.w battle_colours,x
    inx
    cpx.w #$0200
    bne .L3
    rtl
