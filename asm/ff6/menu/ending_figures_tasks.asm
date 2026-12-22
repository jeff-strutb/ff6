; Tasks of the figures in the ending's cast scenes: hopping, walking, and coming one by one.

; @routine C3:E49F EndingGogoColoursTask
; WHAT IT DOES: Task: lets the figure of Gogo's scene come out of the black and go back.
; HOW: Jump table of four states: wait, fade in, wait, fade out.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3E49F, $C3F3D9)
EndingGogoColoursTask:
    tax
    jmp.w (EndingGogoColoursStateTable,x)

; @routine C3:E4AB EndingGogoColoursWait
; WHAT IT DOES: First and third state: a wait.
; HOW: Counts the byte at $3349 down; the frame that finds it 0 goes to the next state.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3E4AB, $C3F3E5)
EndingGogoColoursWait:
    ldx.b menu_task_slot
    lda.w menu_task_counter,x
    bne .L1
    inc.w menu_task_state,x
.L1:
    dec.w menu_task_counter,x
    sec
    rts

; @routine C3:E4BA EndingGogoColoursIn
; WHAT IT DOES: Second state: starts the fade in; 60 frames to the fade out.
; HOW: One step every frame.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3E4BA, $C3F3F4)
EndingGogoColoursIn:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$01
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($957C,$9574)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    plb
    ldx.b menu_task_slot
    lda.b #$3C
    sta.w menu_task_counter,x
    inc.w menu_task_state,x
    sec
    rts

; @routine C3:E4DF EndingGogoColoursOut
; WHAT IT DOES: Last state: starts the fade to black, and the task ends.
; HOW: One step every frame.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3E4DF, $C3F419)
EndingGogoColoursOut:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$01
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    plb
    clc
    rts

; @routine C3:EAFC EndingSmallFigureTask
; WHAT IT DOES: Task: a small figure of Mog's or Umaro's scene.
; HOW: Jump table of eight states: the first five are for Mog's scene, the last three for
; Umaro's.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3EAFC, $C3FA36)
EndingSmallFigureTask:
    tax
    jmp.w (EndingSmallFigureStateTable,x)

; @routine C3:EB10 EndingSmallFigureBegin
; WHAT IT DOES: First state in Mog's scene: the figure stands for 360 frames, 100 down.
; HOW: Sets its pictures, lets it move with the first layer, and goes on as the second state.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3EB10, $C3FA4A)
EndingSmallFigureBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($F458,$F408)
    sta.w menu_task_animation,x
    lda.w #$0168
    sta.w menu_task_counter,x
    sep #$20
    lda.b #$64
    sta.w menu_task_down,x
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    jsr.w EndingFigureWithLayer
    jsr.w MenuPicturesBegin

; @routine C3:EB35 EndingSmallFigureBeforeHop
; WHAT IT DOES: Second state: when the time is over, takes the picture for the hop.
; HOW: The hop takes 16 frames. Only the low byte of the count is set; the high one is 0 by then.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EB35, $C3FA6F)
EndingSmallFigureBeforeHop:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($F47C,$F42C)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    lda.b #$10
    sta.w menu_task_counter,x
    jsr.w MenuPicturesBegin
.L1:
    jsr.w EndingTaskCountDown
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:EB5E EndingSmallFigureHop
; WHAT IT DOES: Third state: the hop, up and down again.
; HOW: The step of the hop is counted at $35C9. When the time is over the next state begins with
; 60 frames; this frame still moves by one more step.
; WAITS: no.
; Entry: the task at $2D; A's high byte as the caller has it. Exit: true: the task goes on.
    %at($C3EB5E, $C3FA98)
EndingSmallFigureHop:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    inc.w menu_task_state,x
    lda.b #$3C
    sta.w menu_task_counter,x
.L1:
    jsr.w EndingTaskCountDown
    jsr.w EndingSmallFigureHopStep
    jsr.w EndingDriftStep
    inc.w menu_task_own,x
    sec
    rts

