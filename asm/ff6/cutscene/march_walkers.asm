; The march's moving things: the three walkers, the snow, the ground and a flickering row of colours.

; @routine F0:5A92 CutsceneWalkerDriftTask
; WHAT IT DOES: The task that moves one walker up the screen at the scene's start.
; HOW: Jumps by its state. The walker's number is at $3901 of the task.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F05A92, $F05A46)
CutsceneWalkerDriftTask:
    tax
    jmp.w (CutsceneWalkerDriftStateTable,x)

; @routine F0:5A9C CutsceneWalkerDriftStart
; WHAT IT DOES: First frame of the drift: takes the walker's height on the screen as it is.
; HOW: The height with a fraction of 0 below it. Goes to the next state and runs on into it.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05A9C, $F05A50)
CutsceneWalkerDriftStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    tdc
    lda.w cutscene_task_work+1,x
    tay
    lda.w march_walker_y,y
    sta.w cutscene_task_y+1,x
    stz.w cutscene_task_y,x

; @routine F0:5AAF CutsceneWalkerDriftWait
; WHAT IT DOES: Counts the frames until the walker sets off.
; HOW: When they are over the count becomes the length of the drift and the next state is due.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05AAF, $F05A63)
CutsceneWalkerDriftWait:
    ldx.b cutscene_task_now
    lda.w cutscene_task_wait,x
    bne .L1
    inc.w cutscene_task_state,x
    lda.w cutscene_task_work,x
    sta.w cutscene_task_wait,x
    sec
    rts
.L1:
    dec.w cutscene_task_wait,x
    sec
    rts

; @routine F0:5AC6 CutsceneWalkerDriftStep
; WHAT IT DOES: Moves the walker by its speed, a frame at a time, until the drift's length is used up.
; HOW: Height and speed in 256ths of a line; the whole lines go to $3C, where the walker's pieces read them.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F05AC6, $F05A7A)
CutsceneWalkerDriftStep:
    ldx.b cutscene_task_now
    lda.w cutscene_task_wait,x
    beq .L1
    rep #$20
    lda.w cutscene_task_y,x
    clc
    adc.w cutscene_task_speed_y,x
    sta.w cutscene_task_y,x
    sep #$20
    tdc
    lda.w cutscene_task_work+1,x
    tay
    lda.w cutscene_task_y+1,x
    sta.w march_walker_y,y
    dec.w cutscene_task_wait,x
    sec
    rts
.L1:
    clc
    rts

; @routine F0:5AED CutsceneGroundTask
; WHAT IT DOES: The task that moves the ground and, much slower, the layer behind it.
; HOW: The ground's centre and layer 1's scroll go back a line every fourth frame, layer 2's scroll goes on
; a line every 64th.
; WAITS: no.
; Entry: nothing. Exit: true: it never ends by itself.
    %cut_at($F05AED, $F05AA1)
CutsceneGroundTask:
    lda.b cutscene_frame_count
    and.b #$03
    bne .L1
    rep #$20
    dec.b mode7_centre_y
    dec.b cutscene_layer1_scroll_y
    sep #$20
.L1:
    lda.b cutscene_frame_count
    and.b #$3F
    bne .L2
    ldy.b cutscene_layer2_scroll_y
    iny
    sty.b cutscene_layer2_scroll_y
.L2:
    sec
    rts

; @routine F0:5B08 CutsceneWalkerPieces
; WHAT IT DOES: Starts the six sprite tasks that make up one walker.
; HOW: A table gives each piece its list of pictures and its place beside the walker's own, across and down.
; Each task also gets the walker's number and eight times that, the frames its pictures run ahead.
; WAITS: no.
; Entry: the walker's number. Exit: nothing.
    %cut_at($F05B08, $F05ABC)
CutsceneWalkerPieces:
    sta.b cutscene_unpack_from+1
    asl a
    asl a
    asl a
    sta.b cutscene_unpack_from
    ldy.b zero_word
.L1:
    phy
    lda.b #$02
    ldy.w #lo16(CutsceneWalkerPieceTask)
    jsr.w CutsceneTaskStart
    lda.b cutscene_unpack_from+1
    sta.w cutscene_task_work,x
    lda.b cutscene_unpack_from
    sta.w cutscene_task_work+1,x
    ply
    rep #$20
    lda.w march_walker_pieces,y
    sta.w cutscene_task_list,x
    sep #$20
    iny
    iny
    lda.w march_walker_pieces,y
    sta.w cutscene_task_speed_x+1,x
    iny
    lda.w march_walker_pieces,y
    sta.w cutscene_task_speed_y+1,x
    iny
    cpy.w #$0018
    bne .L1
    rts

