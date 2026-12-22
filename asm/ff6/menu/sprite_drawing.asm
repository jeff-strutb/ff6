; The menu's sprites: a task's picture turned into entries of the sprite list.

; @routine C3:1263 MenuSpriteStepFrames
; WHAT IT DOES: Starts the wait for an animation step: loads how long the present step stays.
; HOW: The third byte of the step the task is on, from the list at $EB, goes to its counter.
; The task's number is 8 bits wide here, and so is the sum that finds the byte.
; WAITS: no.
; Entry: the task's place in the lists. Exit: the same.
    %at($C31263, $C312CE)
MenuSpriteStepFrames:
    sep #$10
    lda.w menu_task_animation_step,x
    tay
    iny
    iny
    lda.b [menu_scratch_address_2],y
    sta.w menu_task_step_frames,x
    rep #$10
    rts

; @routine C3:1273 MenuSpriteDraw
; WHAT IT DOES: Puts the picture of a task's present animation step into the sprite list.
; HOW: The step gives the picture's place in the bank at $35CA. Each of its sprites is worked out at
; $E0 to $E3 and written at $0E in the list. The 2 bits a sprite has apart, size and the top
; of its place across, gather at $34 and go to $10, a byte for four sprites; $33 counts them down. With
; bit 0 of $364A the picture moves with the first layer. $31 is how many sprites are still free;
; at none the rest is left out.
; WAITS: no.
; Entry: the task's place in the lists. Exit: the task.
    %at($C31273, $C312DE)
MenuSpriteDraw:
    sep #$10
    lda.w menu_task_animation_step,x
    tay
    rep #$20
    lda.b [menu_scratch_address_2],y
    sta.b menu_scratch_address_1
    iny
    iny
    sep #$20
    lda.w menu_task_animation_bank,x
    sta.b menu_scratch_bank_1
    rep #$10
    ldy.b zero_word
    lda.b menu_sprites_left
    beq .L6
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_row
    beq .L6
    iny
.L1:
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_1
    bpl .L2
    tdc
    lda.b menu_sprite_bits_turn
    tax
    lda.l other_sprite_large_bits,x
    clc
    adc.b menu_sprite_bits
    sta.b menu_sprite_bits
    sta.b (menu_sprite_bits_place)
    ldx.b menu_task_slot
    bra .L3
.L2:
    lda.b menu_sprite_bits
    sta.b (menu_sprite_bits_place)
.L3:
    lda.b menu_scratch_byte_1
    and.b #$7F
    sta.b menu_scratch_byte_1
    lda.w menu_task_look,x
    bit.b #$01
    beq .L4
    stz.b menu_scratch_byte_2
    rep #$20
    lda.b menu_scratch_byte_1
    sec
    sbc.b menu_layer1_across
    sta.b menu_scratch_byte_1
    sep #$20
.L4:
    jsr.w MenuSpritePiece
    dec.b menu_sprite_bits_turn
    bpl .L5
    lda.b #$03
    sta.b menu_sprite_bits_turn
    stz.b menu_sprite_bits
    rep #$20
    inc.b menu_sprite_bits_place
.L5:
    rep #$20
    lda.b menu_scratch_byte_1
    sta.b (menu_sprite_place)
    inc.b menu_sprite_place
    inc.b menu_sprite_place
    lda.b menu_scratch_byte_3
    sta.b (menu_sprite_place)
    inc.b menu_sprite_place
    inc.b menu_sprite_place
    sep #$20
    dec.b menu_sprites_left
    beq .L6
    dec.b menu_scratch_row
    bne .L1
.L6:
    rts

; @routine C3:12FC MenuSpritePiece
; WHAT IT DOES: Works out one sprite of a picture: its place on the screen, its tile and its look.
; HOW: The task's own place is added to the picture's; sums wrap at 256. Bit 1 of $364A
; turns the sprite sideways, and a palette at $3749 takes the place of the picture's own.
; WAITS: no.
; Entry: the task, and the picture's reading place, on the sprite's first byte, which is at $E0
; already. Exit: the reading place of the next sprite.
    %at($C312FC, $C31367)
MenuSpritePiece:
    lda.b menu_scratch_byte_1
    clc
    adc.w menu_task_across,x
    sta.b menu_scratch_byte_1
    iny
    lda.b [menu_scratch_address_1],y
    clc
    adc.w menu_task_down,x
    sta.b menu_scratch_byte_2
    iny
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_3
    iny
    lda.w menu_task_look,x
    bit.b #$02
    beq .L1
    lda.b [menu_scratch_address_1],y
    ora.b #$40
    bra .L2
.L1:
    lda.b [menu_scratch_address_1],y
.L2:
    sta.b menu_scratch_byte_4
    lda.w menu_task_palette,x
    beq .L3
    lda.b menu_scratch_byte_4
    and.b #$F1
    ora.w menu_task_palette,x
    sta.b menu_scratch_byte_4
.L3:
    iny
    rts

; @routine C3:1338 MenuSpritesHideRest
; WHAT IT DOES: Puts the sprites that no task used this frame below the screen.
; HOW: From the list's end down, as many as $31 says are left get the place 1 across, 224 down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31338, $C313A3)
MenuSpritesHideRest:
    ldy.b menu_sprites_left
    beq .L2
    ldx.w #$01FC
    lda.w #$E001
.L1:
    sta.w sprite_table,x
    dex
    dex
    dex
    dex
    dey
    bne .L1
.L2:
    rts
