; From the field into the menu program and back.

; @routine C0:C5D4 FieldCheckMenuButton
; WHAT IT DOES: Starts the fade out to the menu when the player presses the menu button and the
; menu may be opened.
; HOW: It may when no menu, battle, new map, fade or script is on its way, the leader stands
; squarely on a tile and does nothing special, and bit 2 of $1EB8 is clear. $59 then says that
; the menu is wanted.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C5D4, $C0C506)
FieldCheckMenuButton:
    lda.b field_menu_wanted
    bne .L1
    lda.b pad_pressed_low
    and.b #$40
    beq .L1
    lda.b battle_wanted
    bne .L1
    lda.b map_wanted
    bne .L1
    lda.b field_fade_step
    bne .L1
    lda.w touch_state
    bne .L1
    ldx.b event_pointer
    cpx.w #$0000
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    ldy.w leader_object
    lda.w object_direction,y
    bne .L1
    lda.w object_x_part,y
    bne .L1
    lda.w object_x,y
    and.b #$0F
    bne .L1
    lda.w object_y_part,y
    bne .L1
    lda.w object_y,y
    and.b #$0F
    bne .L1
    lda.w event_flags+56
    and.b #$04
    bne .L1
    lda.b #$01
    sta.b field_menu_wanted
    jsr.w FieldFadeOut
.L1:
    rts

; @routine C0:C62B FieldMenuAndLoop
; WHAT IT DOES: The tail of the field's main loop: once the fade out is over, opens the
; main menu if it is wanted, then goes round again.
; HOW: The menu is told whether saving is allowed (bit 7 of $1EB7) and two bits of the map's
; header. Its answer at $0205 can ask for an event: 2 starts the script at CA:0034, 3 the one
; at CA:0039. Then the leader is put under the script's hand, and the map
; is opened as a new one. Every way out jumps back into the main loop.
; WAITS: as the menu does.
; Entry: the accumulator (high byte only). Exit: does not come back.
    %at($C0C62B, $C0C55D)
FieldMenuAndLoop:
    lda.b field_fade_step
    bne .L1
    lda.b field_menu_wanted
    bne .L2
.L1:
    jmp.w FieldNextTurn
.L2:
    stz.b field_menu_wanted
    lda.b #$00
    sta.w menu_request
    lda.w event_flags+55
    and.b #$80
    sta.b field_scratch_1
    lda.w map_flags
    and.b #$03
    ora.b field_scratch_1
    sta.w menu_operand
    jsr.w FieldCallMenu
    lda.w menu_answer
    cmp.b #$02
    beq .L3
    cmp.b #$03
    beq .L4
    jmp.w FieldStartMap
.L3:
    ldx.w #$0034
    stx.b event_pointer
    stx.w event_stack_begin
    lda.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
    bra .L5
.L4:
    ldx.w #$0039
    stx.b event_pointer
    stx.w event_stack_begin
    lda.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
.L5:
    ldy.w leader_object
    lda.w object_movement,y
    and.b #$F0
    ora.b #$04
    sta.w object_movement,y
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.w event_stack_repeats+3
    ldx.w #$0003
    stx.b event_stack_depth
    ldy.b current_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$04
    sta.w object_movement,y
    stz.b field_same_map
    jmp.w FieldStartMap

; @routine C0:C6B3 FieldCallMenuExtra
; WHAT IT DOES: Calls the menu program's sixth door for an event script.
; HOW: Puts the objects' state and the direct page aside and takes them back after. The screen
; and the interrupt hooks are left as they are.
; WAITS: as the menu does.
; Entry: nothing; the script has left its argument at $0201. Exit: nothing.
    %at($C0C6B3, $C0C5E5)
FieldCallMenuExtra:
    jsr.w ObjectSaveCharacterFlags
    jsr.w FieldSaveDirectPage
    php
    phb
    phd
    jsl MenuDoorEquipMember
    pld
    plb
    plp
    jsr.w FieldRestoreDirectPage
    jsr.w ObjectLoadCharacterFlags
    rts

; @routine C0:C6CA FieldCallMenu
; WHAT IT DOES: Leaves the field for the menu program, in whichever of its forms $0200 asks for,
; and makes the field ready to be drawn again.
; HOW: Turns the screen off, puts the objects' state, palettes and places, the direct page, the
; party's and the screen's place and the leader's object, facing and level into the
; save block, runs the menu and takes them back. The window pattern may have been changed there,
; so it is read again. $58 and $11FA ask for the same map again with its entrance script.
; WAITS: as the menu does.
; Entry: nothing; $0200 and the bytes after it hold the request. Exit: the accumulator: the bank
; of the interrupt hooks, $C0, under the high byte of the places' restore.
    %at($C0C6CA, $C0C5FC)
FieldCallMenu:
    jsr.w FieldScreenOff
    jsr.w ObjectSaveCharacterFlags
    jsr.w ObjectSavePalettes
    jsr.w ObjectSavePlaces
    jsr.w FieldSaveDirectPage
    ldx.w camera_tile_x
    stx.w camera_start_x
    ldx.w leader_tile_x
    stx.w arrival_tile_x
    ldx.w leader_object
    stx.w saved_leader_object
    lda.w object_facing,x
    sta.w return_facing
    lda.b party_level
    sta.w arrival_level
    php
    phb
    phd
    jsl MenuDoorOpen
    pld
    plb
    plp
    jsr.w FieldScreenOff
    jsr.w FieldRestoreDirectPage
    jsr.w ObjectLoadCharacterFlags
    jsr.w ObjectRestoreMaps
    lda.w config_display
    and.b #$07
    sta.w window_design
    lda.b #$01
    sta.b field_same_map
    lda.b #$80
    sta.w map_open_flags
    jsr.w FieldSetInterrupts
    stz.b fade_brightness
    rts