; @routine C3:EB7B EndingSmallFigureBeforeWalk
; WHAT IT DOES: Fourth state: when the time is over, the figure walks off.
; HOW: The walk's start goes to the next state; its count of 300 frames is not looked at there.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EB7B, $C3FAB5)
EndingSmallFigureBeforeWalk:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    jsr.w EndingSmallFigureSetWalking
    rep #$20
    lda.w #$012C
    sta.w menu_task_counter,x
    sep #$20
.L1:
    jsr.w EndingTaskCountDown
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:EB97 EndingSmallFigureWalk
; WHAT IT DOES: Fifth state: the figure walks until the scene ends.
; HOW: Nothing but the common step.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EB97, $C3FAD1)
EndingSmallFigureWalk:
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:EB9C EndingSmallFigureWalkIn
; WHAT IT DOES: Sixth state, the first in Umaro's scene: the figure begins to walk at once, 112
; down.
; HOW: Lets it move with the first layer and goes on as the next state.
; WAITS: no.
; Entry: the task at $2D, with the frames to walk at $3349. Exit: as the next state.
    %at($C3EB9C, $C3FAD6)
EndingSmallFigureWalkIn:
    ldx.b menu_task_slot
    jsr.w EndingSmallFigureSetWalking
    lda.b #$70
    sta.w menu_task_down,x
    jsr.w EndingFigureWithLayer

; @routine C3:EBA9 EndingSmallFigureArrive
; WHAT IT DOES: Seventh state: walks until the time is over, then stands.
; HOW: The speed becomes 0 and the pictures those kept at $37C9.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EBA9, $C3FAE3)
EndingSmallFigureArrive:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    inc.w menu_task_state,x
    rep #$20
    stz.w menu_task_speed_across,x
    lda.w menu_task_rest_animation,x
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
.L1:
    jsr.w EndingTaskCountDown
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:EBD0 EndingSmallFigureStand
; WHAT IT DOES: Last state: the figure stands until the scene ends.
; HOW: Nothing but the common step.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EBD0, $C3FB0A)
EndingSmallFigureStand:
    jsr.w EndingDriftStep
    sec
    rts

; @routine C3:EBD5 EndingSmallFigureSetWalking
; WHAT IT DOES: Makes a small figure walk to the right, a quarter of a dot a frame.
; HOW: Next state, the walking pictures, and speed $40.
; WAITS: no.
; Entry: X is the task's slot. Exit: nothing.
    %at($C3EBD5, $C3FB0F)
EndingSmallFigureSetWalking:
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($F473,$F423)
    sta.w menu_task_animation,x
    lda.w #$0040
    sta.w menu_task_speed_across,x
    sep #$20
    lda.b #$CF
    sta.w menu_task_animation_bank,x
    jmp.w MenuPicturesBegin

; @routine C3:EBF0 EndingSmallFigureHopStep
; WHAT IT DOES: Moves a hopping figure up or down by this frame's dots.
; HOW: A table of 16 signed steps, by the count at $35C9. The step passes through $E0, and one
; that goes up is taken off as a positive number. A's high byte is part of the table's index; it
; is 0 here.
; WAITS: no.
; Entry: the task at $2D; A's high byte as the caller has it. Exit: nothing.
    %at($C3EBF0, $C3FB2A)
EndingSmallFigureHopStep:
    ldx.b menu_task_slot
    lda.w menu_task_own,x
    and.b #$0F
    tax
    lda.l ending_hop_steps,x
    sta.b menu_scratch_byte_1
    bmi .L1
    ldx.b menu_task_slot
    lda.w menu_task_down,x
    clc
    adc.b menu_scratch_byte_1
    sta.w menu_task_down,x
    bra .L3
.L1:
    ldx.b menu_task_slot
    lda.w menu_scratch_byte_1
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    sta.w menu_scratch_byte_1
    lda.w menu_task_down,x
    sec
    sbc.b menu_scratch_byte_1
    sta.w menu_task_down,x
.L3:
    rts

; @routine C3:EC48 EndingRelmFiguresTask
; WHAT IT DOES: Task: puts three figures into Relm's scene, one after another.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3EC48, $C3FB82)
EndingRelmFiguresTask:
    tax
    jmp.w (EndingRelmFiguresStateTable,x)

; @routine C3:EC50 EndingRelmFiguresBegin
; WHAT IT DOES: First state: 360 frames until the first figure, at 228 across; three to come.
; HOW: The place goes to $C7, the number to $C9.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3EC50, $C3FB8A)
EndingRelmFiguresBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #$0168
    sta.w menu_task_counter,x
    sep #$20
    lda.b #$E4
    sta.b ending_ground_step
    lda.b #$03
    sta.b ending_ground_sine

; @routine C3:EC67 EndingRelmFiguresRun
; WHAT IT DOES: Second state: a new figure every 8 frames, 104 down, each 4 dots further left.
; HOW: Ends when $C9 has come to 0.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3EC67, $C3FBA1)
EndingRelmFiguresRun:
    lda.b ending_ground_sine
    beq .L2
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    lda.b #$08
    sta.w menu_task_counter,x
    phb
    lda.b #$00
    pha
    plb
    jsr.w EndingRowFigureStart
    lda.b #$68
    sta.l menu_task_down,x
    rep #$20
    lda.w #ver($F5B4,$F564)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b ending_ground_step
    sta.l menu_task_across,x
    plb
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_sine
.L1:
    jsr.w EndingTaskCountDown
    sec
    rts
.L2:
    clc
    rts

; @routine C3:ECAE EndingCyanFiguresTask
; WHAT IT DOES: Task: puts four figures into Cyan's scene, one after another.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3ECAE, $C3FBE8)
EndingCyanFiguresTask:
    tax
    jmp.w (EndingCyanFiguresStateTable,x)

; @routine C3:ECB6 EndingCyanFiguresBegin
; WHAT IT DOES: First state: 360 frames until the first figure, at 200 across; four to come.
; HOW: The place goes to $C7, the number to $C9.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3ECB6, $C3FBF0)
EndingCyanFiguresBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #$0168
    sta.w menu_task_counter,x
    sep #$20
    lda.b #$C8
    sta.b ending_ground_step
    lda.b #$04
    sta.b ending_ground_sine

; @routine C3:ECCD EndingCyanFiguresRun
; WHAT IT DOES: Second state: a new figure every 8 frames, 96 down, each 4 dots further left.
; HOW: Ends when $C9 has come to 0.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3ECCD, $C3FC07)
EndingCyanFiguresRun:
    lda.b ending_ground_sine
    beq .L2
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    bne .L1
    lda.b #$08
    sta.w menu_task_counter,x
    phb
    lda.b #$00
    pha
    plb
    jsr.w EndingRowFigureStart
    lda.b #$60
    sta.l menu_task_down,x
    rep #$20
    lda.w #ver($F5FA,$F5AA)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b ending_ground_step
    sta.l menu_task_across,x
    plb
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_step
    dec.b ending_ground_sine
.L1:
    jsr.w EndingTaskCountDown
    sec
    rts
.L2:
    clc
    rts

; @routine C3:ED14 EndingPlayOnceTask
; WHAT IT DOES: Task: a figure that goes when its list of pictures is at its end.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3ED14, $C3FC4E)
EndingPlayOnceTask:
    tax
    jmp.w (EndingPlayOnceStateTable,x)

; @routine C3:ED1C EndingPlayOnceBegin
; WHAT IT DOES: First state: starts the pictures and lets the figure move with the first layer.
; HOW: Next state, and on into it at once.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3ED1C, $C3FC56)
EndingPlayOnceBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_look,x
    jsr.w MenuPicturesBegin

