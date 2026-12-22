; The ending's credits: which card comes when, and the lines each card is made of.

; @routine C3:D7B9 EndingCreditsProducer
; WHAT IT DOES: The task that brings in the one card of the producer's scene.
; HOW: The card comes at frame $3C of the scene.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D7B9, $C3E71E)
EndingCreditsProducer:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$003C
    bne .L1
    jsr.w EndingCardProducer
.L1:
    plb
    sec
    rts

; @routine C3:D7CB EndingCreditsDirector
; WHAT IT DOES: The task that brings in the cards of the director's scene.
; HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D7CB, $C3E730)
EndingCreditsDirector:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$000A
    bne .L1
    jsr.w EndingCardDirector
    bra .L7
.L1:
    cpy.w #$01AE
    bne .L2
    jsr.w EndingCardMainProgrammer
    bra .L7
.L2:
    cpy.w #$0352
    bne .L3
    jsr.w EndingCardGraphicDirectorFirst
    bra .L7
.L3:
    cpy.w #$04F6
    bne .L4
    jsr.w EndingCardGraphicDirectorSecond
    bra .L7
.L4:
    cpy.w #$069A
    bne .L5
    jsr.w EndingCardMusic
    bra .L7
.L5:
    cpy.w #$083E
    bne .L6
    jsr.w EndingCardImageDesign
    bra .L7
.L6:
    cpy.w #$09E2
    bne .L7
    jsr.w EndingCardBattlePlanner
.L7:
    plb
    sec
    rts

; @routine C3:D819 EndingCreditsPlanners
; WHAT IT DOES: The task that brings in the cards of the field planners' scene.
; HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D819, $C3E77E)
EndingCreditsPlanners:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$000A
    bne .L1
    jsr.w EndingCardFieldPlanner
    bra .L4
.L1:
    cpy.w #$01AE
    bne .L2
    jsr.w EndingCardEventPlanner
    bra .L4
.L2:
    cpy.w #$0352
    bne .L3
    jsr.w EndingCardEffectProgrammer
    bra .L4
.L3:
    cpy.w #$04F6
    bne .L4
    jsr.w EndingCardBattleProgrammer
.L4:
    plb
    sec
    rts

; @routine C3:D849 EndingCreditsDesigners
; WHAT IT DOES: The task that brings in the cards of the designers' scene.
; HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D849, $C3E7AE)
EndingCreditsDesigners:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$000A
    bne .L1
    jsr.w EndingCardSoundProgrammer
    bra .L7
.L1:
    cpy.w #$01AE
    bne .L2
    jsr.w EndingCardEffectDesigner
    bra .L7
.L2:
    cpy.w #$0352
    bne .L3
    jsr.w EndingCardFieldDesignerFirst
    bra .L7
.L3:
    cpy.w #$04F6
    bne .L4
    jsr.w EndingCardFieldDesignerSecond
    bra .L7
.L4:
    cpy.w #$069A
    bne .L5
    jsr.w EndingCardFieldDesignerThird
    bra .L7
.L5:
    cpy.w #$083E
    bne .L6
    jsr.w EndingCardMonsterDesigner
    bra .L7
.L6:
    cpy.w #$09E2
    bne .L7
    jsr.w EndingCardObjectDesigner
.L7:
    plb
    sec
    rts

; @routine C3:D897 EndingCreditsEngineers
; WHAT IT DOES: The task that brings in the cards of the engineers' scene.
; HOW: The frame count is read once and compared with each card's moment, one every $1A4 frames from $A on.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D897, $C3E7FC)
EndingCreditsEngineers:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$000A
    bne .L1
    jsr.w EndingCardSoundEngineer
    bra .L7
.L1:
    cpy.w #$01AE
    bne .L2
    jsr.w EndingCardSoundEffectFirst
    bra .L7
.L2:
    cpy.w #$0352
    bne .L3
    jsr.w EndingCardSoundEffectSecond
    bra .L7
.L3:
    cpy.w #$04F6
    bne .L4
    jsr.w EndingCardRemakePlanner
    bra .L7
.L4:
    cpy.w #$069A
    bne .L5
    jsr.w EndingCardSystemEngineerFirst
    bra .L7
.L5:
    cpy.w #$083E
    bne .L6
    jsr.w EndingCardSystemEngineerSecond
    bra .L7
.L6:
    cpy.w #$09E2
    bne .L7
    jsr.w EndingCardExecutiveProducer
