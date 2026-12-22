; The credits shown over the march: which page is due, and writing it into the text layer's map.

; @routine F0:5CE2 CutsceneCreditsTask
; WHAT IT DOES: The task that shows the credits, page after page.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F05CE2, $F05C96)
CutsceneCreditsTask:
    tax
    jmp.w (CutsceneCreditsStateTable,x)

; @routine F0:5CEA CutsceneCreditsStart
; WHAT IT DOES: First frame of the credits: takes up the list of pages.
; HOW: The list has an address and a number of frames for each entry, $FE at its end. Goes to the next state
; and runs on into it.
; WAITS: no.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F05CEA, $F05C9E)
CutsceneCreditsStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    rep #$20
    lda.w #ver($5D47,$5CFB)
    sta.w cutscene_task_list,x
    sep #$20
    jsr.w CutscenePicturesBegin

; @routine F0:5CFC CutsceneCreditsStep
; WHAT IT DOES: Shows the credits' page of the moment and fades it in and out.
; HOW: When an entry has one frame left the colours start to fade in, when it has 32 left they start to fade
; to black. The pages come in threes: a heading for one frame, the names for 139 frames, and an empty page
; for 94 that wipes the map while the colours are dark. The page is written into the map anew each frame.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false once the list is at its end.
    %cut_at($F05CFC, $F05CB0)
CutsceneCreditsStep:
    ldx.b cutscene_task_now
    lda.w task_list_frames,x
    cmp.b #$01
    bne .L1
    ldx.w #$3000
    ldy.w #ver($6400,$63AB)
    lda.b #$01
    jsr.w CutsceneFadeStart
.L1:
    ldx.b cutscene_task_now
    lda.w task_list_frames,x
    cmp.b #$20
    bne .L2
    ldx.w #$3000
    ldy.w #ver($7465,$73F1)
    lda.b #$01
    jsr.w CutsceneFadeStart
.L2:
    ldx.b cutscene_task_now
    lda.w task_list_frames,x
    cmp.b #$FE
    beq .L3
    jsr.w CutscenePicturesStep
    sep #$10
    lda.w cutscene_task_list_place,x
    tay
    rep #$20
    lda.b (cutscene_target),y
    sta.b cutscene_source
    rep #$10
    sep #$20
    jsr.w CutsceneCreditsWritePage
    sec
    rts
.L3:
    clc
    rts

; @routine F0:5E8B CutsceneCreditsWritePage
; WHAT IT DOES: Writes a page of credits into the text layer's map.
; HOW: The page's first word is where it goes, the next byte the attributes, the one after the set of
; offsets for the lines; the rest are tiles up to a 0. $FE goes on two rows down, $FF one row, both at the
; column the row began in.
; WAITS: no.
; Entry: the page's address at $E7. Exit: nothing.
    %cut_at($F05E8B, $F05E36)
CutsceneCreditsWritePage:
    ldx.b zero_word
    txy
    rep #$20
    lda.b (cutscene_source)
    sta.b cutscene_target
    inc.b cutscene_source
    inc.b cutscene_source
    sep #$20
    lda.b (cutscene_source),y
    sta.b credits_attributes
    iny
    tdc
    lda.b (cutscene_source),y
    iny
    jsr.w CutsceneCreditsCentre
.L1:
    lda.b (cutscene_source),y
    beq .L2
    cmp.b #$FE
    beq .L3
    cmp.b #$FF
    beq .L4
    phy
    txy
    sta.b (cutscene_target),y
    inx
    txy
    lda.b credits_attributes
    sta.b (cutscene_target),y
    inx
    ply
    iny
    bra .L1
.L2:
    rts
.L3:
    rep #$21
    lda.w #$0080
    sta.b cutscene_scratch_1
    bra .L5
.L4:
    rep #$21
    lda.w #$0040
    sta.b cutscene_scratch_1
.L5:
    lda.b cutscene_target
    adc.b cutscene_scratch_1
    sta.b cutscene_target
    sep #$20
    tdc
    tax
    iny
    bra .L1

; @routine F0:5EDF CutsceneCreditsCentre
; WHAT IT DOES: Moves each of four text lines half a letter to the side or not, so that they stand in the
; middle.
; HOW: A table of eight sets of four offsets, 0 or 4. Turned over they go into the list of the transfer
; that scrolls layer 3 line by line, as the scroll of each part.
; WAITS: no.
; Entry: the set's number in the low byte; the high byte counts too and is 0. Exit: nothing.
    %cut_at($F05EDF, $F05E8A)
CutsceneCreditsCentre:
    phx
    phy
    asl a
    asl a
    tax
    lda.w credits_line_offsets,x
    eor.b #$FF
    sta.w credits_scroll_table+1
    lda.w credits_line_offsets+1,x
    eor.b #$FF
    sta.w credits_scroll_table+4
    lda.w credits_line_offsets+2,x
    eor.b #$FF
    sta.w credits_scroll_table+7
    lda.w credits_line_offsets+3,x
    eor.b #$FF
    sta.w credits_scroll_table+10
    ply
    plx
    rts

; The jump table of CutsceneCreditsTask.
    %cut_at($F05CE6, $F05C9A)
CutsceneCreditsStateTable:
    dw lo16(CutsceneCreditsStart)
    dw lo16(CutsceneCreditsStep)
