; The moving figures of the ending's cast scenes: which picture, where, and which task moves it.

; @routine C3:E8C4 EndingUmaroFigure
; WHAT IT DOES: Starts the standing figure of Umaro's scene.
; HOW: At 196 across and 79 down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E8C4, $C3F7FE)
EndingUmaroFigure:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F56E,$F51E)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$C4
    sta.l menu_task_across,x
    lda.b #$4F
    jmp.w EndingFigureSetDown

; @routine C3:E8E3 EndingSetzerFigures
; WHAT IT DOES: Starts the four figures that drift across Setzer's scene.
; HOW: Each has its own place and speed, all of them downward, one of them to the left. For the
; last three the frames of the first picture are set too, so that they are not in step. An original
; slip: the first figure's place across is written twice, first with what must be meant for its
; place down, so it starts at the height its slot holds.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E8E3, $C3F81D)
EndingSetzerFigures:
    jsr.w EndingSetzerFigureStart
    lda.b #$78
    sta.l menu_task_across,x
    lda.b #$50
    sta.l menu_task_across,x
    rep #$20
    lda.w #$0080
    sta.l menu_task_speed_down,x
    lda.w #$0020
    sta.l menu_task_speed_across,x
    sep #$20
    jsr.w EndingSetzerFigureStart
    lda.b #$04
    sta.l menu_task_step_frames,x
    lda.b #$48
    sta.l menu_task_across,x
    lda.b #$C0
    sta.l menu_task_down,x
    rep #$20
    lda.w #$0060
    sta.l menu_task_speed_down,x
    lda.w #$0040
    sta.l menu_task_speed_across,x
    sep #$20
    jsr.w EndingSetzerFigureStart
    lda.b #$0C
    sta.l menu_task_step_frames,x
    lda.b #$98
    sta.l menu_task_across,x
    lda.b #$10
    sta.l menu_task_down,x
    rep #$20
    lda.w #$0080
    sta.l menu_task_speed_down,x
    lda.w #$FFE0
    sta.l menu_task_speed_across,x
    sep #$20
    jsr.w EndingSetzerFigureStart
    lda.b #$12
    sta.l menu_task_step_frames,x
    lda.b #$D0
    sta.l menu_task_across,x
    lda.b #$80
    sta.l menu_task_down,x
    rep #$20
    lda.w #$0080
    sta.l menu_task_speed_down,x
    lda.w #$00A0
    sta.l menu_task_speed_across,x
    sep #$20
    rts

; @routine C3:E97A EndingSetzerFigureStart
; WHAT IT DOES: Starts one of the four figures of Setzer's scene.
; HOW: A drifting task in group 0 with the list of pictures all four share.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3E97A, $C3F8B4)
EndingSetzerFigureStart:
    lda.b #$00
    ldy.w #lo16(EndingDriftTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($92FA,$92F2)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rts

; @routine C3:E994 EndingGauFigure
; WHAT IT DOES: Starts the figure of Gau's scene.
; HOW: At 203 across and 95 down; the list begins with an empty picture for 180 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E994, $C3F8CE)
EndingGauFigure:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F647,$F5F7)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$CB
    sta.l menu_task_across,x
    lda.b #$5F
    jmp.w EndingFigureSetDown

; @routine C3:E9B3 EndingShadowFigure
; WHAT IT DOES: Starts the figure of Shadow's scene.
; HOW: At 192 across and 87 down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E9B3, $C3F8ED)
EndingShadowFigure:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($9497,$948F)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$C0
    sta.l menu_task_across,x
    lda.b #$57
    jmp.w EndingFigureSetDown

; @routine C3:E9D2 EndingFigureStart
; WHAT IT DOES: Starts a figure with the drifting task, behind the smaller ones.
; HOW: A task in group 3.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3E9D2, $C3F90C)
EndingFigureStart:
    lda.b #$03
    ldy.w #lo16(EndingDriftTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:E9DB EndingFigureStartFront
; WHAT IT DOES: Starts a figure with the drifting task one group further to the front; nothing
; calls it.
; HOW: A task in group 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E9DB, $C3F915)
EndingFigureStartFront:
    lda.b #$02
    ldy.w #lo16(EndingDriftTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:E9E4 EndingGogoFigure
; WHAT IT DOES: Starts the figure of Gogo's scene.
; HOW: At 200 across and 97 down: a single small sprite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E9E4, $C3F91E)
EndingGogoFigure:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F450,$F400)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$C8
    sta.l menu_task_across,x
    lda.b #$61
    jmp.w EndingFigureSetDown

; @routine C3:EA03 EndingTerraFigure
; WHAT IT DOES: Starts the figure of Terra's scene.
; HOW: At 128 across and 96 down; it does not move with the first layer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EA03, $C3F93D)
EndingTerraFigure:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F5B4,$F564)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$80
    sta.l menu_task_across,x
    lda.b #$60
    sta.l menu_task_down,x
    rts