.L7:
    plb
    sec
    rts

; @routine C3:D8E5 EndingCreditsThanks
; WHAT IT DOES: The task that brings in the cards of the scene of the test coordinators and special thanks.
; HOW: The frame count is read once and compared with each card's moment, one every $1E0 frames from $F0
; on.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D8E5, $C3E84A)
EndingCreditsThanks:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #$00F0
    bne .L1
    jsr.w EndingCardTestCoordinator
    bra .L7
.L1:
    cpy.w #$02D0
    bne .L2
    jsr.w EndingCardThanksFirst
    bra .L7
.L2:
    cpy.w #$04B0
    bne .L3
    jsr.w EndingCardThanksSecond
    bra .L7
.L3:
    cpy.w #$0690
    bne .L4
    jsr.w EndingCardThanksThird
    bra .L7
.L4:
    cpy.w #$0870
    bne .L5
    jsr.w EndingCardThanksFourth
    bra .L7
.L5:
    cpy.w #$0A50
    bne .L6
    jsr.w EndingCardThanksFifth
    bra .L7
.L6:
    cpy.w #$0C30
    bne .L7
    jsr.w EndingCardThanksSixth
.L7:
    plb
    sec
    rts

; @routine C3:D933 EndingCreditsLastNames
; WHAT IT DOES: The task that brings in the cards of the last names' scene.
; HOW: The frame count is read once and compared with each card's moment: five cards $1A4 frames apart in
; the US version, four $1E0 apart in the Japanese one, which has no third card.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D933, $C3E898)
EndingCreditsLastNames:
    phb
    lda.b #$C3
    pha
    plb
    ldy.b ending_scene_frame
    cpy.w #ver($003C,$00F0)
    bne .L1
    jsr.w EndingCardLastFirst
    bra .L5
.L1:
    cpy.w #ver($01E0,$02D0)
    bne .L2
    jsr.w EndingCardLastSecond
    bra .L5
.L2:
    cpy.w #ver($0384,$04B0)
if !JP == 0
    bne .L3
    jsr.w EndingCardLastThird
    bra .L5
.L3:
    cpy.w #$0528
endif
    bne .L4
    jsr.w EndingCardLastFourth
    bra .L5
.L4:
    cpy.w #ver($06CC,$0690)
    bne .L5
    jsr.w EndingWordsLastGroup
.L5:
    plb
    sec
    rts

; @routine C3:D96D EndingTextsProducer
; WHAT IT DOES: Makes the pictures of the headings and names of the producer's scene.
; HOW: Two lists from ROM: the large letters, then the small ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D96D, $C3E8C8)
EndingTextsProducer:
    ldx.w #ver($9DC0,$9DA4)
    lda.b #$C2
    ldy.w #$0004
    jsr.w EndingLargeTexts
    ldx.w #ver($9C44,$9C30)
    lda.b #$C2
    ldy.w #$0008
    jmp.w EndingSmallTexts

; @routine C3:D983 EndingTextsDirector
; WHAT IT DOES: Makes the pictures of the headings and names of the director's scene.
; HOW: Two lists from ROM: the large letters, then the small ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D983, $C3E8DE)
EndingTextsDirector:
    ldx.w #ver($9DC4,$9DA8)
    lda.b #$C2
    ldy.w #$0028
    jsr.w EndingLargeTexts
    ldx.w #ver($9C4C,$9C38)
    lda.b #$C2
    ldy.w #$0060
    jmp.w EndingSmallTexts

; @routine C3:D999 EndingTextsPlanners
; WHAT IT DOES: Makes the pictures of the headings and names of the field planners' scene.
; HOW: Two lists from ROM: the large letters, then the small ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D999, $C3E8F4)
EndingTextsPlanners:
    ldx.w #ver($9DEC,$9DD0)
    lda.b #$C2
    ldy.w #$0018
    jsr.w EndingLargeTexts
    ldx.w #ver($9CAC,$9C98)
    lda.b #$C2
    ldy.w #$0040
    jmp.w EndingSmallTexts

; @routine C3:D9AF EndingTextsDesigners
; WHAT IT DOES: Makes the pictures of the headings and names of the designers' scene.
; HOW: Two lists from ROM: the large letters, then the small ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D9AF, $C3E90A)
EndingTextsDesigners:
    ldx.w #ver($9E04,$9DE8)
    lda.b #$C2
    ldy.w #$0020
    jsr.w EndingLargeTexts
    ldx.w #ver($9CEC,$9CD8)
    lda.b #$C2
    ldy.w #$0064
    jmp.w EndingSmallTexts

