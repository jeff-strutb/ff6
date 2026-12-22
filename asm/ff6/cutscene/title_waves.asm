; The title's moving layers: clouds rolled out line by line, two waving layers and the logo that grows.

; @routine F0:53C5 CutsceneWaveSideTask
; WHAT IT DOES: The task that waves layer 2 from side to side. In the Japanese version it is the one that
; sends a piece of the title's map instead.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state, and the carry, 0 as the task list calls it. Exit: true while it goes
; on, false when it is over.
    %cut_at($F053C5, $F05323)
CutsceneWaveSideTask:
    tax
    jmp.w (CutsceneWaveSideStateTable,x)

; @routine F0:53CD CutsceneWaveSideStart
; WHAT IT DOES: First frame of the wave: starts it at angle 0. In the Japanese version: prepares 32 cells of
; the title's map and has the vertical blank send them.
; HOW: Goes to the next state and runs on into it. The Japanese cells come from the unpacked graphics at
; $7F:8CA0, moved to their tiles and colours by $0780, and the length sent starts at one cell. The first
; addition takes the carry of the call, which the task list leaves at 0; in all others it is 0.
; WAITS: for a line's end, in the US version, as the next state does.
; Entry: the task in $1D; the carry. Exit: as the next state.
    %cut_at($F053CD, $F0532B)
CutsceneWaveSideStart:
    ldx.b cutscene_task_now
if !JP == 0
    inc.w cutscene_task_state,x
    stz.w cutscene_task_speed_x+1,x
else
    inc.w cutscene_task_state,x
    rep #$20
    tdc
    tax
.J1:
    lda.l title_revealed_source,x
    adc.w #$0780
    sta.w title_revealed_cells,x
    inx
    inx
    cpx.w #$0040
    bne .J1
    ldx.b cutscene_task_now
    lda.w #$0002
    sta.w cutscene_task_work,x
    sep #$20
    ldy.w #$05A0
    sty.b cutscene_send_vram
    lda.b #$7E
    sta.b cutscene_send_from+2
    ldy.w #$4780
    sty.b cutscene_send_from
endif

if !JP
; @routine_jp F0:535D CutsceneMapRevealStep
; WHAT IT DOES: Shows a piece of the title's map from left to right.
; HOW: The length that the vertical blank sends grows by a cell, two bytes, each frame until it is the whole
; row of 32.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F0535D, $F0535D)
CutsceneMapRevealStep:
    ldx.b cutscene_task_now
    rep #$20
    lda.w cutscene_task_work,x
    cmp.w #$0040
    beq .J1
    sta.b cutscene_send_size
    inc.w cutscene_task_work,x
    inc.w cutscene_task_work,x
    sep #$20
    sec
    rts
.J1:
    sep #$20
    clc
    rts
endif

if !JP
; @routine_jp F0:5379 CutsceneWaveSideTaskJp
; WHAT IT DOES: The task that waves layer 2 from side to side.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F05379, $F05379)
CutsceneWaveSideTaskJp:
    tax
    jmp.w (CutsceneWaveSideStateJpTable,x)
endif

if !JP
; @routine_jp F0:5381 CutsceneWaveSideStartJp
; WHAT IT DOES: First frame of the wave: starts it at angle 0.
; HOW: Goes to the next state and runs on into it.
; WAITS: for a line's end, as the next state does.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F05381, $F05381)
CutsceneWaveSideStartJp:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    stz.w cutscene_task_speed_x+1,x
endif

; @routine F0:53D5 CutsceneWaveSideStep
; WHAT IT DOES: Waves layer 2 from side to side, up to four dots each way.
; HOW: Each of the 48 lines is moved by the sine of its angle, four units on from the line above; the whole
; wave turns by one unit a frame.
; WAITS: for a line's end before each product.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F053D5, $F05389)
CutsceneWaveSideStep:
    lda.b cutscene_task_signals
    bmi .L3
    ldx.b cutscene_task_now
    tdc
    tay
    stz.w cutscene_task_speed_y+1,x
.L1:
    ldx.b cutscene_task_now
    lda.w cutscene_task_speed_x+1,x
    clc
    adc.w cutscene_task_speed_y+1,x
    jsr.w CutsceneSine
    pha
.L2:
    lda.l HVBJOY
    and.b #$40
    beq .L2
    lda.b #$08
    sta.l M7A
    tdc
    sta.l M7A
    pla
    sta.l M7B
    sta.l M7B
    ldx.b cutscene_task_now
    rep #$20
    lda.l MPYM
    sta.w cutscene_layer2_lines+256,y
    sep #$20
    ldx.b cutscene_task_now
    lda.w cutscene_task_speed_y+1,x
    clc
    adc.b #$04
    sta.w cutscene_task_speed_y+1,x
    iny
    iny
    iny
    iny
    cpy.w #$00C0
    bne .L1
    inc.w cutscene_task_speed_x+1,x
    sec
    rts
.L3:
    clc
    rts

; @routine F0:5431 CutsceneWaveSlantTask
; WHAT IT DOES: The task that waves layer 3 across and down at once.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F05431, $F053E5)
CutsceneWaveSlantTask:
    tax
    jmp.w (CutsceneWaveSlantStateTable,x)

; @routine F0:5439 CutsceneWaveSlantStart
; WHAT IT DOES: First frame of layer 3's wave.
; HOW: Goes to the next state and runs on into it. It clears $3900 of the task, which nothing here reads;
; the wave's angle at $3701 is not set and is 0 from the clearing of the task list.
; WAITS: for a line's end, as the next state does.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F05439, $F053ED)
CutsceneWaveSlantStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    stz.w cutscene_task_work,x

; @routine F0:5441 CutsceneWaveSlantStep
; WHAT IT DOES: Waves layer 3 across and down at once, up to five dots each way.
; HOW: As layer 2's wave, a little higher, 16 units ahead of it, and the same offset for both directions.
; WAITS: for a line's end before each product.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F05441, $F053F5)
CutsceneWaveSlantStep:
    lda.b cutscene_task_signals
    bmi .L3
    ldx.b cutscene_task_now
    tdc
    tay
    lda.b #$10
    sta.w cutscene_task_speed_y+1,x
.L1:
    ldx.b cutscene_task_now
    lda.w cutscene_task_speed_x+1,x
    clc
    adc.w cutscene_task_speed_y+1,x
    jsr.w CutsceneSine
    pha
.L2:
    lda.l HVBJOY
    and.b #$40
    beq .L2
    lda.b #$0A
    sta.l M7A
    tdc
    sta.l M7A
    pla
    sta.l M7B
    sta.l M7B
    ldx.b cutscene_task_now
    rep #$20
    lda.l MPYM
    sta.w cutscene_layer3_lines+256,y
    sta.w cutscene_layer3_lines+258,y
    sep #$20
    ldx.b cutscene_task_now
    lda.w cutscene_task_speed_y+1,x
    clc
    adc.b #$04
    sta.w cutscene_task_speed_y+1,x
    iny
    iny
    iny
    iny
    cpy.w #$00C0
    bne .L1
    inc.w cutscene_task_speed_x+1,x
    sec
    rts
.L3:
    clc
    rts

; @routine F0:54A5 CutsceneSine
; WHAT IT DOES: Looks up the sine of an angle.
; HOW: The table in bank C2, 256 signed bytes to a turn. The index's high byte is the zero at $00.
; WAITS: no.
; Entry: the angle. Exit: the sine.
    %cut_at($F054A5, $F05459)
CutsceneSine:
    xba
    lda.b zero_word
    xba
    tax
    lda.l sine_table,x
    rts

; @routine F0:54AF CutsceneLogoGrowTask
; WHAT IT DOES: The task that lets the logo grow up from its foot.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F054AF, $F05463)
CutsceneLogoGrowTask:
    tax
    jmp.w (CutsceneLogoGrowStateTable,x)

; @routine F0:54B7 CutsceneLogoGrowStart
; WHAT IT DOES: First frame of the logo: one line high.
; HOW: Goes to the next state and runs on into it.
; WAITS: no.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F054B7, $F0546B)
CutsceneLogoGrowStart:
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x
    lda.b #$01
    sta.w cutscene_task_work,x

