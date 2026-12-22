; The timed steps of the ending's cast scenes: names in, names out, and the scene's end.

; @routine C3:E269 EndingStop
; WHAT IT DOES: Ends the loop of the ending's steps.
; HOW: The step number $FF, which the loop looks for.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E269, $C3F1A3)
EndingStop:
    lda.b #$FF
    sta.b menu_step
    rts

; @routine C3:E2B2 EndingShadowOwnName
; WHAT IT DOES: Second step of Shadow's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E2B2, $C3F1EC)
EndingShadowOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E2C1 EndingShadowFullName
; WHAT IT DOES: Third step of Shadow's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E2C1, $C3F1FB)
EndingShadowFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E2D0 EndingShadowOut
; WHAT IT DOES: Last step of Shadow's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E2D0, $C3F20A)
EndingShadowOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E2E7 EndingFullNameOut
; WHAT IT DOES: The end of most cast scenes: the full name fades to black too.
; HOW: Does nothing until the count at $20 is over. The step after it leaves the ending's loop.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E2E7, $C3F221)
EndingFullNameOut:
    ldy.b menu_wait_frames
    bne .L1
    ldy.w #$0078
    sty.b menu_wait_frames
    lda.b #$01
    sta.b menu_step
    jsr.w EndingFullNameFadeOut
.L1:
    rts

; @routine C3:E319 EndingCyanOwnName
; WHAT IT DOES: Second step of Cyan's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E319, $C3F253)
EndingCyanOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E328 EndingCyanFullName
; WHAT IT DOES: Third step of Cyan's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E328, $C3F262)
EndingCyanFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E337 EndingCyanOut
; WHAT IT DOES: Last step of Cyan's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E337, $C3F271)
EndingCyanOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
.L1:
    rts

; @routine C3:E364 EndingEdgarOwnName
; WHAT IT DOES: Second step of Edgar and Sabin's scene: the name the player gave fades in, with
; the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E364, $C3F29E)
EndingEdgarOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E373 EndingEdgarFullName
; WHAT IT DOES: Third step of Edgar and Sabin's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E373, $C3F2AD)
EndingEdgarFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E382 EndingSabinOwnName
; WHAT IT DOES: Edgar's full name fades out, and Sabin's name as the player gave it comes in with
; the word "as".
; HOW: Puts the third layer's place down back to 0, and draws the new name for the vertical blank to
; send while its colours are still black.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E382, $C3F2BC)
EndingSabinOwnName:
    ldy.b menu_wait_frames
    bne .L1
    ldy.b zero_word
    sty.b menu_layer3_down
    lda.b #$05
    sta.b menu_chosen_number
    jsr.w EndingWordAsStart
    jsr.w EndingFullNameFadeOut
    jsr.w EndingOwnNameLoad
    jsr.w EndingOwnNameShow
    inc.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E3A2 EndingEdgarNameGone
; WHAT IT DOES: Takes Edgar's full name off the screen.
; HOW: A value at $47 ends the tasks of the full name.
; WAITS: no.
; Entry: nothing. Exit: nothing; 180 frames to the next step.
    %at($C3E3A2, $C3F2DC)
EndingEdgarNameGone:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$01
    sta.b ending_names_end
    inc.b menu_step
    ldy.w #$00B4
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E3B2 EndingSabinFullName
; WHAT IT DOES: Sabin's full name takes the place of the player's own.
; HOW: Starts the name's tasks with a wait of 20 frames. The last step of the scene is not the next
; number, but 79.
; WAITS: no.
; Entry: nothing. Exit: nothing; 180 frames to the next step.
    %at($C3E3B2, $C3F2EC)
EndingSabinFullName:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$4F
    sta.b menu_step
    ldy.w #$00B4
    sty.b menu_wait_frames
    stz.b ending_names_end
    ldy.w #$0014
    sty.b menu_all_hands_places
    jsr.w EndingFullNameStart
    jsr.w EndingFullNameTakesOver
.L1:
    rts

; @routine C3:E3CD EndingSabinOut
; WHAT IT DOES: Last step of Edgar and Sabin's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E3CD, $C3F307)
EndingSabinOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
.L1:
    rts