; @routine C3:D9C5 EndingTextsEngineers
; WHAT IT DOES: Makes the pictures of the headings and names of the engineers' scene.
; HOW: Two lists from ROM: the large letters, then the small ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D9C5, $C3E920)
EndingTextsEngineers:
    ldx.w #ver($9E24,$9E08)
    lda.b #$C2
    ldy.w #ver($0024,$0020)
    jsr.w EndingLargeTexts
    ldx.w #ver($9D50,$9D3C)
    lda.b #$C2
    ldy.w #ver($0070,$0068)
    jmp.w EndingSmallTexts

; @routine C3:D9DB EndingTextsThanks
; WHAT IT DOES: Makes the pictures of the names of the scene of the test coordinators and special thanks.
; HOW: One list from ROM, all in large letters.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D9DB, $C3E936)
EndingTextsThanks:
    ldx.w #ver($9E48,$9E28)
    lda.b #$C2
    ldy.w #ver($00E4,$00E8)
    jmp.w EndingLargeTexts

; @routine C3:D9E6 EndingTextsLastNames
; WHAT IT DOES: Makes the pictures of the names of the last names' scene.
; HOW: One list from ROM, all in large letters.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D9E6, $C3E941)
EndingTextsLastNames:
    ldx.w #ver($9F2C,$9F10)
    lda.b #$C2
    ldy.w #ver($006C,$0068)
    jmp.w EndingLargeTexts

; @routine C3:D9F1 EndingLargeTexts
; WHAT IT DOES: Makes the sprite pictures of a list of texts in large letters.
; HOW: Keeps the list's address at $4A and its length at $4D and goes on to the maker.
; WAITS: no.
; Entry: A is the bank, X the address of the list, Y its length in bytes. Exit: nothing.
    %at($C3D9F1, $C3E94C)
EndingLargeTexts:
    stx.b menu_list_first_row
    sta.b menu_step_after_status
    sty.b menu_hand_column
    jmp.w EndingWordsBuildSmall

; @routine C3:D9FA EndingSmallTexts
; WHAT IT DOES: Makes the sprite pictures of a list of texts in small letters.
; HOW: Keeps the list's address at $4A and its length at $4D and goes on to the maker.
; WAITS: no.
; Entry: A is the bank, X the address of the list, Y its length in bytes. Exit: nothing.
    %at($C3D9FA, $C3E955)
EndingSmallTexts:
    stx.b menu_list_first_row
    sta.b menu_step_after_status
    sty.b menu_hand_column
    jmp.w EndingWordsBuildLarge

; @routine C3:DA03 EndingCardProducer
; WHAT IT DOES: Brings in the card of the producer.
; HOW: A list of 3 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA03, $C3E95E)
EndingCardProducer:
    ldy.w #$000C
    ldx.w #ver($9894,$988C)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA0E EndingCardDirector
; WHAT IT DOES: Brings in the card of the director.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA0E, $C3E969)
EndingCardDirector:
    ldy.w #$0014
    ldx.w #ver($98A0,$9898)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA19 EndingCardMainProgrammer
; WHAT IT DOES: Brings in the card of the main programmers.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA19, $C3E974)
EndingCardMainProgrammer:
    ldy.w #$0018
    ldx.w #ver($98B4,$98AC)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA24 EndingCardGraphicDirectorFirst
; WHAT IT DOES: Brings in the card of the graphic directors, first part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA24, $C3E97F)
EndingCardGraphicDirectorFirst:
    ldy.w #$0018
    ldx.w #ver($98CC,$98C4)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA2F EndingCardGraphicDirectorSecond
; WHAT IT DOES: Brings in the card of the graphic directors, second part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA2F, $C3E98A)
EndingCardGraphicDirectorSecond:
    ldy.w #$0018
    ldx.w #ver($98E4,$98DC)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA3A EndingCardMusic
; WHAT IT DOES: Brings in the card of the music.
; HOW: A list of 3 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA3A, $C3E995)
EndingCardMusic:
    ldy.w #$000C
    ldx.w #ver($98FC,$98F4)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA45 EndingCardImageDesign
; WHAT IT DOES: Brings in the card of the image design.
; HOW: A list of 4 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA45, $C3E9A0)
EndingCardImageDesign:
    ldy.w #$0010
    ldx.w #ver($9908,$9900)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA50 EndingCardBattlePlanner
