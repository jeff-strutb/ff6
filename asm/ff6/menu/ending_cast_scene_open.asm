; How each cast scene of the ending opens: pictures, colours and figures.

; @routine C3:E0B9 EndingSceneSetUp
; WHAT IT DOES: Makes the screen ready for a cast scene: registers, clear maps, black colours and
; the pictures that all scenes share.
; HOW: Eight palettes in work RAM are made black: three of the layers' first, two later ones, and
; the sprites' first, second and fifth.
; WAITS: no; the screen is off.
; Entry: A is the character's number, kept at $28. Exit: nothing.
    %at($C3E0B9, $C3EFF3)
EndingSceneSetUp:
    sta.b menu_chosen_number
    jsl EndingPlainSceneRegisters
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer2
    lda.b #$C3
    ldy.w #$3049
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$3069
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$3089
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$30E9
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$3109
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$3149
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$3169
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C3
    ldy.w #$31C9
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    jsr.w EndingSceneLetters
    jmp.w EndingSceneSharedPictures

; @routine C3:E123 EndingSceneOpen
; WHAT IT DOES: Ends the opening of a scene with a cast member: makes the names and shows the
; screen.
; HOW: Clears $47, so that the names' tasks run; starts the word "as", draws the player's own
; name and sends the third layer's map with bit 0 of $45 off for the time of it, and starts the
; full name.
; WAITS: for the vertical blank, in the showing of the screen.
; Entry: the character's number at $28. Exit: nothing.
    %at($C3E123, $C3F05D)
EndingSceneOpen:
    stz.b ending_names_end
    jsr.w EndingWordAsStart
    lda.b #$2C
    sta.b menu_text_attribute
    jsr.w EndingOwnNameLoad
    lda.b #$01
    trb.b menu_mode_flags
    jsr.w MenuSendVideoSecond
    lda.b #$01
    tsb.b menu_mode_flags
    jsr.w EndingFullNameStart

; @routine C3:E13D EndingSceneShow
; WHAT IT DOES: Goes to the scene's next step and shows the screen.
; HOW: Sets the two maps that each vertical blank sends, and counts the step at $26 up.
; WAITS: for the vertical blank, in the showing of the screen.
; Entry: nothing. Exit: nothing.
    %at($C3E13D, $C3F077)
EndingSceneShow:
    jsr.w EndingSceneMapsToSend
    inc.b menu_step
    jmp.w EndingShowNow

; @routine C3:E26E EndingShadowOpen
; WHAT IT DOES: Opens Shadow's scene.
; HOW: His picture, the colours of scene and figures, a drifting first layer and one figure.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E26E, $C3F1A8)
EndingShadowOpen:
    lda.b #$03
    jsr.w EndingSceneSetUp
    jsr.w EndingShadowPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeIn
    jsr.w EndingSceneDriftIn
    ldy.w #$0078
    sty.b menu_wait_frames
    jsr.w EndingShadowFigure
    jmp.w EndingSceneOpen

