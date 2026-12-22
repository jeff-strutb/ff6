; Emptying the menu's tile maps in work RAM, one screen of 32 by 32 tiles at a time.

; @routine C3:6A15 MenuClearLayer1
; WHAT IT DOES: Empties the first screen of layer 1's tile map in work RAM.
; HOW: The common part with its offset, 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A15, $C371A9)
MenuClearLayer1:
    ldx.b zero_word
    bra MenuClearMapScreen

; @routine C3:6A19 MenuClearLayer1Second
; WHAT IT DOES: Empties the second screen of layer 1's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A19, $C371AD)
MenuClearLayer1Second:
    ldx.w #$0800
    bra MenuClearMapScreen

; @routine C3:6A1E MenuClearLayer1Third
; WHAT IT DOES: Empties the third screen of layer 1's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A1E, $C371B2)
MenuClearLayer1Third:
    ldx.w #$1000
    bra MenuClearMapScreen

; @routine C3:6A23 MenuClearLayer1Fourth
; WHAT IT DOES: Empties the fourth screen of layer 1's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A23, $C371B7)
MenuClearLayer1Fourth:
    ldx.w #$1800
    bra MenuClearMapScreen

; @routine C3:6A28 MenuClearLayer2
; WHAT IT DOES: Empties the first screen of layer 2's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: Y is 0.
    %at($C36A28, $C371BC)
MenuClearLayer2:
    ldx.w #$2000
    bra MenuClearMapScreen

; @routine C3:6A2D MenuClearLayer2Second
; WHAT IT DOES: Empties the second screen of layer 2's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A2D, $C371C1)
MenuClearLayer2Second:
    ldx.w #$2800
    bra MenuClearMapScreen

; @routine C3:6A32 MenuClearLayer2Third
; WHAT IT DOES: Empties the third screen of layer 2's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A32, $C371C6)
MenuClearLayer2Third:
    ldx.w #$3000
    bra MenuClearMapScreen

; @routine C3:6A3C MenuClearLayer3
; WHAT IT DOES: Empties the first screen of layer 3's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A3C, $C371D0)
MenuClearLayer3:
    ldx.w #$4000
    bra MenuClearMapScreen

; @routine C3:6A41 MenuClearLayer3Second
; WHAT IT DOES: Empties the second screen of layer 3's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A41, $C371D5)
MenuClearLayer3Second:
    ldx.w #$4800
    bra MenuClearMapScreen

; @routine C3:6A46 MenuClearLayer3Third
; WHAT IT DOES: Empties the third screen of layer 3's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: A is 0.
    %at($C36A46, $C371DA)
MenuClearLayer3Third:
    ldx.w #$5000
    bra MenuClearMapScreen

; @routine C3:6A4B MenuClearLayer3Fourth
; WHAT IT DOES: Empties the fourth screen of layer 3's tile map in work RAM.
; HOW: The common part with its offset.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36A4B, $C371DF)
MenuClearLayer3Fourth:
    ldx.w #$5800

; @routine C3:6A4E MenuClearMapScreen
; WHAT IT DOES: Empties one screen of a tile map in work RAM.
; HOW: $400 words of 0 from $7E:3849 plus the offset on.
; WAITS: no.
; Entry: X is the screen's offset. Exit: A and Y are 0.
    %at($C36A4E, $C371E2)
MenuClearMapScreen:
    rep #$20
    tdc
    ldy.w #$0200
.L1:
    sta.l menu_layer1_map,x
    inx
    inx
    sta.l menu_layer1_map,x
    inx
    inx
    dey
    bne .L1
    sep #$20
    rts