; @routine F0:5CBD CutsceneFlickerStart
; WHAT IT DOES: Starts the task that makes the row of colours at $30E0 flicker.
; HOW: Hands the task list its address. The title scene uses it too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %cut_at($F05CBD, $F05C71)
CutsceneFlickerStart:
    lda.b #$00
    ldy.w #lo16(CutsceneFlickerTask)
    jsr.w CutsceneTaskStart
    rts

; @routine F0:5CC6 CutsceneFlickerTask
; WHAT IT DOES: Shows two sets of colours in turn in the row at $30E0, one each frame.
; HOW: The frame count's lowest bit chooses.
; WAITS: no.
; Entry: nothing. Exit: true: it never ends by itself.
    %cut_at($F05CC6, $F05C7A)
CutsceneFlickerTask:
    lda.b cutscene_frame_count
    and.b #$01
    bne .L1
    ldx.w #$30E0
    ldy.w #ver($7C43,$7C05)
    jsr.w CutscenePaletteCopy
    bra .L2
.L1:
    ldx.w #$30E0
    ldy.w #ver($6498,$6443)
    jsr.w CutscenePaletteCopy
.L2:
    sec
    rts

; @routine F0:5F27 CutsceneSnowTask
; WHAT IT DOES: The task that makes it snow over the march: a new flake every frame, blown down and to the
; right.
; HOW: Each flake is a task that moves and draws itself. The frame count chooses among eight lists of
; pictures; two random bytes give the place, and from the same bytes come the speeds, 1 to 4 dots across
; and 1 to 17 down a frame. No flake is added while 119 tasks or more are running.
; WAITS: no.
; Entry: nothing. Exit: true: it never ends by itself.
    %cut_at($F05F27, $F05ED2)
CutsceneSnowTask:
    lda.b cutscene_task_count
    cmp.b #$77
    bcs .L1
    lda.b #$40
    trb.b cutscene_task_signals
    lda.b #$00
    ldy.w #lo16(CutscenePictureTask)
    jsr.w CutsceneTaskStart
    tdc
    lda.b cutscene_frame_count
    and.b #$07
    asl a
    tay
    rep #$20
    lda.w snowflake_shapes,y
    sta.w cutscene_task_list,x
    sep #$20
    phx
    jsr.w CutsceneRandom
    plx
    sta.w cutscene_task_x+1,x
    and.b #$0F
    inc a
    sta.w cutscene_task_speed_y+1,x
    phx
    jsr.w CutsceneRandom
    plx
    sta.w cutscene_task_y+1,x
    sta.w cutscene_task_speed_y,x
    and.b #$03
    inc a
    sta.w cutscene_task_speed_x+1,x
    sta.w cutscene_task_speed_x,x
.L1:
    sec
    rts

; @routine F0:5F7E CutsceneWalkerPieceTask
; WHAT IT DOES: The task of one of the six pieces a walker is made of.
; HOW: Jumps by its state: start, show.
; WAITS: no.
; Entry: twice the task's state. Exit: true: it never ends by itself.
    %cut_at($F05F7E, $F05F29)
CutsceneWalkerPieceTask:
    tax
    jmp.w (MarchWalkerPieceStateTable,x)

; @routine F0:5F86 CutsceneWalkerPieceStart
; WHAT IT DOES: First frame of a walker's piece: starts its pictures.
; HOW: The first picture stays 8 frames longer for the second walker and 16 for the third, so that the three
; do not walk in step. Runs on into the state that shows it.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05F86, $F05F31)
CutsceneWalkerPieceStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    jsr.w CutscenePicturesBegin
    lda.w cutscene_task_work+1,x
    clc
    adc.w task_list_frames,x
    sta.w task_list_frames,x

; @routine F0:5F98 CutsceneWalkerPieceShow
; WHAT IT DOES: Puts the piece where its walker is now and draws it.
; HOW: Each way the sum of three numbers: what all walkers share ($37 across, always 0, and $38 down, the
; bobbing), the piece's place beside the walker, and the walker's own place ($39 and $3C). The first sum's
; carry goes into the second.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05F98, $F05F43)
CutsceneWalkerPieceShow:
    ldx.b cutscene_task_now
    tdc
    lda.w cutscene_task_work,x
    tay
    lda.b walkers_across
    clc
    adc.w cutscene_task_speed_x+1,x
    tyx
    adc.b march_walker_x,x
    ldx.b cutscene_task_now
    sta.w cutscene_task_x+1,x
    lda.b walkers_down
    clc
    adc.w cutscene_task_speed_y+1,x
    tyx
    adc.b march_walker_y,x
    ldx.b cutscene_task_now
    sta.w cutscene_task_y+1,x
    jsr.w CutsceneTaskDraw
    sec
    rts

