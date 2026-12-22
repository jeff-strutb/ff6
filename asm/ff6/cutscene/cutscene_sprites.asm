; Drawing the cutscene tasks' pictures: lists of pictures over time, and pictures made of sprites.

; @routine F0:755F CutscenePicturesBegin
; WHAT IT DOES: Starts a task's list of pictures from its first one.
; HOW: The list's address goes to $EB, the first entry's frames to the task's counter at $3B01.
; WAITS: no.
; Entry: X is the task's slot, with the list set at $3500. Exit: nothing.
    %cut_at($F0755F, $F074EB)
CutscenePicturesBegin:
    tdc
    sta.w cutscene_task_list_place,x
    rep #$20
    lda.w cutscene_task_list,x
    sta.b cutscene_target
    sep #$20
    ldy.w #$0002
    lda.b (cutscene_target),y
    sta.w task_list_frames,x
    rts

; @routine F0:758D CutsceneTaskDraw
; WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
; HOW: The two halves, one after the other. Come to with a 16-bit A it does the same, for the first half
; leaves A 8 bits wide.
; WAITS: no.
; Entry: the task at $1D. Exit: nothing.
    %cut_at($F0758D, $F07519)
CutsceneTaskDraw:
    jsr.w CutscenePicturesStep
    jmp.w CutscenePictureDraw

; @routine F0:7593 CutscenePicturesStep
; WHAT IT DOES: Moves a task's list of pictures on by a frame.
; HOW: The counter at $3B01 is the frames left. $FE holds the picture for good, $FF is the end of the
; list and starts it again, 0 takes the next entry, three bytes on; anything else counts down.
; WAITS: no.
; Entry: the task at $1D. Exit: X is the task's slot; the list's address at $EB.
    %cut_at($F07593, $F0751F)
CutscenePicturesStep:
    ldx.b cutscene_task_now
    ldy.b zero_word
    rep #$20
    lda.w cutscene_task_list,x
    sta.b cutscene_target
    sep #$20
.L1:
    lda.w task_list_frames,x
    cmp.b #$FE
    beq .L4
    cmp.b #$FF
    bne .L2
    stz.w cutscene_task_list_place,x
    jsr.w CutscenePicturesFrames
    bra .L1
.L2:
    lda.w task_list_frames,x
    bne .L3
    lda.w cutscene_task_list_place,x
    clc
    adc.b #$03
    sta.w cutscene_task_list_place,x
    jsr.w CutscenePicturesFrames
    bra .L1
.L3:
    dec.w task_list_frames,x
.L4:
    rts

; @routine F0:75CA CutscenePicturesFrames
; WHAT IT DOES: Loads a task's frame counter from the entry its list is at.
; HOW: The entry's third byte goes to $3B01.
; WAITS: no.
; Entry: X is the task's slot, the list's address at $EB. Exit: X again, its high byte 0.
    %cut_at($F075CA, $F07556)
CutscenePicturesFrames:
    sep #$10
    lda.w cutscene_task_list_place,x
    tay
    iny
    iny
    lda.b (cutscene_target),y
    sta.w task_list_frames,x
    rep #$10
    rts

; @routine F0:75DA CutscenePictureDraw
; WHAT IT DOES: Adds the sprites of a task's present picture to the frame's sprite list.
; HOW: A picture is a byte with the number of its pieces and four bytes for each: x, whose top bit
; means a large sprite, y, tile and attributes. The size bit comes from the four bytes at F0:768B,
; counted down at $23, and gathers at $24 with those of its group. If bit 0 of the task's mark at $3A01 is
; set, the first layer's scroll is taken off x. Ends early when no sprite is free. Come to with a
; 16-bit A it reads the place in the list as a word, of which only the low byte counts.
; WAITS: no.
; Entry: X is the task's slot, the list's address at $EB. Exit: nothing.
    %cut_at($F075DA, $F07566)
CutscenePictureDraw:
    sep #$10
    lda.w cutscene_task_list_place,x
    tay
    rep #$20
    lda.b (cutscene_target),y
    sta.b cutscene_source
    iny
    iny
    sep #$20
    rep #$10
    ldy.b zero_word
    lda.b cutscene_sprites_left
    beq .L6
    lda.b (cutscene_source),y
    sta.b cutscene_pieces_left
    beq .L6
    iny