; @routine C3:E2F8 EndingCyanOpen
; WHAT IT DOES: Opens Cyan's scene.
; HOW: The first layer begins 72 dots to the side and drifts the whole time; the figures come one
; after another from a task.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E2F8, $C3F232)
EndingCyanOpen:
    lda.b #$02
    jsr.w EndingSceneSetUp
    jsr.w EndingCyanPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeInWarm
    ldy.w #$FFB8
    sty.b menu_layer1_across
    jsr.w EndingSceneDriftWhole
    jsr.w EndingCyanFiguresStart
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E34B EndingEdgarOpen
; WHAT IT DOES: Opens the scene of Edgar and Sabin, with Edgar's name.
; HOW: The first layer stands still; one figure crosses by a task of its own.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E34B, $C3F285)
EndingEdgarOpen:
    lda.b #$04
    jsr.w EndingSceneSetUp
    jsr.w EndingEdgarPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeIn
    jsr.w EndingEdgarFigureStart
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E3E1 EndingMogOpen
; WHAT IT DOES: Opens Mog's scene.
; HOW: Drifting first layer, one figure and four small ones.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E3E1, $C3F31B)
EndingMogOpen:
    lda.b #$0A
    jsr.w EndingSceneSetUp
    jsr.w EndingMogPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeIn
    jsr.w EndingSceneDriftIn
    jsr.w EndingMogFigures
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E432 EndingGogoOpen
; WHAT IT DOES: Opens Gogo's scene.
; HOW: The first layer drifts the whole time. A task of its own fades the figure's colours in and
; out again. An original bug: the task's first pause, 180 frames, is meant to be stored but is
; loaded instead, so the pause is what the slot held.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E432, $C3F36C)
EndingGogoOpen:
    lda.b #$0C
    jsr.w EndingSceneSetUp
    jsr.w EndingGogoPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingSceneDriftWhole
    jsr.w EndingGogoFigure
    lda.b #$02
    ldy.w #lo16(EndingGogoColoursTask)
    jsr.w MenuTaskStart
    lda.b #$B4
    lda.l menu_task_counter,x
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E4FA EndingGauOpen
; WHAT IT DOES: Opens Gau's scene.
; HOW: Drifting first layer; the figure comes only with the full name.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E4FA, $C3F434)
EndingGauOpen:
    lda.b #$0B
    jsr.w EndingSceneSetUp
    jsr.w EndingGauPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeIn
    jsr.w EndingSceneDriftIn
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E54B EndingTerraOpen
; WHAT IT DOES: Opens Terra's scene.
; HOW: Drifting first layer, the figures in their other colours; the figure comes only with the
; full name.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E54B, $C3F485)
EndingTerraOpen:
    lda.b #$00
    jsr.w EndingSceneSetUp
    jsr.w EndingTerraPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeInWarm
    jsr.w EndingSceneDriftIn
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E59C EndingLockeOpen
; WHAT IT DOES: Opens the scene of Locke and Celes, with Locke's name.
; HOW: Drifting first layer, which begins 32 dots to the side; no figures.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E59C, $C3F4D6)
EndingLockeOpen:
    lda.b #$01
    jsr.w EndingSceneSetUp
    jsr.w EndingLockePictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingSceneDriftIn
    ldy.w #$FFE0
    sty.b menu_layer1_across
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E635 EndingRelmOpen
; WHAT IT DOES: Opens Relm's scene.
; HOW: Drifting first layer; the figures, in their other colours, come one after another from a
; task.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E635, $C3F56F)
EndingRelmOpen:
    lda.b #$08
    jsr.w EndingSceneSetUp
    jsr.w EndingRelmPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeInWarm
    jsr.w EndingSceneDriftIn
    jsr.w EndingRelmFiguresStart
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E686 EndingStragoOpen
; WHAT IT DOES: Opens Strago's scene.
; HOW: The first layer stands still, with a part of its map that changes from picture to picture.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E686, $C3F5C0)
EndingStragoOpen:
    lda.b #$07
    jsr.w EndingSceneSetUp
    jsr.w EndingStragoPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingMapPiecesStrago
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E6CE EndingStillSceneOpen
; WHAT IT DOES: Opens a scene with no cast member: the picture of Strago's scene, at rest.
; HOW: What stands in A, twice the number of the ending's step, is taken for the character's
; number; nothing looks at it.
; WAITS: for the vertical blank at the end.
; Entry: A as the ending's loop has it. Exit: nothing; 720 frames to the next step.
    %at($C3E6CE, $C3F608)
EndingStillSceneOpen:
    jsr.w EndingSceneSetUp
    jsr.w EndingStragoPictures
    jsr.w EndingSceneFromBlack
    ldy.w #$02D0
    sty.b menu_wait_frames
    jmp.w EndingSceneShow

; @routine C3:E711 EndingTitleSceneOpen
; WHAT IT DOES: Opens a second scene with no cast member: the same picture, now with its moving
; part and a title.
; HOW: As the first; the title's task needs $47 clear.
; WAITS: for the vertical blank at the end.
; Entry: A as the ending's loop has it. Exit: nothing; 180 frames to the next step.
    %at($C3E711, $C3F64B)
EndingTitleSceneOpen:
    jsr.w EndingSceneSetUp
    jsr.w EndingStragoPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingMapPiecesTitleScene
    ldy.w #$00B4
    sty.b menu_wait_frames
    stz.b ending_names_end
    jsr.w EndingOneTitleStart
    jmp.w EndingSceneShow

; @routine C3:E75D EndingSetzerOpen
; WHAT IT DOES: Opens Setzer's scene.
; HOW: The first layer drifts the whole time. Four figures have a sprite palette of their own, the
; third, which is made black and faded in here.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E75D, $C3F697)
EndingSetzerOpen:
    lda.b #$09
    jsr.w EndingSceneSetUp
    jsr.w EndingCommonFigures
    jsr.w EndingSceneFromBlack
    lda.b #$C3
    ldy.w #$3189
    ldx.w #ver($10F4,$115F)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$02
    ldy.w #$3189
    sty.b menu_scratch_address_1
    ldx.w #ver($9774,$976C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    jsr.w EndingSceneDriftWhole
    jsr.w EndingSetzerFigures
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen

; @routine C3:E7E5 EndingUmaroOpen
; WHAT IT DOES: Opens Umaro's scene.
; HOW: Drifting first layer, one figure and four small ones that walk in.
; WAITS: for the vertical blank at the end.
; Entry: nothing. Exit: nothing; 120 frames to the next step.
    %at($C3E7E5, $C3F71F)
EndingUmaroOpen:
    lda.b #$0D
    jsr.w EndingSceneSetUp
    jsr.w EndingUmaroPictures
    jsr.w EndingSceneFromBlack
    jsr.w EndingFiguresFadeIn
    jsr.w EndingSceneDriftIn
    jsr.w EndingUmaroFigure
    jsr.w EndingUmaroSmallFigures
    ldy.w #$0078
    sty.b menu_wait_frames
    jmp.w EndingSceneOpen