; @routine C3:E3FD EndingMogOwnName
; WHAT IT DOES: Second step of Mog's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E3FD, $C3F337)
EndingMogOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E40C EndingMogFullName
; WHAT IT DOES: Third step of Mog's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E40C, $C3F346)
EndingMogFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E41B EndingMogOut
; WHAT IT DOES: Last step of Mog's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E41B, $C3F355)
EndingMogOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E459 EndingGogoOwnName
; WHAT IT DOES: Second step of Gogo's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E459, $C3F393)
EndingGogoOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E47C EndingGogoFullName
; WHAT IT DOES: Third step of Gogo's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E47C, $C3F3B6)
EndingGogoFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E48B EndingGogoOut
; WHAT IT DOES: Last step of Gogo's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E48B, $C3F3C5)
EndingGogoOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
.L1:
    rts

; @routine C3:E513 EndingGauOwnName
; WHAT IT DOES: Second step of Gau's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E513, $C3F44D)
EndingGauOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E522 EndingGauFullName
; WHAT IT DOES: Third step of Gau's scene: the full name takes the place of the player's own, and
; the figure comes.
; HOW: Does nothing until the count at $20 is over; then goes to the next step. Starts the figure first.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E522, $C3F45C)
EndingGauFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingGauFigure
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E534 EndingGauOut
; WHAT IT DOES: Last step of Gau's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E534, $C3F46E)
EndingGauOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E564 EndingTerraOwnName
; WHAT IT DOES: Second step of Terra's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E564, $C3F49E)
EndingTerraOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E573 EndingTerraFullName
; WHAT IT DOES: Third step of Terra's scene: the full name takes the place of the player's own,
; and the figure comes.
; HOW: Does nothing until the count at $20 is over; then goes to the next step. Starts the figure first.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E573, $C3F4AD)
EndingTerraFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingTerraFigure
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E585 EndingTerraOut
; WHAT IT DOES: Last step of Terra's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E585, $C3F4BF)
EndingTerraOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E5B7 EndingLockeOwnName
; WHAT IT DOES: Second step of Locke and Celes' scene: the name the player gave fades in, with the
; word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E5B7, $C3F4F1)
EndingLockeOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E5C6 EndingLockeFullName
; WHAT IT DOES: Third step of Locke and Celes' scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E5C6, $C3F500)
EndingLockeFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E5D5 EndingCelesOwnName
; WHAT IT DOES: Locke's full name fades out, and Celes' name as the player gave it comes in with
; the word "as".
; HOW: As for Sabin.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E5D5, $C3F50F)
EndingCelesOwnName:
    ldy.b menu_wait_frames
    bne .L1
    ldy.b zero_word
    sty.b menu_layer3_down
    lda.b #$06
    sta.b menu_chosen_number
    jsr.w EndingWordAsStart
    jsr.w EndingFullNameFadeOut
    jsr.w EndingOwnNameLoad
    jsr.w EndingOwnNameShow
    inc.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E5F5 EndingLockeNameGone
; WHAT IT DOES: Takes Locke's full name off the screen.
; HOW: A value at $47 ends the tasks of the full name.
; WAITS: no.
; Entry: nothing. Exit: nothing; 180 frames to the next step.
    %at($C3E5F5, $C3F52F)
EndingLockeNameGone:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$01
    sta.b ending_names_end
    inc.b menu_step
    ldy.w #$00B4
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E605 EndingCelesFullName
; WHAT IT DOES: Celes' full name takes the place of the player's own.
; HOW: Starts the name's tasks with a wait of 20 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing; 180 frames to the next step.
    %at($C3E605, $C3F53F)
EndingCelesFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    ldy.w #$00B4
    sty.b menu_wait_frames
    stz.b ending_names_end
    ldy.w #$0014
    sty.b menu_all_hands_places
    jsr.w EndingFullNameStart
    jsr.w EndingFullNameTakesOver
.L1:
    rts

; @routine C3:E61E EndingCelesOut
; WHAT IT DOES: Last step of Locke and Celes' scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E61E, $C3F558)
EndingCelesOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E651 EndingRelmOwnName
; WHAT IT DOES: Second step of Relm's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E651, $C3F58B)
EndingRelmOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E660 EndingRelmFullName
; WHAT IT DOES: Third step of Relm's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E660, $C3F59A)
EndingRelmFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E66F EndingRelmOut
; WHAT IT DOES: Last step of Relm's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E66F, $C3F5A9)
EndingRelmOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E69C EndingStragoOwnName
; WHAT IT DOES: Second step of Strago's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E69C, $C3F5D6)
EndingStragoOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E6AB EndingStragoFullName
; WHAT IT DOES: Third step of Strago's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E6AB, $C3F5E5)
EndingStragoFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E6BA EndingStragoOut
; WHAT IT DOES: Last step of Strago's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E6BA, $C3F5F4)
EndingStragoOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
.L1:
    rts