; @routine F0:5FC0 CutsceneWalkerBobTask
; WHAT IT DOES: The task that makes the walkers bob up and down as they go.
; HOW: Jumps by its state: start, step.
; WAITS: no.
; Entry: twice the task's state. Exit: true: it never ends by itself.
    %cut_at($F05FC0, $F05F6B)
CutsceneWalkerBobTask:
    tax
    jmp.w (MarchWalkerBobStateTable,x)

; @routine F0:5FC8 CutsceneWalkerBobStart
; WHAT IT DOES: First frame of the bobbing: takes its list from the first entry on.
; HOW: The list is pairs of a height in lines and the frames it stays, with $FF for frames at its end. The
; first height stays 8 frames the first time. Runs on into the next state.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05FC8, $F05F73)
CutsceneWalkerBobStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    rep #$20
    lda.w #ver($6027,$5FD2)
    sta.w cutscene_task_list,x
    sep #$20
    lda.b #$08
    sta.w task_list_frames,x
    stz.w cutscene_task_list_place,x

; @routine F0:5FDF CutsceneWalkerBobStep
; WHAT IT DOES: Each frame of the bobbing: sets how far down all three walkers are moved.
; HOW: Moves the list on by a frame and puts the height it is at into $38, which the walkers' pieces add.
; WAITS: no.
; Entry: the task in $1D. Exit: true, to go on.
    %cut_at($F05FDF, $F05F8A)
CutsceneWalkerBobStep:
    ldx.b cutscene_task_now
    jsr.w CutsceneWalkerBobNext
    tdc
    lda.w cutscene_task_list_place,x
    tay
    lda.b (cutscene_target),y
    sta.b walkers_down
    sec
    rts

; @routine F0:5FEF CutsceneWalkerBobNext
; WHAT IT DOES: Moves the list of heights on by a frame.
; HOW: The frames left are at $3B01, the place in the list at $3B00. $FF frames start the list over, 0 takes
; the next pair, and either is looked at again at once; anything else counts down.
; WAITS: no.
; Entry: the task, the list's address at $3500. Exit: nothing; the list's address at $EB.
    %cut_at($F05FEF, $F05F9A)
CutsceneWalkerBobNext:
    rep #$20
    lda.w cutscene_task_list,x
    sta.b cutscene_target
    sep #$20
.L1:
    lda.w task_list_frames,x
    cmp.b #$FF
    bne .L2
    stz.w cutscene_task_list_place,x
    jsr.w CutsceneWalkerBobFrames
    bra .L1
.L2:
    lda.w task_list_frames,x
    bne .L3
    inc.w cutscene_task_list_place,x
    inc.w cutscene_task_list_place,x
    jsr.w CutsceneWalkerBobFrames
    bra .L1
.L3:
    dec.w task_list_frames,x
    rts

; @routine F0:601B CutsceneWalkerBobFrames
; WHAT IT DOES: Loads the frames the present height stays.
; HOW: The second byte of the pair the list is at goes to $3B01.
; WAITS: no.
; Entry: the task, the list's address at $EB. Exit: nothing.
    %cut_at($F0601B, $F05FC6)
CutsceneWalkerBobFrames:
    tdc
    lda.w cutscene_task_list_place,x
    tay
    iny
    lda.b (cutscene_target),y
    sta.w task_list_frames,x
    rts

; The jump table of CutsceneWalkerDriftTask.
    %cut_at($F05A96, $F05A4A)
CutsceneWalkerDriftStateTable:
    dw lo16(CutsceneWalkerDriftStart)
    dw lo16(CutsceneWalkerDriftWait)
    dw lo16(CutsceneWalkerDriftStep)

; The jump table of CutsceneWalkerPieceTask.
    %cut_at($F05F82, $F05F2D)
MarchWalkerPieceStateTable:
    dw lo16(CutsceneWalkerPieceStart)
    dw lo16(CutsceneWalkerPieceShow)

; The jump table of CutsceneWalkerBobTask.
    %cut_at($F05FC4, $F05F6F)
MarchWalkerBobStateTable:
    dw lo16(CutsceneWalkerBobStart)
    dw lo16(CutsceneWalkerBobStep)
