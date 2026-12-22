; The cutscenes' tasks: small programs that each run once a frame, up to 128 at a time.

; @routine F0:7485 CutsceneTasksClear
; WHAT IT DOES: Empties the sprite list and all task slots.
; HOW: Clears eight of the arrays; those at $3500, $3600 and $3B00 are left as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F07485, $F07411)
CutsceneTasksClear:
    ldx.b zero_word
    stx.b cutscene_task_now
    stx.b cutscene_task_count
    rep #$20
    jsr.w CutsceneSpritesClear
    sep #$10
    tdc
    tax
.L1:
    stz.w cutscene_task_routine,x
    stz.w cutscene_task_state,x
    stz.w cutscene_task_look,x
    stz.w cutscene_task_x,x
    stz.w cutscene_task_y,x
    stz.w cutscene_task_speed_x,x
    stz.w cutscene_task_speed_y,x
    stz.w cutscene_task_work,x
    inx
    inx
    cpx.b #$00
    bne .L1
    sep #$20
    rep #$10
    rts

; @routine F0:74B7 CutsceneSpritesClear
; WHAT IT DOES: Hides all 128 sprites in the list at $0300.
; HOW: Each goes to x 1, y $E0, below the picture, with tile 1. The 32 bytes of high bits at $0500 are
; cleared with the zero word at $00.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F074B7, $F07443)
CutsceneSpritesClear:
    tdc
    tax
.L1:
    lda.w #$E001
    sta.w cutscene_sprites,x
    inx
    inx
    lda.w #$0001
    sta.w cutscene_sprites,x
    inx
    inx
    cpx.w #$0200
    bne .L1
    ldy.b zero_word
    tya
.L2:
    sta.w cutscene_sprite_high_bits,y
    iny
    iny
    cpy.w #$0020
    bne .L2
    rts

; @routine F0:74DC CutsceneTaskStart
; WHAT IT DOES: Starts a task.
; HOW: Finds a slot, notes in it at $3C01 which task was running, and counts it at $1F.
; WAITS: no, unless every slot is taken: see CutsceneTaskFindSlot.
; Entry: A is the group, Y the task's address in the program. Exit: X is the slot; carry as the search
; leaves it.
    %cut_at($F074DC, $F07468)
CutsceneTaskStart:
    jsr.w CutsceneTaskFindSlot
    sep #$20
    lda.b cutscene_task_now
    sta.w cutscene_task_look+1,x
    inc.b cutscene_task_count
    rts

; @routine F0:74E9 CutsceneTaskFindSlot
; WHAT IT DOES: Finds the first free slot from a group's place on and puts a task into it.
; HOW: The groups begin 16 slots apart, and tasks run in slot order, so a lower group's sprites
; lie in front.
; WAITS: no; but if no slot is free the task goes into the last one and the original stops
; there for good in a loop, a trap for its makers.
; Entry: A is the group, Y the task's address. Exit: X is the slot; carry is clear unless the group has
; bit 3 set and its first slot was free.
    %cut_at($F074E9, $F07475)
CutsceneTaskFindSlot:
    xba
    lda.b #$00
    xba
    asl a
    asl a
    asl a
    asl a
    asl a
    rep #$20
    tax
.L1:
    lda.w cutscene_task_routine,x
    bne .L2
    tya
    sta.w cutscene_task_routine,x
    rts
.L2:
    inx
    inx
    cpx.w #$0100
    bne .L1
    dex
    dex
    tya
    sta.w cutscene_task_routine,x
.L3:
    bra .L3

; @routine F0:750F CutsceneTasksRun
; WHAT IT DOES: Runs all tasks once and builds the frame's sprite list from what they draw.
; HOW: Sets the pointers into the sprite list ($0A) and its high bits ($0C, with the group of four at
; $23 and $24) and the number of sprites free ($21). Each task's slot goes to $1D, its address to $1B,
; and it is called with twice its state. A task that hands false back is over: its slot is
; freed and it is counted off at $1F. At the end the sprites not used are hidden.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0750F, $F0749B)
CutsceneTasksRun:
    ldx.w #$0300
    stx.b cutscene_sprite_next
    ldx.w #$0500
    stx.b cutscene_sprite_bits_next
    lda.b #$03
    sta.b cutscene_sprite_bits_turn
    stz.b cutscene_sprite_bits
    ldx.w #$0080
    stx.b cutscene_sprites_left
    ldx.b zero_word
    rep #$20
.L1:
    lda.w cutscene_task_routine,x
    beq .L2
    stx.b cutscene_task_now
    phx
    sta.b cutscene_task_address
    sep #$20
    tdc
    lda.w cutscene_task_state,x
    asl a
    jsr.w CutsceneTaskCall
    rep #$20
    plx
    bcs .L2
    stz.w cutscene_task_routine,x
    stz.w cutscene_task_state,x
    stz.w cutscene_task_look,x
    stz.w cutscene_task_work,x
    dec.b cutscene_task_count
.L2:
    inx
    inx
    cpx.w #$0100
    bne .L1
    jsr.w CutsceneSpritesHideRest
    sep #$20
    rts

; @routine F0:755C CutsceneTaskCall
; WHAT IT DOES: Calls the task whose address is at $1B.
; HOW: A jump through the pointer; the task's own carry comes back.
; WAITS: no.
; Entry: A is twice the task's state, carry that state's top bit. Exit: true if the task
; goes on, false when it is over.
    %cut_at($F0755C, $F074E8)
CutsceneTaskCall:
    jmp.w (cutscene_task_address)