; @routine C3:E6DF EndingStillSceneMoves
; WHAT IT DOES: Second step of the scene that begins at rest: the moving part of its picture starts.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 480 frames to the next step.
    %at($C3E6DF, $C3F619)
EndingStillSceneMoves:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingMapPiecesStillScene
    ldy.w #$01E0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E6EE EndingStillScenePause
; WHAT IT DOES: Third step of the scene that begins at rest: a pause.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E6EE, $C3F628)
EndingStillScenePause:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E6FA EndingStillSceneOut
; WHAT IT DOES: Last step of the scene that begins at rest: the picture breaks up in a mosaic and fades to
; black.
; HOW: Does nothing until the count at $20 is over. The first layer drifts meanwhile.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E6FA, $C3F634)
EndingStillSceneOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    jsr.w EndingMosaicStart
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingSceneDriftOut
.L1:
    rts

; @routine C3:E72A EndingTitleScenePause
; WHAT IT DOES: Second step of the scene with the title: a pause.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 236 frames to the next step.
    %at($C3E72A, $C3F664)
EndingTitleScenePause:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    ldy.w #$00EC
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E736 EndingTitleSceneTitle
; WHAT IT DOES: Third step of the scene with the title: the title fades in, and the moving part of
; the picture
; changes to its other list.
; HOW: Does nothing until the count at $20 is over. The order for the other list is a 1 at $99.
; WAITS: no.
; Entry: nothing. Exit: nothing; 364 frames to the next step.
    %at($C3E736, $C3F670)
EndingTitleSceneTitle:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$01
    sta.b menu_screen_value_1
    inc.b menu_step
    ldy.w #$016C
    sty.b menu_wait_frames
    jsr.w EndingFullNameFadeIn
.L1:
    rts

; @routine C3:E749 EndingTitleSceneOut
; WHAT IT DOES: Last step of the scene with the title: the picture breaks up in a mosaic and fades
; to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the title follows.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E749, $C3F683)
EndingTitleSceneOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    jsr.w EndingMosaicStart
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
.L1:
    rts

; @routine C3:E794 EndingSetzerOwnName
; WHAT IT DOES: Second step of Setzer's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E794, $C3F6CE)
EndingSetzerOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E7A3 EndingSetzerFullName
; WHAT IT DOES: Third step of Setzer's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E7A3, $C3F6DD)
EndingSetzerFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E7B2 EndingSetzerOut
; WHAT IT DOES: Fourth step of Setzer's scene: the picture fades to black, the figures stay.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E7B2, $C3F6EC)
EndingSetzerOut:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
.L1:
    rts

; @routine C3:E7C1 EndingSetzerNameOut
; WHAT IT DOES: Last step of Setzer's scene: the full name and the four figures fade to black.
; HOW: Does nothing until the count at $20 is over. The figures have the third sprite palette. The
; step after it leaves the ending's loop.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E7C1, $C3F6FB)
EndingSetzerNameOut:
    ldy.b menu_wait_frames
    bne .L1
    ldy.w #$0078
    sty.b menu_wait_frames
    lda.b #$01
    sta.b menu_step
    jsr.w EndingFullNameFadeOut
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$3189
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
.L1:
    rts

; @routine C3:E804 EndingUmaroOwnName
; WHAT IT DOES: Second step of Umaro's scene: the name the player gave fades in, with the word "as".
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 240 frames to the next step.
    %at($C3E804, $C3F73E)
EndingUmaroOwnName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingOwnNameShow
    ldy.w #$00F0
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E813 EndingUmaroFullName
; WHAT IT DOES: Third step of Umaro's scene: the full name takes the place of the player's own.
; HOW: Does nothing until the count at $20 is over; then goes to the next step.
; WAITS: no.
; Entry: nothing. Exit: nothing; 360 frames to the next step.
    %at($C3E813, $C3F74D)
EndingUmaroFullName:
    ldy.b menu_wait_frames
    bne .L1
    inc.b menu_step
    jsr.w EndingFullNameTakesOver
    ldy.w #$0168
    sty.b menu_wait_frames
.L1:
    rts

; @routine C3:E822 EndingUmaroOut
; WHAT IT DOES: Last step of Umaro's scene: picture and figures fade to black.
; HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
; The first layer goes on drifting.
; WAITS: no.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E822, $C3F75C)
EndingUmaroOut:
    ldy.b menu_wait_frames
    bne .L1
    lda.b #$38
    sta.b menu_step
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingSceneToBlack
    jsr.w EndingFiguresFadeOut
    jsr.w EndingSceneDriftOut
.L1:
    rts