; @routine C3:EA24 EndingMogFigures
; WHAT IT DOES: Starts the figure of Mog's scene and the four small ones that hop and walk.
; HOW: The one at 224 across and 111 down; the four at 186, 198, 209 and 220 across.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EA24, $C3F95E)
EndingMogFigures:
    jsr.w EndingFigureStart
    rep #$20
    lda.w #ver($F515,$F4C5)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$E0
    sta.l menu_task_across,x
    lda.b #$6F
    jsr.w EndingFigureSetDown
    jsr.w EndingSmallFigureStart
    lda.b #$BA
    sta.l menu_task_across,x
    jsr.w EndingSmallFigureStart
    lda.b #$C6
    sta.l menu_task_across,x
    jsr.w EndingSmallFigureStart
    lda.b #$D1
    sta.l menu_task_across,x
    jsr.w EndingSmallFigureStart
    lda.b #$DC
    sta.l menu_task_across,x
    rts

; @routine C3:EA68 EndingFigureSetDown
; WHAT IT DOES: Sets a figure's place down and lets it move with the first layer.
; HOW: Runs on into the second part.
; WAITS: no.
; Entry: A is the place down, X the task's slot. Exit: nothing.
    %at($C3EA68, $C3F9A2)
EndingFigureSetDown:
    sta.l menu_task_down,x

; @routine C3:EA6C EndingFigureWithLayer
; WHAT IT DOES: Lets a figure move with the first layer.
; HOW: Bit 0 of $364A, which the drawing looks at.
; WAITS: no.
; Entry: X is the task's slot. Exit: nothing.
    %at($C3EA6C, $C3F9A6)
EndingFigureWithLayer:
    lda.b #$01
    sta.l menu_task_look,x
    rts

; @routine C3:EA73 EndingSmallFigureStart
; WHAT IT DOES: Starts one of the small figures of Mog's and Umaro's scenes.
; HOW: A task in group 2.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3EA73, $C3F9AD)
EndingSmallFigureStart:
    lda.b #$02
    ldy.w #lo16(EndingSmallFigureTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:EA7C EndingUmaroSmallFigures
; WHAT IT DOES: Starts the four small figures that walk through Umaro's scene in a row.
; HOW: 12 or 13 dots apart, each walking 20 frames longer than the one before it, from 420 to 480;
; the lists of pictures for standing are six bytes apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EA7C, $C3F9B6)
EndingUmaroSmallFigures:
    jsr.w EndingSmallFigureStart
    jsr.w EndingSmallFigureWalksAtOnce
    lda.b #$3A
    sta.l menu_task_across,x
    rep #$20
    lda.w #$01A4
    sta.l menu_task_counter,x
    lda.w #ver($F47F,$F42F)
    sta.l menu_task_rest_animation,x
    sep #$20
    jsr.w EndingSmallFigureStart
    jsr.w EndingSmallFigureWalksAtOnce
    lda.b #$2E
    sta.l menu_task_across,x
    rep #$20
    lda.w #$01B8
    sta.l menu_task_counter,x
    lda.w #ver($F485,$F435)
    sta.l menu_task_rest_animation,x
    sep #$20
    jsr.w EndingSmallFigureStart
    jsr.w EndingSmallFigureWalksAtOnce
    lda.b #$21
    sta.l menu_task_across,x
    rep #$20
    lda.w #$01CC
    sta.l menu_task_counter,x
    lda.w #ver($F48B,$F43B)
    sta.l menu_task_rest_animation,x
    sep #$20
    jsr.w EndingSmallFigureStart
    jsr.w EndingSmallFigureWalksAtOnce
    lda.b #$14
    sta.l menu_task_across,x
    rep #$20
    lda.w #$01E0
    sta.l menu_task_counter,x
    lda.w #ver($F491,$F441)
    sta.l menu_task_rest_animation,x
    sep #$20
    rts

; @routine C3:EAF5 EndingSmallFigureWalksAtOnce
; WHAT IT DOES: Lets a small figure begin with its walk.
; HOW: State 5 of its task.
; WAITS: no.
; Entry: X is the task's slot. Exit: nothing.
    %at($C3EAF5, $C3FA2F)
EndingSmallFigureWalksAtOnce:
    lda.b #$05
    sta.l menu_task_state,x
    rts

; @routine C3:EC24 EndingEdgarFigureStart
; WHAT IT DOES: Starts the task of the figure that crosses Edgar and Sabin's scene.
; HOW: A task in group 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EC24, $C3FB5E)
EndingEdgarFigureStart:
    lda.b #$02
    ldy.w #lo16(EndingEdgarFigureTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:EC2D EndingRelmFiguresStart
; WHAT IT DOES: Starts the task that puts the figures into Relm's scene.
; HOW: A task in group 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EC2D, $C3FB67)
EndingRelmFiguresStart:
    lda.b #$00
    ldy.w #lo16(EndingRelmFiguresTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:EC36 EndingCyanFiguresStart
; WHAT IT DOES: Starts the task that puts the figures into Cyan's scene.
; HOW: A task in group 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EC36, $C3FB70)
EndingCyanFiguresStart:
    lda.b #$00
    ldy.w #lo16(EndingCyanFiguresTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:EC3F EndingRowFigureStart
; WHAT IT DOES: Starts one figure of the rows in Relm's and Cyan's scenes.
; HOW: A task in group 2.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3EC3F, $C3FB79)
EndingRowFigureStart:
    lda.b #$02
    ldy.w #lo16(EndingPlayOnceTask)
    jsr.w MenuTaskStart
    rts
