; The menu's tasks: up to 64 small routines that each run once a frame and draw their sprite.

; @routine C3:1114 MenuTasksClear
; WHAT IT DOES: Forgets all tasks and hides all sprites.
; HOW: Clears the running slot at $2D and the count at $2F, the sprite list, and eight of the
; slot tables.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31114, $C3117F)
MenuTasksClear:
    ldx.b zero_word
    stx.b menu_task_slot
    stx.b menu_task_count
    rep #$20
    jsr.w MenuSpritesHide
    sep #$10
    ldx.b #$7E
    phx
    plb
    ldx.b #$00
.L1:
    stz.w menu_task_routines,x
    stz.w menu_task_state,x
    stz.w menu_task_own,x
    stz.w menu_task_palette,x
    stz.w menu_task_across_fine,x
    stz.w menu_task_down_fine,x
    stz.w menu_task_speed_across,x
    stz.w menu_task_speed_down,x
    inx
    inx
    cpx.b #$80
    bne .L1
    ldx.b #$00
    phx
    plb
    sep #$20
    rep #$10
    rts

; @routine C3:114E MenuSpritesHide
; WHAT IT DOES: Puts all 128 sprites below the picture.
; HOW: Each gets X 1, Y $E0, tile 1 and no attributes in the list at $0300; the 32 bytes of
; high bits at $0500 are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3114E, $C311B9)
MenuSpritesHide:
    ldx.b zero_word
.L1:
    lda.w #$E001
    sta.w sprite_table,x
    inx
    inx
    lda.w #$0001
    sta.w sprite_table,x
    inx
    inx
    cpx.w #$0200
    bne .L1
    ldy.b zero_word
    tya
.L2:
    sta.w the_end_random_place,y
    iny
    iny
    cpy.w #$0020
    bne .L2
    rts

; @routine C3:1173 MenuTaskStart
; WHAT IT DOES: Starts a task.
; HOW: Finds a slot, notes in it at $374A which task was running, and counts it at $2F.
; WAITS: no, unless every slot is taken: see MenuTaskFindSlot.
; Entry: A is the group, Y the task's address in this bank. Exit: X is the slot; carry as the
; search leaves it.
    %at($C31173, $C311DE)
MenuTaskStart:
    tax
    lda.b #$7E
    pha
    plb
    txa
    jsr.w MenuTaskFindSlot
    sep #$20
    lda.b #$00
    pha
    plb
    lda.b menu_task_slot
    sta.l menu_task_started_by,x
    inc.b menu_task_count
    rts

; @routine C3:118B MenuTaskFindSlot
; WHAT IT DOES: Finds the first free slot from a group's place on and puts a task into it.
; HOW: The groups begin eight slots apart, and tasks run in slot order, so a lower group's
; sprites lie in front.
; WAITS: no; but if no slot is free the task goes into the last one and the original stops
; there for good in a loop, a trap for its makers.
; Entry: A is the group, Y the task's address. Exit: X is the slot; carry is clear for any group
; below 16.
    %at($C3118B, $C311F6)
MenuTaskFindSlot:
    xba
    lda.b #$00
    xba
    asl a
    asl a
    asl a
    asl a
    rep #$20
    tax
.L1:
    lda.w menu_task_routines,x
    bne .L2
    tya
    sta.w menu_task_routines,x
    rts
.L2:
    inx
    inx
    cpx.w #$0080
    bne .L1
    dex
    dex
    tya
    sta.w menu_task_routines,x
.L3:
    bra .L3