; WHAT IT DOES: Brings in the card of the battle planners.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA50, $C3E9AB)
EndingCardBattlePlanner:
    ldy.w #$0018
    ldx.w #ver($9918,$9910)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA5B EndingCardFieldPlanner
; WHAT IT DOES: Brings in the card of the field planners.
; HOW: A list of 8 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA5B, $C3E9B6)
EndingCardFieldPlanner:
    ldy.w #$0020
    ldx.w #ver($9930,$9928)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA66 EndingCardEventPlanner
; WHAT IT DOES: Brings in the card of the event planners.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA66, $C3E9C1)
EndingCardEventPlanner:
    ldy.w #$0018
    ldx.w #ver($9950,$9948)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA71 EndingCardEffectProgrammer
; WHAT IT DOES: Brings in the card of the effect programmers.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA71, $C3E9CC)
EndingCardEffectProgrammer:
    ldy.w #$0018
    ldx.w #ver($9968,$9960)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA7C EndingCardBattleProgrammer
; WHAT IT DOES: Brings in the card of the battle programmers.
; HOW: A list of 4 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA7C, $C3E9D7)
EndingCardBattleProgrammer:
    ldy.w #$0010
    ldx.w #ver($9980,$9978)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA87 EndingCardSoundProgrammer
; WHAT IT DOES: Brings in the card of the sound programmer.
; HOW: A list of 4 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA87, $C3E9E2)
EndingCardSoundProgrammer:
    ldy.w #$0010
    ldx.w #ver($9990,$9988)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA92 EndingCardEffectDesigner
; WHAT IT DOES: Brings in the card of the effect graphic designers.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA92, $C3E9ED)
EndingCardEffectDesigner:
    ldy.w #$0014
    ldx.w #ver($99A0,$9998)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DA9D EndingCardFieldDesignerFirst
; WHAT IT DOES: Brings in the card of the field graphic designers, first part.
; HOW: A list of 9 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DA9D, $C3E9F8)
EndingCardFieldDesignerFirst:
    ldy.w #$0024
    ldx.w #ver($99B4,$99AC)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAA8 EndingCardFieldDesignerSecond
; WHAT IT DOES: Brings in the card of the field graphic designers, second part.
; HOW: A list of 9 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAA8, $C3EA03)
EndingCardFieldDesignerSecond:
    ldy.w #$0024
    ldx.w #ver($99D8,$99D0)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAB3 EndingCardFieldDesignerThird
; WHAT IT DOES: Brings in the card of the field graphic designers, third part.
; HOW: A list of 9 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAB3, $C3EA0E)
EndingCardFieldDesignerThird:
    ldy.w #$0024
    ldx.w #ver($99FC,$99F4)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DABE EndingCardMonsterDesigner
; WHAT IT DOES: Brings in the card of the monster graphic designers.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DABE, $C3EA19)
EndingCardMonsterDesigner:
    ldy.w #$0014
    ldx.w #ver($9A20,$9A18)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAC9 EndingCardObjectDesigner
; WHAT IT DOES: Brings in the card of the object graphic designers.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAC9, $C3EA24)
EndingCardObjectDesigner:
    ldy.w #$0014
    ldx.w #ver($9A34,$9A2C)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAD4 EndingCardSoundEngineer
; WHAT IT DOES: Brings in the card of the sound engineer.
; HOW: A list of 4 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAD4, $C3EA2F)
EndingCardSoundEngineer:
    ldy.w #$0010
    ldx.w #ver($9A48,$9A40)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DADF EndingCardSoundEffectFirst
; WHAT IT DOES: Brings in the card of the sound effects, first part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DADF, $C3EA3A)
EndingCardSoundEffectFirst:
    ldy.w #$0018
    ldx.w #ver($9A58,$9A50)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAEA EndingCardSoundEffectSecond
; WHAT IT DOES: Brings in the card of the sound effects, second part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAEA, $C3EA45)
EndingCardSoundEffectSecond:
    ldy.w #$0018
    ldx.w #ver($9A70,$9A68)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DAF5 EndingCardRemakePlanner
; WHAT IT DOES: Brings in the card of the remake planners and, in the US version, the translator.
; HOW: A list from ROM, 9 lines in the US version, 6 in the Japanese one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DAF5, $C3EA50)
EndingCardRemakePlanner:
    ldy.w #ver($0024,$0018)
    ldx.w #ver($9A88,$9A80)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB00 EndingCardSystemEngineerFirst