.L1:
    lda.b (cutscene_source),y
    sta.b cutscene_scratch_1
    bpl .L2
    tdc
    lda.b cutscene_sprite_bits_turn
    tax
    lda.w cutscene_size_bits,x
    clc
    adc.b cutscene_sprite_bits
    sta.b cutscene_sprite_bits
    sta.b (cutscene_sprite_bits_next)
    ldx.b cutscene_task_now
    bra .L3
.L2:
    lda.b cutscene_sprite_bits
    sta.b (cutscene_sprite_bits_next)
.L3:
    lda.b cutscene_scratch_1
    and.b #$7F
    sta.b cutscene_scratch_1
    lda.w cutscene_task_state+1,x
    bit.b #$01
    beq .L4
    stz.b cutscene_scratch_1+1
    rep #$20
    lda.b cutscene_scratch_1
    sec
    sbc.b cutscene_layer1_scroll_x
    sta.b cutscene_scratch_1
    sep #$20
.L4:
    jsr.w CutscenePiecePlace
    dec.b cutscene_sprite_bits_turn
    bpl .L5
    lda.b #$03
    sta.b cutscene_sprite_bits_turn
    stz.b cutscene_sprite_bits
    rep #$20
    inc.b cutscene_sprite_bits_next
.L5:
    rep #$20
    lda.b cutscene_scratch_1
    sta.b (cutscene_sprite_next)
    inc.b cutscene_sprite_next
    inc.b cutscene_sprite_next
    lda.b cutscene_scratch_2
    sta.b (cutscene_sprite_next)
    inc.b cutscene_sprite_next
    inc.b cutscene_sprite_next
    sep #$20
    dec.b cutscene_sprites_left
    beq .L6
    dec.b cutscene_pieces_left
    bne .L1
.L6:
    rts

; @routine F0:765D CutscenePiecePlace
; WHAT IT DOES: Works out one sprite of a picture: its place on the screen, tile and attributes.
; HOW: Adds the task's place in whole dots ($3301, $3401) to the piece's. Bit 1 of the mark at $3A01 sets
; the sideways turn of the piece, whose place stays as it is. The byte at $3C00 is added to
; the attributes, for another palette.
; WAITS: no.
; Entry: X is the task's slot, Y the piece's place in the picture at $E7, its x at $E0. Exit: the next
; piece's place; the sprite at $E0 to $E3.
    %cut_at($F0765D, $F075E9)
CutscenePiecePlace:
    lda.b cutscene_scratch_1
    clc
    adc.w cutscene_task_x+1,x
    sta.b cutscene_scratch_1
    iny
    lda.b (cutscene_source),y
    clc
    adc.w cutscene_task_y+1,x
    sta.b cutscene_scratch_1+1
    iny
    lda.b (cutscene_source),y
    sta.b cutscene_scratch_2
    iny
    lda.w cutscene_task_state+1,x
    bit.b #$02
    beq .L1
    lda.b (cutscene_source),y
    ora.b #$40
    bra .L2
.L1:
    lda.b (cutscene_source),y
.L2:
    clc
    adc.w cutscene_task_look,x
    sta.b cutscene_scratch_3
    iny
    rts

; @routine F0:768B CutsceneSizeBitsAsCode
; WHAT IT DOES: Nothing in the game: these are the four bytes $80 $20 $08 $02 that CutscenePictureDraw
; reads as size bits. Read as code, the first two are a jump.
; HOW: The jump leads to the dead routine at F0:76AD.
; WAITS: no.
; Entry: as CutscenePicturesStepOld. Exit: nothing.
    %cut_at($F0768B, $F07617)
CutsceneSizeBitsAsCode:
    bra CutscenePicturesStepOld

; @routine F0:768F CutsceneSpritesHideRest
; WHAT IT DOES: Hides the sprites that no task used this frame.
; HOW: From the end of the list down, as many as are left at $21, to x 1, y $E0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F0768F, $F0761B)
CutsceneSpritesHideRest:
    ldy.b cutscene_sprites_left
    beq .L2
    ldx.w #$01FC
    lda.w #$E001
