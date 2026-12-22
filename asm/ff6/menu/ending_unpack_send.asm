; The ending's pictures: unpacked into work RAM and sent to video memory while the screen is off.

; @routine C3:DD61 EndingUnpack
; WHAT IT DOES: Unpacks one of the ending's packed blocks to $7E:C000.
; HOW: Hands the unpacker its two 24-bit pointers at $F3 and $F6.
; WAITS: no.
; Entry: A is the block's bank, Y its address. Exit: nothing.
    %at($C3DD61, $C3ECB1)
EndingUnpack:
    sty.b menu_scratch_word_2
    sta.b menu_scratch_word_3
    ldy.w #$C000
    sty.b menu_scratch_word_3+1
    lda.b #$7E
    sta.b menu_digits+1
    jsl BattleGfxUnpack
    rts

; @routine C3:DD73 EndingClearVideo
; WHAT IT DOES: Fills all 64 KB of video memory with zeros.
; HOW: 32,768 words through the port, from address 0.
; WAITS: no; the screen must be off.
; Entry: nothing. Exit: nothing.
    %at($C3DD73, $C3ECC3)
EndingClearVideo:
    rep #$20
    tdc
    sta.w VMADDL
    tay
.L1:
    sta.w VMDATAL
    iny
    cpy.w #$8000
    bne .L1
    sep #$20
    rts

; @routine C3:DD86 EndingSendTilesWidened
; WHAT IT DOES: Sends tiles of 2 bits a dot to video memory as tiles of 4 bits a dot.
; HOW: Each tile's 16 bytes are followed by 16 zero bytes for the upper two bits.
; WAITS: no; the screen must be off.
; Entry: Y is the address in video memory; the tiles' pointer is at $E7, their size in bytes at $EB. Exit:
; nothing.
    %at($C3DD86, $C3ECD6)
EndingSendTilesWidened:
    sty.w VMADDL
    tdc
    tay
    rep #$20
.L1:
    ldx.w #$0008
.L2:
    lda.b [menu_scratch_address_1],y
    sta.w VMDATAL
    iny
    iny
    dex
    bne .L2
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    cpy.b menu_scratch_address_2
    bne .L1
    sep #$20
    rts

; @routine C3:DDB9 EndingSendWords
; WHAT IT DOES: Sends a block to video memory with a number added to each word.
; HOW: The number at $ED is 0 for tiles; for a map it moves tile numbers and palettes.
; WAITS: no; the screen must be off.
; Entry: Y is the address in video memory; the block's pointer is at $E7, its size in bytes at $EB. Exit:
; nothing.
    %at($C3DDB9, $C3ED09)
EndingSendWords:
    rep #$20
    tya
    sta.w VMADDL
    tdc
    tay
.L1:
    lda.b [menu_scratch_address_1],y
    clc
    adc.b menu_scratch_bank_2
    sta.w VMDATAL
    iny
    iny
    cpy.b menu_scratch_address_2
    bne .L1
    sep #$20
    rts