; @routine F0:54C1 CutsceneLogoGrowStep
; WHAT IT DOES: Makes the logo a line higher every other frame, up to its full height.
; HOW: Full height is 64 lines, 42 in the Japanese version; the last one is not drawn, as it would differ
; from the one before by a line only.
; WAITS: no.
; Entry: the task in $1D. Exit: true while it goes on, false when it is over.
    %cut_at($F054C1, $F05475)
CutsceneLogoGrowStep:
    lda.b cutscene_frame_count
    and.b #$01
    beq .L1
    ldx.b cutscene_task_now
    lda.w cutscene_task_work,x
if !JP == 0
    cmp.b #$40
else
    cmp.b #$2A
endif
    beq .L2
if !JP == 0
    jsr.w CutsceneLogoPress
else
    jsr.w CutsceneLogoPressJp
endif
    inc.w cutscene_task_work,x
.L1:
    sec
    rts
.L2:
    clc
    rts

if !JP
; @routine_jp F0:548E CutsceneLogoPressJp
; WHAT IT DOES: Draws the Japanese logo pressed to its height of the moment.
; HOW: Fills the down scroll of 40 lines, from the foot up: lines above the height show an empty part of the
; map, the others skip as many picture lines as it takes. The step is 42 lines over the height, from the
; divider.
; WAITS: no.
; Entry: the task, whose height is at $3900. Exit: nothing.
    %cut_at($F0548E, $F0548E)
CutsceneLogoPressJp:
    lda.b #$2A
    sta.l WRDIVH
    tdc
    sta.l WRDIVL
    lda.w cutscene_task_work,x
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    stz.b cutscene_scratch_6+1
    ldy.w #$00A0
    stz.b cutscene_scratch_2
    stz.b cutscene_source+2
    stz.b logo_picture_line
    lda.l RDDIVH
    sta.b cutscene_source+1
    lda.l RDDIVL
    sta.b cutscene_source
.J1:
    lda.w cutscene_task_work,x
    cmp.b cutscene_scratch_2
    bcc .J2
    bra .J3
.J2:
    rep #$20
    lda.w #$0100
    bra .J4
.J3:
    tdc
    lda.b logo_picture_line
    sec
    sbc.b cutscene_scratch_2
    rep #$20
    eor.w #$FFFF
    inc a
.J4:
    sta.w cutscene_layer1_lines+250,y
    lda.b cutscene_source
    clc
    adc.b cutscene_source+2
    sta.b cutscene_source+2
    sep #$20
    inc.b cutscene_scratch_2
    dey
    dey
    dey
    dey
    bne .J1
    rts
endif

if !JP == 0
; @routine F0:54DA CutsceneLogoPress
; WHAT IT DOES: Draws the US logo pressed to its height of the moment.
; HOW: Fills the down scroll of 63 lines, from the foot up: lines above the height show an empty part of the
; map, the others skip as many picture lines as it takes. The step is 64 lines over the height, from the
; divider.
; WAITS: no.
; Entry: the task, whose height is at $3900. Exit: nothing.
    %cut_at($F054DA, $F054DA)
CutsceneLogoPress:
    lda.b #$40
    sta.l WRDIVH
    tdc
    sta.l WRDIVL
    lda.w cutscene_task_work,x
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    stz.b cutscene_scratch_6+1
    ldy.w #$00FC
    stz.b cutscene_scratch_2
    stz.b cutscene_source+2
    stz.b logo_picture_line
    lda.l RDDIVH
    sta.b cutscene_source+1
    lda.l RDDIVL
    sta.b cutscene_source
.L1:
    lda.w cutscene_task_work,x
    cmp.b cutscene_scratch_2
    bcc .L2
    bra .L3
.L2:
    rep #$20
    lda.w #$0100
    bra .L4
.L3:
    tdc
    lda.b logo_picture_line
    sec
    sbc.b cutscene_scratch_2
    rep #$20
    eor.w #$FFFF
    inc a
.L4:
    sta.w cutscene_layer1_lines+250,y
    lda.b cutscene_source
    clc
    adc.b cutscene_source+2
    sta.b cutscene_source+2
    sep #$20
    inc.b cutscene_scratch_2
    dey
    dey
    dey
    dey
    bne .L1
    rts
