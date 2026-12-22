; The ending's scenes: the program that runs them, and the steps they all share.

; @routine C3:C51C EndingSceneRun
; WHAT IT DOES: Shows one scene of the ending, from a black screen to a black screen.
; HOW: Sets the interrupt jumps, the window colours, the video registers and the tasks up, wipes
; video memory, and sets 1356 bytes from $0600 on aside in bank $7F while the scene runs. All
; registers are saved and put back.
; WAITS: as the scene does.
; Entry: the scene's first step at $0201. Exit: nothing.
    %at($C3C51C, $C3D48B)
EndingSceneRun:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$0000
    phx
    pld
    ldx.w #$0000
    stx.b zero_word
    lda.b #$7E
    sta.w WMADDH
    jsr.w MenuSetInterruptJumps
    jsr.w MenuClearVariables
    ldy.w #$012C
    sty.b menu_all_hands_places
    stz.b menu_shared_flag_2
    jsr.w EndingAskNothing
    jsr.w EndingScreenOff
    jsl MenuScreenRegisters
    jsl MenuPadsSetup
    jsr.w MenuTasksClear
    jsr.w EndingClearVideo
    jsl EndingMemoryKeep
    lda.w menu_operand
    sta.b menu_step
    jsr.w EndingLoop
    jsl EndingMemoryPutBack
    jsr.w EndingScreenOff
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rtl

; @routine C3:C576 EndingScreenOff
; WHAT IT DOES: Turns the screen, the interrupts and all transfers off.
; HOW: Four registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C576, $C3D4E5)
EndingScreenOff:
    lda.b #$8F
    sta.w INIDISP
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    rts

; @routine C3:C586 EndingAskNothing
; WHAT IT DOES: Leaves nothing worth mention for the vertical blank to send.
; HOW: Both requests become one byte from address 0; the first goes to the last word of video
; memory, the second to word 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C586, $C3D4F5)
EndingAskNothing:
    tdc
    tay
    sty.b menu_send_second_to
    sty.b menu_send_second_from
    sta.b menu_send_second_from+2
    sty.b menu_send_first_from
    sta.b menu_send_first_from+2
    ldy.w #$0001
    sty.b menu_send_second_size
    sty.b menu_send_first_size
    ldy.w #$7FFF
    sty.b menu_send_first_to
    rts

; @routine C3:C59F EndingAddToLayer1
; WHAT IT DOES: Colour is added to the first layer alone.
; HOW: One register.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C59F, $C3D50E)
EndingAddToLayer1:
    lda.b #$01
    sta.w CGADSUB
    rts

; @routine C3:C5A5 EndingLoop
; WHAT IT DOES: Runs a scene, frame by frame, until its step is $FF.
; HOW: Each round does the step at $26 by a jump table, then all tasks, then waits.
; WAITS: for a vertical blank each round.
; Entry: the step at $26. Exit: nothing.
    %at($C3C5A5, $C3D514)
EndingLoop:
    tdc
    lda.b menu_step
    cmp.b #$FF
    beq .L1
    rep #$20
    asl a
    tax
    sep #$20
    jsr.w (EndingStepTable,x)
    jsr.w MenuTasksRun
    jsr.w MenuWaitVblank
    bra EndingLoop
.L1:
    rts

; @routine C3:C5BE EndingStepEnd
; WHAT IT DOES: Step 0: waits for the scene's time to pass and lets the picture go dark.
; HOW: The vertical blank counts $20 down. Then a task darkens the picture in 15 frames.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C5BE, $C3D52D)
EndingStepEnd:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$01
    sta.b menu_step
    ldy.w #$000F
    sty.b menu_wait_frames
    lda.b #$00
    ldy.w #lo16(EndingDarkenTask)
    jsr.w MenuTaskStart
.L1:
    rts

; @routine C3:C5D4 EndingStepGone
; WHAT IT DOES: Step 1: leaves the scene when the picture is dark.
; HOW: Waits for the count at $20, then sets step $FF.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C5D4, $C3D543)
EndingStepGone:
    ldy.b menu_wait_frames
    bne .L1
    jmp.w EndingStop
.L1:
    rts

; @routine C3:C5DC EndingOtherLetterColours
; WHAT IT DOES: Chooses the second pair of palettes that the credits' letters can come up in.
; HOW: Sets $B4, which the letters' task looks at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C5DC, $C3D54B)
EndingOtherLetterColours:
    lda.b #$01
    sta.b menu_shared_flag_2
    rts

; @routine C3:C66C EndingLightenStart
; WHAT IT DOES: Starts the task that lets the picture come up from the dark.
; HOW: Task routine C3:D1CC, in group 0: a step of brightness each frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C66C, $C3D5DE)
EndingLightenStart:
    lda.b #$00
    ldy.w #lo16(EndingBrightenTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:C675 EndingShowNow
; WHAT IT DOES: Shows a picture at once in place of letting it come up slowly.
; HOW: Lowest brightness for one frame, then full brightness.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C3C675, $C3D5E7)
EndingShowNow:
    lda.b #$01
    sta.b menu_brightness
    jsr.w MenuWaitVblank
    lda.b #$0F
    sta.b menu_brightness
    rts

