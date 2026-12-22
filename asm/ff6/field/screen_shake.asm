; The earthquake, and the field's random numbers.

; @routine C0:062E FieldRandom
; WHAT IT DOES: Gives a random byte.
; HOW: Steps through a table of 256 mixed bytes in ROM; the place in it is saved with the game.
; WAITS: no.
; Entry: what the accumulator holds; its high byte counts as pages of the
; table and should be 0. Exit: the byte.
    %at($C0062E, $C0062E)
FieldRandom:
    phx
    inc.w field_random_index
    lda.w field_random_index
    tax
    lda.l random_table,x
    plx
    rts

; @routine C0:0EA0 FieldShakeFrame
; WHAT IT DOES: Shakes the picture for an earthquake, layer by layer or all of it.
; HOW: The order at $074A holds the strength (bits 0 and 1), how long (bits 2 and 3) and what
; shakes: layer 1, 2, 3 and the objects (bits 4 to 7). On odd frames the offset drops to three
; quarters and nothing is moved. On even ones a new offset is thrown now and then: with a
; length given, when a random byte has none of that length's bits, and it is again random, within
; the strength. Without a length it is one full jolt, after which the strength is taken out
; of the order. The offset is then given to each part that shakes.
; WAITS: no.
; Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
    %at($C00EA0, $C00EA0)
FieldShakeFrame:
    lda.b field_frame_count_2
    lsr a
    bcc .L1
    lda.w shake_offset
    sta.w WRMPYA
    lda.b #$C0
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.w shake_offset
    ldx.b zero_word
    stx.w shake_layer_1
    stx.w shake_layer_2
    stx.w shake_layer_3
    stx.w shake_objects
    rts
.L1:
    lda.w shake_order
    and.b #$03
    sta.b field_scratch_5
    beq .L4
    lda.w shake_order
    and.b #$0C
    lsr a
    lsr a
    beq .L2
    tax
    jsr.w FieldRandom
    and.l shake_masks,x
    bne .L4
    bra .L3
.L2:
    lda.w shake_order
    and.b #$FC
    sta.w shake_order
    lda.b field_scratch_5
    tax
    lda.l shake_masks,x
    sta.w shake_offset
    bra .L4
.L3:
    lda.b field_scratch_5
    tax
    jsr.w FieldRandom
    and.l shake_masks,x
    sta.w shake_offset
.L4:
    stz.w shake_layer_1+1
    stz.w shake_layer_2+1
    stz.w shake_layer_3+1
    stz.w shake_objects+1
    lda.w shake_order
    and.b #$10
    beq .L5
    lda.w shake_offset
    sta.w shake_layer_1
.L5:
    lda.w shake_order
    and.b #$20
    beq .L6
    lda.w shake_offset
    sta.w shake_layer_2
.L6:
    lda.w shake_order
    and.b #$40
    beq .L7
    lda.w shake_offset
    sta.w shake_layer_3
.L7:
    lda.w shake_order
    bpl .L8
    lda.w shake_offset
    sta.b shake_objects
.L8:
    rts