endif

; @routine F0:5539 CutsceneCloudTask
; WHAT IT DOES: The task that rolls the clouds by.
; HOW: Jumps by its state.
; WAITS: no.
; Entry: twice the task's state. Exit: true while it goes on, false when it is over.
    %cut_at($F05539, $F054ED)
CutsceneCloudTask:
    tax
    jmp.w (CutsceneCloudStateTable,x)

; @routine F0:5541 CutsceneCloudStart
; WHAT IT DOES: First frame of the clouds: sets up the sending of map rows and the scroll.
; HOW: Nothing to send yet; the rows will be 64 bytes each from bank $7F. Goes to the next state and runs on
; into it.
; WAITS: no.
; Entry: the task in $1D. Exit: as the next state.
    %cut_at($F05541, $F054F5)
CutsceneCloudStart:
    ldy.w #$FFFF
    sty.b cutscene_send_vram
    ldy.w #$0040
    sty.b cutscene_send_size
    lda.b #$7F
    sta.b cutscene_send_from+2
    ldy.w #$0001
    sty.b cutscene_layer1_scroll_y
    ldx.b cutscene_task_now
    inc.w cutscene_task_state,x

; @routine F0:5559 CutsceneCloudStep
; WHAT IT DOES: Scrolls layer 1 a line every fourth frame and brings in a new row of its map every eight
; lines, until it stands at line $11F.
; HOW: Below line $100 the row that has just left the screen at the top is written over with the same row of
; the next screen's map at $7F:23C0. At the end nothing more is sent.
; WAITS: no.
; Entry: nothing. Exit: true while it goes on, false when it is over.
    %cut_at($F05559, $F0550D)
CutsceneCloudStep:
    lda.b cutscene_frame_count
    and.b #$03
    bne .L2
    rep #$20
    lda.b cutscene_layer1_scroll_y
    cmp.w #$011F
    beq .L3
    cmp.w #$0100
    bcs .L1
    and.w #$0007
    bne .L1
    lda.b cutscene_layer1_scroll_y
    sec
    sbc.w #$0008
    and.w #$FFF8
    asl a
    asl a
    asl a
    clc
    adc.w #$23C0
    sta.b cutscene_send_from
    lda.b cutscene_layer1_scroll_y
    sec
    sbc.w #$0008
    and.w #$FFF8
    asl a
    asl a
    sta.b cutscene_send_vram
.L1:
    inc.b cutscene_layer1_scroll_y
    sep #$20
.L2:
    sec
    rts
.L3:
    sep #$20
    ldy.w #$FFFF
    sty.b cutscene_send_vram
    clc
    rts

; The jump table of CutsceneWaveSideTaskJp.
if !JP
    %cut_at($F0537D, $F0537D)
CutsceneWaveSideStateJpTable:
    dw lo16(CutsceneWaveSideStartJp)
    dw lo16(CutsceneWaveSideStep)
endif

; The jump table of CutsceneWaveSideTask.
    %cut_at($F053C9, $F05327)
CutsceneWaveSideStateTable:
if !JP
    dw lo16(CutsceneWaveSideStart)
    dw lo16(CutsceneMapRevealStep)
else
    dw lo16(CutsceneWaveSideStart)
    dw lo16(CutsceneWaveSideStep)
endif

; The jump table of CutsceneWaveSlantTask.
    %cut_at($F05435, $F053E9)
CutsceneWaveSlantStateTable:
    dw lo16(CutsceneWaveSlantStart)
    dw lo16(CutsceneWaveSlantStep)

; The jump table of CutsceneLogoGrowTask.
    %cut_at($F054B3, $F05467)
CutsceneLogoGrowStateTable:
    dw lo16(CutsceneLogoGrowStart)
    dw lo16(CutsceneLogoGrowStep)

; The jump table of CutsceneCloudTask.
    %cut_at($F0553D, $F054F1)
CutsceneCloudStateTable:
    dw lo16(CutsceneCloudStart)
    dw lo16(CutsceneCloudStep)
