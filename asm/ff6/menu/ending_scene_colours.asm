; Fades of single palettes in the ending's cast scenes, from black and back to it.

; @routine C3:E145 EndingSceneToBlack
; WHAT IT DOES: Starts the fade of a scene's picture to black.
; HOW: The palettes 5 and 6 here, then 1 and 2; a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E145, $C3F07F)
EndingSceneToBlack:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$30E9
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3109
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart

; @routine C3:E16B EndingSceneToBlackHalf
; WHAT IT DOES: Starts the fade of palettes 1 and 2 to black.
; HOW: A step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E16B, $C3F0A5)
EndingSceneToBlackHalf:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3069
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3089
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E192 EndingSceneFromBlack
; WHAT IT DOES: Starts the fade of a scene's picture from black to its colours.
; HOW: Palettes 1, 2, 5 and 6, a step every two frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E192, $C3F0CC)
EndingSceneFromBlack:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$3069
    sty.b menu_scratch_address_1
    ldx.w #ver($967C,$9674)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$3089
    sty.b menu_scratch_address_1
    ldx.w #ver($969C,$9694)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$30E9
    sty.b menu_scratch_address_1
    ldx.w #ver($96DC,$96D4)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$3109
    sty.b menu_scratch_address_1
    ldx.w #ver($96FC,$96F4)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E1DF EndingOwnNameShow
; WHAT IT DOES: Fades in the player's own name and the word "as".
; HOW: The third layer's palette and the second sprite palette, a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E1DF, $C3F119)
EndingOwnNameShow:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3049
    sty.b menu_scratch_address_1
    ldx.w #ver($9754,$974C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3169
    sty.b menu_scratch_address_1
    ldx.w #ver($9754,$974C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E206 EndingFullNameTakesOver
; WHAT IT DOES: Fades out the player's own name and the word "as" and fades in the full name.
; HOW: Also starts the task that moves the third layer, and the own name with it, until the count
; of frames at $CF, begun again here, reaches the 240 at $64.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E206, $C3F140)
EndingFullNameTakesOver:
    stz.b ending_scene_frame
    stz.b ending_scene_frame+1
    ldy.w #$00F0
    sty.b menu_number_kept
    lda.b #$00
    ldy.w #lo16(EndingThirdLayerSlide)
    jsr.w MenuTaskStart
    jsr.w EndingOwnNameFadeOut
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3169
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart

; @routine C3:E22D EndingFullNameFadeIn
; WHAT IT DOES: Fades in the full name.
; HOW: The first sprite palette, a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E22D, $C3F167)
EndingFullNameFadeIn:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3149
    sty.b menu_scratch_address_1
    ldx.w #ver($9754,$974C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E241 EndingOwnNameFadeOut
; WHAT IT DOES: Fades the third layer's letters to black.
; HOW: A step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E241, $C3F17B)
EndingOwnNameFadeOut:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3049
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E255 EndingFullNameFadeOut
; WHAT IT DOES: Fades the full name to black.
; HOW: The first sprite palette, a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E255, $C3F18F)
EndingFullNameFadeOut:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3149
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E28A EndingFiguresFadeIn
; WHAT IT DOES: Fades in a scene's moving figures.
; HOW: The fifth sprite palette, a step every two frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E28A, $C3F1C4)
EndingFiguresFadeIn:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($9774,$976C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E29E EndingFiguresFadeOut
; WHAT IT DOES: Fades a scene's moving figures to black.
; HOW: The fifth sprite palette, a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E29E, $C3F1D8)
EndingFiguresFadeOut:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:E468 EndingFiguresFadeInWarm
; WHAT IT DOES: Fades in a scene's moving figures in the other set of colours, light to dark red.
; HOW: The fifth sprite palette, a step every frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E468, $C3F3A2)
EndingFiguresFadeInWarm:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$01
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($955C,$9554)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts
