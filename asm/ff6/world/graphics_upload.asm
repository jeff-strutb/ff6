; Sending the world map's graphics and colours to video memory while the screen is off.

; @routine EE:AD42 WorldLoadColours
; WHAT IT DOES: Sends a full set of 256 colours to the screen and takes a copy of it
; at $7E:E000, where the vertical blank looks for colours.
; HOW: One DMA into colour memory, and one back out of it.
; WAITS: no.
; Entry: $6A the colours (24 bits). Exit: nothing.
    %at($EEAD42, $EEAD39)
WorldLoadColours:
    stz.w CGADD
    ldx.w #$2200
    stx.w DMAP0
    ldx.b world_scratch_long_1
    stx.w A1T0L
    lda.b world_scratch_long_1+2
    sta.w A1B0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w CGADD
    ldx.w #$3B80
    stx.w DMAP0
    ldx.w #$E000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine EE:AD80 WorldSendLayerGraphics
; WHAT IT DOES: Sends 8 KB of unpacked graphics to VRAM $5000, the tiles of the first
; two layers when the screen is not in mode 7.
; HOW: One DMA from $7E:2000.
; WAITS: no.
; Entry: the graphics at $7E:2000. Exit: nothing.
    %at($EEAD80, $EEAD77)
WorldSendLayerGraphics:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$2000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine EE:ADA8 WorldSendLayerMaps
; WHAT IT DOES: Sends 4 KB of unpacked data to VRAM $4400, where the second layer's
; tile map starts.
; HOW: One DMA from $7E:2000.
; WAITS: no.
; Entry: the data at $7E:2000. Exit: nothing.
    %at($EEADA8, $EEAD9F)
WorldSendLayerMaps:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4400
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$1000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine EE:ADD0 WorldSendSpriteGraphics
; WHAT IT DOES: Sends 16 KB of unpacked graphics to VRAM $6000, the last quarter.
; HOW: One DMA from $7E:2000.
; WAITS: no.
; Entry: the graphics at $7E:2000. Exit: nothing.
    %at($EEADD0, $EEADC7)
WorldSendSpriteGraphics:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$6000
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$4000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine EE:ADF8 WorldMakeSolidTiles
; WHAT IT DOES: Fills the mode 7 tiles so that tile n is a solid square of colour n. The
; map then works as a picture with one byte to a dot.
; HOW: 256 DMAs of 64 bytes, each from the one byte at $58 that holds the number,
; into the high bytes of VRAM from address 0.
; WAITS: no.
; Entry: nothing. Exit: nothing; $58 is $FF.
    %at($EEADF8, $EEADEF)
WorldMakeSolidTiles:
    lda.b #$80
    sta.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    ldy.w #$0000
.L1:
    sty.b world_scratch_1
    ldx.w #$1908
    stx.w DMAP0
    ldx.w #$0058
    stx.w A1T0L
    stz.w A1B0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    iny
    cpy.w #$0100
    bne .L1
    rts

; @routine EE:AE29 WorldCopyThroughVram
; WHAT IT DOES: Copies $2B8 bytes from ROM to $7F:0800 by way of VRAM.
; HOW: One DMA into the high bytes of VRAM from address 0, and one back out of
; them after a first read that only fills the port's buffer.
; WAITS: no.
; Entry: $6A the data (24 bits), the screen off. Exit: nothing.
    %at($EEAE29, $EEAE20)
WorldCopyThroughVram:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$1900
    stx.w DMAP0
    ldx.b world_scratch_long_1
    stx.w A1T0L
    lda.b world_scratch_long_1+2
    sta.w A1B0
    ldx.w #$02B8
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$0000
    stx.w VMADDL
    cmp.w RDVRAMH
    ldx.w #$3A80
    stx.w DMAP0
    ldx.w #$0800
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    ldx.w #$02B8
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
