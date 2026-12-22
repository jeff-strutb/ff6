; A fresh game: the save block's starting contents and the first event script.

; @routine C0:BD8D FieldNewGameInit
; WHAT IT DOES: Fills the part of memory that a save holds with its state at the start of a
; new game, and sets the opening event script going.
; HOW: Clears the 16 characters' records and marks each empty ($FF in the two bytes at +0 and
; +30), empties the item bag ($FF, count 0), clears spells, espers, the formations met and the
; event bits, and copies the starting technique names, rages, lores and window colours out of
; ROM. The script pointer is put at CA:0003 both in the interpreter's own place and in the
; first level of its call stack, with CA:0000 as the place to return to. Object 0's
; kind of movement to go back to is set to 2.
; WAITS: no.
; Entry: nothing. Exit: the accumulator, low byte 2, high byte as the object offset table's
; routine left it.
    %at($C0BD8D, $C0BCC2)
FieldNewGameInit:
    ldx.b zero_word
.L1:
    stz.w character_number,x
    inx
    cpx.w #$0250
    bne .L1
    ldx.b zero_word
.L2:
    lda.b #$FF
    sta.w character_number,x
    sta.w character_step_healing_stat+2,x
    rep #$21
    txa
    adc.w #$0025
    tax
    tdc
    sep #$20
    cpx.w #$0250
    bne .L2
    ldx.b zero_word
.L3:
    stz.w character_flags,x
    inx
    cpx.w #$0010
    bne .L3
    ldx.b zero_word
    lda.b all_ones_word
.L4:
    stz.w bag_counts,x
    sta.w bag_items,x
    inx
    cpx.w #$0100
    bne .L4
    ldx.b zero_word
.L5:
    stz.w spells_known,x
    inx
    cpx.w #$0288
    bne .L5
    ldx.b zero_word
.L6:
    stz.w morph_time,x
    inx
    cpx.w #$0057
    bne .L6
    ldx.b zero_word
.L7:
    lda.l starting_technique_names,x
    sta.w sword_technique_names,x
    inx
    cpx.w #$0030
    bne .L7
    stz.w espers_owned
    stz.w espers_owned+1
    stz.w espers_owned+2
    stz.w espers_owned+3
    ldx.b zero_word
.L8:
    stz.w battle_flags,x
    inx
    cpx.w #$0054
    bne .L8
    ldx.b zero_word
.L9:
    lda.l starting_rages,x
    sta.w rages_known,x
    inx
    cpx.w #$0020
    bne .L9
    lda.l starting_lores
    sta.w lores_known
    lda.l starting_lores+1
    sta.w lores_known+1
    lda.l starting_lores+2
    sta.w lores_known+2
    stz.w window_design
    ldx.w #$7FFF
    stx.w text_colour_chosen
    ldx.b zero_word
.L10:
    lda.l starting_window_colours,x
    sta.w window_design_colours,x
    inx
    cpx.w #$000E
    bne .L10
    lda.b #$01
    sta.w saved_party_levels
    sta.w saved_party_levels+1
    sta.w saved_party_levels+2
    sta.w saved_party_levels+3
    ldx.b zero_word
    stx.w timer_1_frames
    stx.w timer_2_frames
    stx.w timer_3_frames
    stx.w timer_4_frames
    stx.w timer_script
    stx.w timer_2_script
    stx.w timer_3_script
    stx.w timer_4_script
    tdc
    sta.w timer_script+2
    sta.w timer_2_script+2
    sta.w timer_3_script+2
    sta.w timer_4_script+2
    jsr.w ObjectBuildOffsetTable
    stz.w reload_wanted
    jsr.w EventReset
    stz.b field_same_map
    stz.w camera_held
    jsr.w FieldClearEventFlags
    jsr.w ObjectResetShownFlags
    jsr.w FieldClearChestFlags
    ldx.w #$0003
    stx.b event_pointer
    stx.w event_stack_begin
    lda.b #$CA
    sta.b event_pointer+2
    sta.w event_stack_begin+2
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.w event_stack_repeats+3
    ldx.w #$0003
    stx.b event_stack_depth
    lda.b #$02
    sta.w object_movement_kept
    stz.b object_frame_count
    rts
