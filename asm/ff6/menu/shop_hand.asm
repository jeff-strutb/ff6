; The shop: where the hand goes.

; @routine C3:B886 ShopChoiceHandLayout
; WHAT IT DOES: Lays out the hand for the choice of buying, selling and leaving.
; HOW: Hands the layout, three choices in a row, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B886, $C3C7DD)
ShopChoiceHandLayout:
    ldy.w #ver($B895,$C7EC)
    jmp.w MenuHandLayoutHere

; @routine C3:B88C ShopChoiceHandMove
; WHAT IT DOES: Moves the hand among buying, selling and leaving.
; HOW: The common move, then on into the placing.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B88C, $C3C7E3)
ShopChoiceHandMove:
    jsr.w MenuHandMove

; @routine C3:B88F ShopChoiceHandPlace
; WHAT IT DOES: Places the hand at buying, selling or leaving.
; HOW: Hands the list of places to the common routine.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B88F, $C3C7E6)
ShopChoiceHandPlace:
    ldy.w #ver($B89A,$C7F1)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:B8A0 ShopGoodsHandLayout
; WHAT IT DOES: Lays out the hand for the list of goods.
; HOW: Hands the layout, one column of eight rows, to the common routine. The rows are set to the
; number of goods when the list is written.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B8A0, $C3C7F7)
ShopGoodsHandLayout:
    ldy.w #ver($B8AF,$C806)
    jmp.w MenuHandLayoutHere

; @routine C3:B8A6 ShopGoodsHandMove
; WHAT IT DOES: Moves the hand in the list of goods.
; HOW: The common move, then on into the placing.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B8A6, $C3C7FD)
ShopGoodsHandMove:
    jsr.w MenuHandMove

; @routine C3:B8A9 ShopGoodsHandPlace
; WHAT IT DOES: Places the hand at one of the goods.
; HOW: Hands the list of places to the common routine.
; WAITS: for the parts of lines outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3B8A9, $C3C800)
ShopGoodsHandPlace:
    ldy.w #ver($B8B4,$C80B)
    jmp.w MenuHandPlaceAcrossFirst