.L1:
    sta.w cutscene_sprites,x
    dex
    dex
    dex
    dex
    dey
    bne .L1
.L2:
    rts

; @routine F0:76A4 CutscenePicturesStepOldDoor
; WHAT IT DOES: A second copy of CutscenePicturesStep, which nothing calls.
; HOW: Loads the task's slot and its list's address and runs on into the copy's second part.
; WAITS: no.
; Entry: the task at $1D. Exit: nothing.
    %cut_at($F076A4, $F07630)
CutscenePicturesStepOldDoor:
    ldx.b cutscene_task_now
    ldy.b zero_word
    rep #$20
    lda.w cutscene_task_list,x

; @routine F0:76AD CutscenePicturesStepOld
; WHAT IT DOES: The second part of the unused copy: moves a task's list of pictures on by a frame.
; HOW: Stores the list's address at $EB and steps the list. Come to with an 8-bit A it stores the
; address's low byte alone; with a 16-bit A all of it, which is what the code before it does.
; WAITS: no.
; Entry: A is the list's address, X the task's slot. Exit: nothing.
    %cut_at($F076AD, $F07639)
CutscenePicturesStepOld:
    sta.b cutscene_target
    sep #$20
.L1:
    lda.w task_list_frames,x
    cmp.b #$FE
    beq .L4
    cmp.b #$FF
    bne .L2
    stz.w cutscene_task_list_place,x
    jsr.w CutscenePicturesFrames
    bra .L1
.L2:
    lda.w task_list_frames,x
    bne .L3
    lda.w cutscene_task_list_place,x
    clc
    adc.b #$03
    sta.w cutscene_task_list_place,x
    jsr.w CutscenePicturesFrames
    bra .L1
.L3:
    dec.w task_list_frames,x
.L4:
    rts

; @routine F0:76DB CutscenePictureTask
; WHAT IT DOES: The plain task of something that moves and shows its pictures: the title's sprite texts,
; the march's snowflakes, the flashes along the crack.
; HOW: Goes to the part for the task's state.
; WAITS: no.
; Entry: A is twice the task's state. Exit: true to go on, false when it is over.
    %cut_at($F076DB, $F07667)
CutscenePictureTask:
    tax
    jmp.w (CutscenePictureStateTable,x)

; @routine F0:76E3 CutscenePictureTaskBegin
; WHAT IT DOES: The task's first call: starts its pictures, then does the first frame.
; HOW: Counts the state up and runs on into the next part.
; WAITS: no.
; Entry: the task at $1D. Exit: as CutscenePictureTaskRun.
    %cut_at($F076E3, $F0766F)
CutscenePictureTaskBegin:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    jsr.w CutscenePicturesBegin

; @routine F0:76EB CutscenePictureTaskRun
; WHAT IT DOES: Moves the task by its speed and draws it, until all such tasks are told to end.
; HOW: Places ($3300, $3400) and speeds ($3700, $3800) are in parts of 256 of a dot. Bit 6 of $33 is
; the sign to end.
; WAITS: no.
; Entry: the task at $1D. Exit: true to go on, false when the task is over.
    %cut_at($F076EB, $F07677)
CutscenePictureTaskRun:
    lda.b cutscene_task_signals
    bit.b #$40
    bne .L1
    ldx.b cutscene_task_now
    rep #$21
    lda.w cutscene_task_x,x
    adc.w cutscene_task_speed_x,x
    sta.w cutscene_task_x,x
    lda.w cutscene_task_y,x
    clc
    adc.w cutscene_task_speed_y,x
    sta.w cutscene_task_y,x
    sep #$20
    jsr.w CutsceneTaskDraw
    sec
    rts
.L1:
    clc
    rts

; The jump table of CutscenePictureTask.
    %cut_at($F076DF, $F0766B)
CutscenePictureStateTable:
    dw lo16(CutscenePictureTaskBegin)
    dw lo16(CutscenePictureTaskRun)