; @routine C3:C8A6 EndingStepWait
; WHAT IT DOES: Step 3: waits for the count at $20, then sets step 0.
; HOW: Step 0 finds the count at 0 as well and lets the picture go dark in the next frame.
; WAITS: no; it is run once a frame.
; Entry: nothing. Exit: nothing.
    %at($C3C8A6, $C3D81B)
EndingStepWait:
    ldy.b menu_wait_frames
    bne .L1
    stz.b menu_step
.L1:
    rts

; The jump table of EndingLoop.
    %at($C3C406, $C3D375)
EndingStepTable:
    dw lo16(EndingStepEnd)
    dw lo16(EndingStepGone)
    dw lo16(EndingFlightFourSeconds)
    dw lo16(EndingStepWait)
    dw lo16(EndingFlightTwoSeconds)
    dw lo16(EndingSceneTwoBands)
    dw lo16(EndingBandsTask)
    dw lo16(EndingLettersFadeOut)
    dw lo16(EndingLettersFadeOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingStepCreditsPiece)
    dw lo16(EndingStepCreditsLast)
    dw lo16(EndingScenePieces)
    dw lo16(EndingStepPiecesLast)
    dw lo16(EndingSceneDesignersOpen)
    dw lo16(EndingSceneDesignersOpen)
    dw lo16(EndingSceneDesignersOpen)
    dw lo16(EndingSceneDesignersEnd)
    dw lo16(EndingWaitThenOver)
    dw lo16(EndingWaitThenOver)
    dw lo16(EndingSceneEngineersOpen)
    dw lo16(EndingSceneEngineersEnd)
    dw lo16(EndingFlyerTask)
    dw lo16(EndingFlyerTask)
    dw lo16(EndingSceneThanksOpen)
    dw lo16(EndingSceneLastNamesOpen)
    dw lo16(EndingSceneLastNamesOpen)
    dw lo16(EndingSceneLastNamesOpen)
    dw lo16(EndingSceneLastNamesOpen)
    dw lo16(EndingColoursAlike)
    dw lo16(EndingColoursAlike)
    dw lo16(EndingColoursAlike)
    dw lo16(EndingSceneRecedeOpen)
    dw lo16(EndingSceneRecedeEnd)
    dw lo16(EndingDrawAwayTask)
    dw lo16(EndingDrawAwayTask)
    dw lo16(EndingDrawAwayTask)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingShadowOpen)
    dw lo16(EndingShadowOwnName)
    dw lo16(EndingShadowFullName)
    dw lo16(EndingShadowOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingStillSceneOpen)
    dw lo16(EndingStillSceneMoves)
    dw lo16(EndingStillScenePause)
    dw lo16(EndingStillSceneOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingCyanOpen)
    dw lo16(EndingCyanOwnName)
    dw lo16(EndingCyanFullName)
    dw lo16(EndingCyanOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingFullNameOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingMogOpen)
    dw lo16(EndingMogOwnName)
    dw lo16(EndingMogFullName)
    dw lo16(EndingMogOut)
    dw lo16(EndingEdgarOpen)
    dw lo16(EndingEdgarOwnName)
    dw lo16(EndingEdgarFullName)
    dw lo16(EndingSabinOwnName)
    dw lo16(EndingEdgarNameGone)
    dw lo16(EndingSabinFullName)
    dw lo16(EndingGogoOpen)
    dw lo16(EndingGogoOwnName)
    dw lo16(EndingGogoFullName)
    dw lo16(EndingGogoOut)
    dw lo16(EndingTitleSceneOpen)
    dw lo16(EndingTitleScenePause)
    dw lo16(EndingTitleSceneTitle)
    dw lo16(EndingTitleSceneOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSabinOut)
    dw lo16(EndingGauOpen)
    dw lo16(EndingGauOwnName)
    dw lo16(EndingGauFullName)
    dw lo16(EndingGauOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingTerraOpen)
    dw lo16(EndingTerraOwnName)
    dw lo16(EndingTerraFullName)
    dw lo16(EndingTerraOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingLockeOpen)
    dw lo16(EndingLockeOwnName)
    dw lo16(EndingLockeFullName)
    dw lo16(EndingCelesOwnName)
    dw lo16(EndingLockeNameGone)
    dw lo16(EndingCelesFullName)
    dw lo16(EndingCelesOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingRelmOpen)
    dw lo16(EndingRelmOwnName)
    dw lo16(EndingRelmFullName)
    dw lo16(EndingRelmOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingStragoOpen)
    dw lo16(EndingStragoOwnName)
    dw lo16(EndingStragoFullName)
    dw lo16(EndingStragoOut)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSceneCredits)
    dw lo16(EndingSetzerOpen)
    dw lo16(EndingSetzerOwnName)
    dw lo16(EndingSetzerFullName)
    dw lo16(EndingSetzerOut)
    dw lo16(EndingSetzerNameOut)
    dw lo16(EndingUmaroOpen)
    dw lo16(EndingUmaroOwnName)
    dw lo16(EndingUmaroFullName)
    dw lo16(EndingUmaroOut)