; @routine C3:11B0 MenuTasksRun
; WHAT IT DOES: Runs all tasks once and builds the frame's sprite list from what they draw.
; HOW: Sets the pointers into the sprite list ($0E) and its high bits ($10, with the group of
; four at $33 and $34) and the number of sprites free ($31). Each task's address goes to $2B,
; its slot to $2D, and it is called with twice its state. A task that comes back with false is
; over: its words at $3249, $3649, $35C9 and $3749 are cleared, which frees the slot, and it is
; counted off at $2F. At the end the sprites not used are hidden.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C311B0, $C3121B)
MenuTasksRun:
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0300
    stx.b menu_sprite_place
    ldx.w #$0500
    stx.b menu_sprite_bits_place
    lda.b #$03
    sta.b menu_sprite_bits_turn
    stz.b menu_sprite_bits
    ldx.w #$0080
    stx.b menu_sprites_left
    ldx.b zero_word
    rep #$20
.L1:
    lda.w menu_task_routines,x
    beq .L2
    stx.b menu_task_slot
    phx
    sta.b menu_task_routine
    sep #$20
    tdc
    lda.w menu_task_state,x
    asl a
    jsr.w MenuTaskCall
    rep #$20
    plx
    bcs .L2
    stz.w menu_task_routines,x
    stz.w menu_task_state,x
    stz.w menu_task_own,x
    stz.w menu_task_palette,x
    dec.b menu_task_count
.L2:
    inx
    inx
    cpx.w #$0080
    bne .L1
    jsr.w MenuSpritesHideRest
    sep #$20
    plb
    rts

; @routine C3:1203 MenuTaskCall
; WHAT IT DOES: Calls the task whose address is at $2B.
; HOW: A jump through the pointer, so what the task hands back comes back from here.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true if the task goes on, false when it is over.
    %at($C31203, $C3126E)
MenuTaskCall:
    jmp.w (menu_task_routine)

; @routine C3:1206 MenuPicturesBegin
; WHAT IT DOES: Starts a task's list of pictures from its first one.
; HOW: An entry is a word with the picture's address and a byte with the frames it stays; that
; byte goes to the task's counter.
; WAITS: no.
; Entry: X is the task's slot, with the list set. Exit: A's low byte is the frames, its high
; byte that of the list's address.
    %at($C31206, $C31271)
MenuPicturesBegin:
    tdc
    sta.w menu_task_animation_step,x
    rep #$20
    lda.w menu_task_animation,x
    sta.b menu_scratch_address_2
    sep #$20
    lda.w menu_task_animation_bank,x
    sta.b menu_scratch_bank_2
    ldy.w #$0002
    lda.b [menu_scratch_address_2],y
    sta.w menu_task_step_frames,x
    rts

; @routine C3:1221 MenuTaskDraw
; WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
; HOW: The two halves, one after the other.
; WAITS: no.
; Entry: the task at $2D. Exit: X as the drawing leaves it.
    %at($C31221, $C3128C)
MenuTaskDraw:
    jsr.w MenuPicturesStep
    jmp.w MenuSpriteDraw

; @routine C3:1227 MenuPicturesStep
; WHAT IT DOES: Moves a task's list of pictures on by a frame.
; HOW: The counter at $36CA is the frames left. $FE holds the picture for good, $FF is the end
; of the list and starts it again, 0 takes the next entry, three bytes on; anything else counts
; down.
; WAITS: no.
; Entry: the task at $2D. Exit: X is the task's slot.
    %at($C31227, $C31292)
MenuPicturesStep:
    ldx.b menu_task_slot
    ldy.b zero_word
    rep #$20
    lda.w menu_task_animation,x
    sta.b menu_scratch_address_2
    sep #$20
    lda.w menu_task_animation_bank,x
    sta.b menu_scratch_bank_2
.L1:
    lda.w menu_task_step_frames,x
    cmp.b #$FE
    beq .L4
    cmp.b #$FF
    bne .L2
    stz.w menu_task_animation_step,x
    jsr.w MenuSpriteStepFrames
    bra .L1
.L2:
    lda.w menu_task_step_frames,x
    bne .L3
    lda.w menu_task_animation_step,x
    clc
    adc.b #$03
    sta.w menu_task_animation_step,x
    jsr.w MenuSpriteStepFrames
    bra .L1
.L3:
    dec.w menu_task_step_frames,x
.L4:
    rts