; WHAT IT DOES: Brings in the card of the system engineers, first part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB00, $C3EA5B)
EndingCardSystemEngineerFirst:
    ldy.w #$0018
    ldx.w #ver($9AAC,$9A98)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB0B EndingCardSystemEngineerSecond
; WHAT IT DOES: Brings in the card of the system engineers, second part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB0B, $C3EA66)
EndingCardSystemEngineerSecond:
    ldy.w #$0018
    ldx.w #ver($9AC4,$9AB0)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB16 EndingCardExecutiveProducer
; WHAT IT DOES: Brings in the card of the executive producers.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB16, $C3EA71)
EndingCardExecutiveProducer:
    ldy.w #$0018
    ldx.w #ver($9ADC,$9AC8)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB21 EndingCardTestCoordinator
; WHAT IT DOES: Brings in the card of the test coordinators.
; HOW: A list of 10 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB21, $C3EA7C)
EndingCardTestCoordinator:
    ldy.w #$0028
    ldx.w #ver($9AF4,$9AE0)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB2C EndingCardThanksFirst
; WHAT IT DOES: Brings in the card of the special thanks, first part.
; HOW: A list of 10 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB2C, $C3EA87)
EndingCardThanksFirst:
    ldy.w #$0028
    ldx.w #ver($9B1C,$9B08)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB37 EndingCardThanksSecond
; WHAT IT DOES: Brings in the card of the special thanks, second part.
; HOW: A list of 9 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB37, $C3EA92)
EndingCardThanksSecond:
    ldy.w #$0024
    ldx.w #ver($9B44,$9B30)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB42 EndingCardThanksThird
; WHAT IT DOES: Brings in the card of the special thanks, third part.
; HOW: A list of 8 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB42, $C3EA9D)
EndingCardThanksThird:
    ldy.w #$0020
    ldx.w #ver($9B68,$9B54)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB4D EndingCardThanksFourth
; WHAT IT DOES: Brings in the card of the special thanks, fourth part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB4D, $C3EAA8)
EndingCardThanksFourth:
    ldy.w #$0018
    ldx.w #ver($9B88,$9B74)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB58 EndingCardThanksFifth
; WHAT IT DOES: Brings in the card of the special thanks, fifth part.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB58, $C3EAB3)
EndingCardThanksFifth:
    ldy.w #$0014
    ldx.w #ver($9BA0,$9B8C)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB63 EndingCardThanksSixth
; WHAT IT DOES: Brings in the card of the special thanks, sixth part.
; HOW: A list from ROM, 9 lines in the US version, 10 in the Japanese one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB63, $C3EABE)
EndingCardThanksSixth:
    ldy.w #ver($0024,$0028)
    ldx.w #ver($9BB4,$9BA0)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB6E EndingCardLastFirst
; WHAT IT DOES: Brings in the card of the last names, first part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB6E, $C3EAC9)
EndingCardLastFirst:
    ldy.w #$0018
    ldx.w #ver($9BD8,$9BC8)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DB79 EndingCardLastSecond
; WHAT IT DOES: Brings in the card of the last names, second part.
; HOW: A list of 6 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB79, $C3EAD4)
EndingCardLastSecond:
    ldy.w #$0018
    ldx.w #ver($9BF0,$9BE0)
    lda.b #$C2
if !JP == 0
    jmp.w EndingWordsShowGroup
else
    jmp.w EndingWordsShowGroup
endif

if !JP == 0
; @routine C3:DB84 EndingCardLastThird
; WHAT IT DOES: Brings in the card of the last names, third part, which only the US version has.
; HOW: A list of 5 lines from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB84, $C3DB84)
EndingCardLastThird:
    ldy.w #$0014
    ldx.w #$9C08
    lda.b #$C2
    jmp.w EndingWordsShowGroup
endif

; @routine C3:DB8F EndingCardLastFourth
; WHAT IT DOES: Brings in the card of the last names, the last part but one.
; HOW: A list from ROM, 5 lines in the US version, 7 in the Japanese one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB8F, $C3EADF)
EndingCardLastFourth:
    ldy.w #ver($0014,$001C)
    ldx.w #ver($9C1C,$9BF8)
    lda.b #$C2
    jmp.w EndingWordsShowGroup
