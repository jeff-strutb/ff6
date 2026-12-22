; Sending the built columns and rows of the map's layers to video memory.

; @routine C0:2A47 MapLayer1SendRow
; WHAT IT DOES: Sends layer 1's built row of tiles to its tilemap.
; HOW: DMA channel 0, 128 bytes from $7F:D9C0 to the address at $91.
; WAITS: no; the caller sees to it that the screen is not being drawn.
; Entry: nothing. Exit: nothing.
    %at($C02A47, $C02A47)
MapLayer1SendRow:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer1_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$D9C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:2A78 MapLayer1SendColumn
; WHAT IT DOES: Sends layer 1's built column of tiles to its tilemap.
; HOW: DMA channel 0, stepping 32 words: the left halves from $7F:D840 to the
; address at $93, then the right halves from $7F:D880 to the one at $95.
; WAITS: no; called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C02A78, $C02A78)
MapLayer1SendColumn:
    stz.w MDMAEN
    lda.b #$81
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    lda.b #$41
    sta.w DMAP0
    ldx.b layer1_column_vram
    stx.w VMADDL
    ldx.w #$D840
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    ldx.b layer1_column_vram+2
    stx.w VMADDL
    ldx.w #$D880
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:2ACA MapLayer2SendRow
; WHAT IT DOES: Sends layer 2's built row of tiles to its tilemap.
; HOW: DMA channel 0, 128 bytes from $7F:E1C0 to the address at $97.
; WAITS: no; the caller sees to it that the screen is not being drawn.
; Entry: nothing. Exit: nothing.
    %at($C02ACA, $C02ACA)
MapLayer2SendRow:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer2_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$E1C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:2AFB MapLayer2SendColumn
; WHAT IT DOES: Sends layer 2's built column of tiles to its tilemap.
; HOW: As for layer 1, from $7F:D8C0 and $7F:D900 to the addresses at $99 and $9B.
; WAITS: no; called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C02AFB, $C02AFB)
MapLayer2SendColumn:
    stz.w MDMAEN
    lda.b #$81
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    lda.b #$41
    sta.w DMAP0
    ldx.b layer2_column_vram
    stx.w VMADDL
    ldx.w #$D8C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    ldx.b layer2_column_vram+2
    stx.w VMADDL
    ldx.w #$D900
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:2B4D MapLayer3SendRow
; WHAT IT DOES: Sends layer 3's built row of tiles to its tilemap.
; HOW: DMA channel 0, 128 bytes from $7F:E9C0 to the address at $9D.
; WAITS: no; the caller sees to it that the screen is not being drawn.
; Entry: nothing. Exit: nothing.
    %at($C02B4D, $C02B4D)
MapLayer3SendRow:
    stz.w MDMAEN
    lda.b #$80
    sta.w VMAIN
    ldx.b layer3_row_vram
    stx.w VMADDL
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    ldx.w #$E9C0
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0080
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:2B7E MapLayer3SendColumn
; WHAT IT DOES: Sends layer 3's built column of tiles to its tilemap.
; HOW: As for layer 1, from $7F:D940 and $7F:D980 to the addresses at $9F and $A1.
; WAITS: no; called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C02B7E, $C02B7E)
MapLayer3SendColumn:
    stz.w MDMAEN
    lda.b #$81
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    lda.b #$41
    sta.w DMAP0
    ldx.b layer3_column_vram
    stx.w VMADDL
    ldx.w #$D940
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    stz.w MDMAEN
    ldx.b layer3_column_vram+2
    stx.w VMADDL
    ldx.w #$D980
    stx.w A1T0L
    lda.b #$7F
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0040
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
