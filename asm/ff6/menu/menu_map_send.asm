; The menu's tile maps on their way from work RAM to video memory, at once or at the next vertical blank.

; @routine C3:0E28 MenuSendLayer1
; WHAT IT DOES: Sends the first two screens of layer 1's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:3849 to word address $0000. The screen has to be dark.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E28, $C30E93)
MenuSendLayer1:
    ldy.w #$0000
    sty.w VMADDL
    ldy.w #$3849
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E36 MenuSendLayer1Second
; WHAT IT DOES: Sends the second and third screens of layer 1's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:4049 to word address $0400.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E36, $C30EA1)
MenuSendLayer1Second:
    ldy.w #$0400
    sty.w VMADDL
    ldy.w #$4049
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E44 MenuSendLayer1Third
; WHAT IT DOES: Sends the third and fourth screens of layer 1's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:4849 to word address $0800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E44, $C30EAF)
MenuSendLayer1Third:
    ldy.w #$0800
    sty.w VMADDL
    ldy.w #$4849
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E52 MenuSendLayer2
; WHAT IT DOES: Sends the first two screens of layer 2's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:5849 to word address $1000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E52, $C30EBD)
MenuSendLayer2:
    ldy.w #$1000
    sty.w VMADDL
    ldy.w #$5849
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E60 MenuSendLayer2Third
; WHAT IT DOES: Sends the third and fourth screens of layer 2's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:6849 to word address $1800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E60, $C30ECB)
MenuSendLayer2Third:
    ldy.w #$1800
    sty.w VMADDL
    ldy.w #$6849
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E6E MenuSendLayer3
; WHAT IT DOES: Sends the first two screens of layer 3's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:7849 to word address $4000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E6E, $C30ED9)
MenuSendLayer3:
    ldy.w #$4000
    sty.w VMADDL
    ldy.w #$7849
    sty.w A1T0L
    bra MenuSendMap

; @routine C3:0E7C MenuSendLayer3Third
; WHAT IT DOES: Sends the third and fourth screens of layer 3's tile map to video memory at once.
; HOW: DMA of $1000 bytes from $7E:8849 to word address $4800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30E7C, $C30EE7)
MenuSendLayer3Third:
    ldy.w #$4800
    sty.w VMADDL
    ldy.w #$8849
    sty.w A1T0L

; @routine C3:0E88 MenuSendMap
; WHAT IT DOES: Sends $1000 bytes of bank $7E to video memory at once.
; HOW: DMA channel 0, two registers in turn, to the video data ports.
; WAITS: no.
; Entry: the video address and the source address are set. Exit: nothing.
    %at($C30E88, $C30EF3)
MenuSendMap:
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    lda.b #$7E
    sta.w A1B0
    ldy.w #$1000
    sty.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C3:0EE9 MenuAskLayer1Both
; WHAT IT DOES: Asks for the first two screens of layer 1's map to be sent at the vertical blank.
; HOW: Fills the first request: video address at $14, source at $16, size at $12.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EE9, $C30F54)
MenuAskLayer1Both:
    ldy.w #$0000
    sty.b menu_send_first_to
    ldy.w #$3849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$1000
    sty.b menu_send_first_size
    rts

; @routine C3:0EFD MenuAskLayer1
; WHAT IT DOES: Asks for the first screen of layer 1's map to be sent at the vertical blank.
; HOW: Fills the first request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EFD, $C30F68)
MenuAskLayer1:
    ldy.w #$0000
    sty.b menu_send_first_to
    ldy.w #$3849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0800
    sty.b menu_send_first_size
    rts

; @routine C3:0F11 MenuAskLayer1Second
; WHAT IT DOES: Asks for the second screen of layer 1's map to be sent at the vertical blank.
; HOW: Fills the first request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F11, $C30F7C)
MenuAskLayer1Second:
    ldy.w #$0400
    sty.b menu_send_first_to
    ldy.w #$4049
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0800
    sty.b menu_send_first_size
    rts

; @routine C3:0F25 MenuAskLayer3Both
; WHAT IT DOES: Asks for the first two screens of layer 3's map to be sent at the vertical blank.
; HOW: Fills the first request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F25, $C30F90)
MenuAskLayer3Both:
    ldy.w #$4000
    sty.b menu_send_first_to
    ldy.w #$7849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$1000
    sty.b menu_send_first_size
    rts

; @routine C3:0F39 MenuAskLayer3
; WHAT IT DOES: Asks for the first screen of layer 3's map to be sent at the vertical blank.
; HOW: Fills the first request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F39, $C30FA4)
MenuAskLayer3:
    ldy.w #$4000
    sty.b menu_send_first_to
    ldy.w #$7849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0800
    sty.b menu_send_first_size
    rts

; @routine C3:0F4D MenuAskLayer3Second
; WHAT IT DOES: Asks for the second screen of layer 3's map to be sent at the vertical blank.
; HOW: Fills the first request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F4D, $C30FB8)
MenuAskLayer3Second:
    ldy.w #$4400
    sty.b menu_send_first_to
    ldy.w #$8049
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0800
    sty.b menu_send_first_size
    rts

; @routine C3:0F61 MenuAskAlsoLayer3
; WHAT IT DOES: Asks for the first screen of layer 3's map to be sent as well as another.
; HOW: Fills the second request: video address at $1B, source at $1D, size at $19.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F61, $C30FCC)
MenuAskAlsoLayer3:
    ldy.w #$4000
    sty.b menu_send_second_to
    ldy.w #$7849
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_second_from+2
    ldy.w #$0800
    sty.b menu_send_second_size
    rts

; @routine C3:0F75 MenuAskAlsoLayer3Second
; WHAT IT DOES: Asks for the second screen of layer 3's map to be sent as well as another.
; HOW: Fills the second request.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F75, $C30FE0)
MenuAskAlsoLayer3Second:
    ldy.w #$4400
    sty.b menu_send_second_to
    ldy.w #$8049
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_second_from+2
    ldy.w #$0800
    sty.b menu_send_second_size
    rts

; @routine C3:0F89 MenuAskAlsoReset
; WHAT IT DOES: Sets the video address of the second request back to 0.
; HOW: Two byte stores at $1B and $1C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30F89, $C30FF4)
MenuAskAlsoReset:
    stz.b menu_send_second_to
    stz.b menu_send_second_to+1
    rts