; @routine C3:ED29 EndingPlayOnceRun
; WHAT IT DOES: Second state: draws until the picture that would stay for good is reached.
; HOW: That picture has $FE for its frames.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3ED29, $C3FC63)
EndingPlayOnceRun:
    ldx.b menu_task_slot
    lda.w menu_task_step_frames,x
    cmp.b #$FE
    beq .L1
    jsr.w EndingDriftStep
    sec
    rts
.L1:
    clc
    rts

; @routine C3:ED39 EndingEdgarFigureTask
; WHAT IT DOES: Task: the figure that comes into Edgar and Sabin's scene from the left.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3ED39, $C3FC73)
EndingEdgarFigureTask:
    tax
    jmp.w (EndingEdgarFigureStateTable,x)

; @routine C3:ED41 EndingEdgarFigureBegin
; WHAT IT DOES: First state: at 16 across and 100 down, half a dot to the right each frame, for
; 200 frames.
; HOW: Its pictures are in bank $D8. Goes on as the second state.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3ED41, $C3FC7B)
EndingEdgarFigureBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($EC93,$ED1D)
    sta.w menu_task_animation,x
    lda.w #$0080
    sta.w menu_task_speed_across,x
    sep #$20
    lda.b #$C8
    sta.w menu_task_counter,x
    lda.b #$D8
    sta.w menu_task_animation_bank,x
    lda.b #$10
    sta.w menu_task_across,x
    lda.b #$64
    sta.w menu_task_down,x
    jsr.w MenuPicturesBegin

; @routine C3:ED6D EndingEdgarFigureRun
; WHAT IT DOES: Second state: moves and draws; when the time is over the figure stops.
; HOW: The low byte of the speed becomes 0. The count goes on round from 0 to 255, which does no
; harm.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3ED6D, $C3FCA7)
EndingEdgarFigureRun:
    ldx.b menu_task_slot
    lda.w menu_task_counter,x
    bne .L1
    stz.w menu_task_speed_across,x
.L1:
    dec.w menu_task_counter,x
    jsr.w EndingDriftStep
    sec
    rts

; The jump table of EndingGogoColoursTask.
    %at($C3E4A3, $C3F3DD)
EndingGogoColoursStateTable:
    dw lo16(EndingGogoColoursWait)
    dw lo16(EndingGogoColoursIn)
    dw lo16(EndingGogoColoursWait)
    dw lo16(EndingGogoColoursOut)

; The jump table of EndingSmallFigureTask.
    %at($C3EB00, $C3FA3A)
EndingSmallFigureStateTable:
    dw lo16(EndingSmallFigureBegin)
    dw lo16(EndingSmallFigureBeforeHop)
    dw lo16(EndingSmallFigureHop)
    dw lo16(EndingSmallFigureBeforeWalk)
    dw lo16(EndingSmallFigureWalk)
    dw lo16(EndingSmallFigureWalkIn)
    dw lo16(EndingSmallFigureArrive)
    dw lo16(EndingSmallFigureStand)

; The jump table of EndingRelmFiguresTask.
    %at($C3EC4C, $C3FB86)
EndingRelmFiguresStateTable:
    dw lo16(EndingRelmFiguresBegin)
    dw lo16(EndingRelmFiguresRun)

; The jump table of EndingCyanFiguresTask.
    %at($C3ECB2, $C3FBEC)
EndingCyanFiguresStateTable:
    dw lo16(EndingCyanFiguresBegin)
    dw lo16(EndingCyanFiguresRun)

; The jump table of EndingPlayOnceTask.
    %at($C3ED18, $C3FC52)
EndingPlayOnceStateTable:
    dw lo16(EndingPlayOnceBegin)
    dw lo16(EndingPlayOnceRun)

; The jump table of EndingEdgarFigureTask.
    %at($C3ED3D, $C3FC77)
EndingEdgarFigureStateTable:
    dw lo16(EndingEdgarFigureBegin)
    dw lo16(EndingEdgarFigureRun)
