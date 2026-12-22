; The pictures and maps of the ending's cast scenes, and the part of a map that moves.

; @routine C3:ED7F EndingMapPiecesStrago
; WHAT IT DOES: Starts the moving part of the map for Strago's scene.
; HOW: The task and its list of pieces.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3ED7F, $C3FCB9)
EndingMapPiecesStrago:
    jsr.w EndingMapPiecesStart
    rep #$20
    lda.w #ver($8B72,$8B62)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rts

; @routine C3:ED94 EndingMapPiecesStillScene
; WHAT IT DOES: Starts the moving part of the map in the scene that begins at rest.
; HOW: The task and its list of pieces.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3ED94, $C3FCCE)
EndingMapPiecesStillScene:
    jsr.w EndingMapPiecesStart
    rep #$20
    lda.w #ver($8B63,$8B53)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rts

; @routine C3:EDA9 EndingMapPiecesTitleScene
; WHAT IT DOES: Starts the moving part of the map in the scene with the title.
; HOW: The task and its list of pieces.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EDA9, $C3FCE3)
EndingMapPiecesTitleScene:
    jsr.w EndingMapPiecesStart
    rep #$20
    lda.w #ver($8B45,$8B35)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    rts

; @routine C3:EDBE EndingMapPiecesStart
; WHAT IT DOES: Starts the task that changes a part of the first layer's map.
; HOW: Clears the order for the other list at $99 and the number added to the map at $60; a task
; in group 1.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3EDBE, $C3FCF8)
EndingMapPiecesStart:
    tdc
    tay
    sta.b menu_screen_value_1
    sty.b menu_portrait_slots
    lda.b #$01
    ldy.w #lo16(EndingMapPiecesTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:EDCD EndingMapCopyBlock
; WHAT IT DOES: Copies a block of a map from bank $7F into a map in bank $7E.
; HOW: Rows of $40 bytes in both; the word at $60 is added to every cell.
; WAITS: no.
; Entry: X is the source, Y where the block goes; its width in bytes at $E0, its rows at $E2. Exit:
; nothing.
    %at($C3EDCD, $C3FD07)
EndingMapCopyBlock:
    stx.b menu_scratch_address_1
    lda.b #$7F
    sta.b menu_scratch_bank_1
    sty.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldx.b zero_word
    rep #$20
.L1:
    tdc
    tay
.L2:
    lda.b [menu_scratch_address_1],y
    clc
    adc.b menu_portrait_slots
    sta.b [menu_scratch_address_2],y
    iny
    iny
    cpy.b menu_scratch_byte_1
    bne .L2
    lda.b menu_scratch_address_1
    clc
    adc.w #$0040
    sta.b menu_scratch_address_1
    lda.b menu_scratch_address_2
    clc
    adc.w #$0040
    sta.b menu_scratch_address_2
    inx
    cpx.b menu_scratch_byte_3
    bne .L1
    sep #$20
    rts

; @routine C3:EE04 EndingMapPiecesTask
; WHAT IT DOES: Task: a part of the first layer's map that changes from picture to picture.
; HOW: Jump table of three states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3EE04, $C3FD3E)
EndingMapPiecesTask:
    tax
    jmp.w (EndingMapPiecesStateTable,x)

; @routine C3:EE0E EndingMapPiecesBegin
; WHAT IT DOES: First state: starts the list of pieces.
; HOW: Next state; the first piece is copied a frame later.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EE0E, $C3FD48)
EndingMapPiecesBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin
    sec
    rts

; @routine C3:EE18 EndingMapPiecesWatch
; WHAT IT DOES: Second state: runs the list until the scene orders the other one.
; HOW: The order is a value at $99.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EE18, $C3FD52)
EndingMapPiecesWatch:
    lda.b menu_screen_value_1
    bne EndingMapPiecesOther

; @routine C3:EE1C EndingMapPiecesRun
; WHAT IT DOES: Third state: moves the list on by a frame and copies the piece it is at.
; HOW: The entry names four words in the list's bank: width in bytes, rows, source in bank $7F
; and place in bank $7E. The task's slot is taken with 8 bits for a while, which is all it has.
; WAITS: no.
; Entry: the task at $2D. Exit: true: the task goes on.
    %at($C3EE1C, $C3FD56)
EndingMapPiecesRun:
    ldx.b menu_task_slot
    jsr.w MenuPicturesStep
    ldx.b menu_task_slot
    sep #$10
    lda.w menu_task_animation_step,x
    tay
    rep #$20
    lda.b [menu_scratch_address_2],y
    sta.b menu_scratch_address_1
    iny
    iny
    sep #$20
    lda.w menu_task_animation_bank,x
    sta.b menu_scratch_bank_1
    rep #$10
    ldy.b zero_word
    rep #$20
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_1
    iny
    iny
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_3
    iny
    iny
    lda.b [menu_scratch_address_1],y
    tax
    iny
    iny
    lda.b [menu_scratch_address_1],y
    tay
    sep #$20
    jsr.w EndingMapCopyBlock
    sec
    rts

; @routine C3:EE59 EndingMapPiecesOther
; WHAT IT DOES: Changes to the other list of pieces, as the scene ordered.
; HOW: Clears the order, goes to the third state, which no longer looks for one, and runs it.
; WAITS: no.
; Entry: the task at $2D. Exit: as the third state.
    %at($C3EE59, $C3FD93)
EndingMapPiecesOther:
    stz.b menu_screen_value_1
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w #ver($8B54,$8B44)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    bra EndingMapPiecesRun

; @routine C3:EE74 EndingSceneLetters
; WHAT IT DOES: Unpacks the letters of the names and sends them to video memory for the sprites.
; HOW: Tiles of 2 bits a dot, made wider on the way, to $7000.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EE74, $C3FDAE)
EndingSceneLetters:
    ldy.w #ver($BA00,$B500)
if !JP == 0
    lda.b #$C4
else
    lda.b #$CE
endif
    jsr.w EndingUnpack
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0900
    sty.b menu_scratch_address_2
    ldy.w #$7000
    jmp.w EndingSendTilesWidened

; @routine C3:EE90 EndingSceneSharedPictures
; WHAT IT DOES: Unpacks and sends the tiles and maps that all cast scenes share.
; HOW: The block's first map goes twice into work RAM, to $7E:3849 for the first layer and to
; $7E:4049; three pieces of tiles go to $3000, $4000 and $5000, and the map at $7F:0448 to
; $1000. The maps of the scenes' own parts stay in bank $7F.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EE90, $C3FDCA)
EndingSceneSharedPictures:
    ldy.w #ver($C008,$BB08)
if !JP == 0
    lda.b #$C4
else
    lda.b #$CE
endif
    jsr.w EndingUnpack
    ldy.w #$3849
    sty.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jsr.w EndingSceneMapCopy
    ldy.w #$4049
    sty.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    jsr.w EndingSceneMapCopy
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$1F60
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$3000
    jsr.w EndingSendWords
    ldy.w #$DF60
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0B40
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$4000
    jsr.w EndingSendWords
    ldy.w #$EAA0
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0E00
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$5000
    jsr.w EndingSendWords
    ldy.w #$0448
    sty.b menu_scratch_address_1
    lda.b #$7F
    sta.b menu_scratch_bank_1
    ldy.w #$0780
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$1000
    jmp.w EndingSendWords

; @routine C3:EF10 EndingSceneMapCopy
; WHAT IT DOES: Copies the unpacked map, 30 rows, to a map in work RAM.
; HOW: Sets the source and the size for the common copy.
; WAITS: no.
; Entry: where it goes at $EB. Exit: nothing.
    %at($C3EF10, $C3FE4A)
EndingSceneMapCopy:
    ldy.w #$F8A0
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0780
    sty.b menu_scratch_address_3
    jmp.w EndingCopyWords

; @routine C3:EF21 EndingSceneMapsToSend
; WHAT IT DOES: Sets the two maps that the vertical blank sends from now on.
; HOW: The third layer's from $7E:7849 to $1800, $0800 bytes, and the first layer's from $7E:3849
; to $0000, $1000 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EF21, $C3FE5B)
EndingSceneMapsToSend:
    ldy.w #$1800
    sty.b menu_send_second_to
    ldy.w #$7849
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_second_from+2
    ldy.w #$0800
    sty.b menu_send_second_size
    ldy.w #$0000
    sty.b menu_send_first_to
    ldy.w #$3849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$1000
    sty.b menu_send_first_size
    rts

; @routine C3:EF48 EndingShadowPictures
; WHAT IT DOES: Unpacks and sends the figures of Shadow's scene.
; HOW: Tiles to $6000, where the sprites have theirs.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EF48, $C3FE82)
EndingShadowPictures:
    ldy.w #ver($F477,$EF77)
if !JP == 0
    lda.b #$C4
else
    lda.b #$CE
endif
    jsr.w EndingUnpack
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0380
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$6000
    jmp.w EndingSendWords

; @routine C3:EF68 EndingCyanPictures
; WHAT IT DOES: Puts the pictures of Cyan's scene in place.
; HOW: The common figures, and 19 by 2 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EF68, $C3FEA2)
EndingCyanPictures:
    jsr.w EndingCommonFigures
    ldy.w #$0026
    sty.b menu_scratch_byte_1
    ldy.w #$0002
    sty.b menu_scratch_byte_3
    ldx.w #$03E0
    ldy.w #$3BA1
    jmp.w EndingMapCopyBlock

; @routine C3:EF7E EndingEdgarPictures
; WHAT IT DOES: Puts the pictures of Edgar and Sabin's scene in place.
; HOW: The second set of figures, to $6000.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EF7E, $C3FEB8)
EndingEdgarPictures:
    jsr.w EndingSecondFiguresUnpack
    ldy.w #$6000
    jmp.w EndingSendWords

; @routine C3:EF87 EndingSecondFiguresUnpack
; WHAT IT DOES: Unpacks the second set of figures and makes them ready to be sent.
; HOW: $0800 bytes, with nothing added to a word.
; WAITS: no.
; Entry: nothing. Exit: nothing; the pointer at $E7, the size at $EB, 0 at $ED.
    %at($C3EF87, $C3FEC1)
EndingSecondFiguresUnpack:
    ldy.w #$9D4B
    lda.b #$D9
    jsr.w EndingUnpack
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0800
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    rts

; @routine C3:EFA2 EndingMogPictures
; WHAT IT DOES: Puts the pictures of Mog's scene in place.
; HOW: The common figures, and 7 by 8 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EFA2, $C3FEDC)
EndingMogPictures:
    jsr.w EndingCommonFigures
    ldy.w #$000E
    sty.b menu_scratch_byte_1
    ldy.w #$0008
    sty.b menu_scratch_byte_3
    ldx.w #$0020
    ldy.w #$3A77
    jmp.w EndingMapCopyBlock

; @routine C3:EFB8 EndingGogoPictures
; WHAT IT DOES: Puts the pictures of Gogo's scene in place.
; HOW: The common figures, and 14 by 9 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EFB8, $C3FEF2)
EndingGogoPictures:
    jsr.w EndingCommonFigures
    ldy.w #$001C
    sty.b menu_scratch_byte_1
    ldy.w #$0009
    sty.b menu_scratch_byte_3
    ldx.w #$002E
    ldy.w #$3A2D
    jmp.w EndingMapCopyBlock

; @routine C3:EFCE EndingGauPictures
; WHAT IT DOES: Puts the pictures of Gau's scene in place.
; HOW: A few figures of its own, and 6 by 7 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EFCE, $C3FF08)
EndingGauPictures:
    jsr.w EndingGauFigures
    ldy.w #$000C
    sty.b menu_scratch_byte_1
    ldy.w #$0007
    sty.b menu_scratch_byte_3
    ldx.w #$004A
    ldy.w #$3AB7
    jmp.w EndingMapCopyBlock

; @routine C3:EFE4 EndingTerraPictures
; WHAT IT DOES: Puts the pictures of Terra's scene in place.
; HOW: The common figures, and 7 by 5 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3EFE4, $C3FF1E)
EndingTerraPictures:
    jsr.w EndingCommonFigures
    ldy.w #$000E
    sty.b menu_scratch_byte_1
    ldy.w #$0005
    sty.b menu_scratch_byte_3
    ldx.w #$0220
    ldy.w #$3B35
    jmp.w EndingMapCopyBlock

; @routine C3:EFFA EndingLockePictures
; WHAT IT DOES: Puts the picture of Locke and Celes' scene in place.
; HOW: 12 by 6 cells of the scenes' map; there are no figures.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3EFFA, $C3FF34)
EndingLockePictures:
    ldy.w #$0018
    sty.b menu_scratch_byte_1
    ldy.w #$0006
    sty.b menu_scratch_byte_3
    ldx.w #$0274
    ldy.w #$3B69
    jmp.w EndingMapCopyBlock

; @routine C3:F00D EndingRelmPictures
; WHAT IT DOES: Puts the pictures of Relm's scene in place.
; HOW: The common figures, and 10 by 2 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3F00D, $C3FF47)
EndingRelmPictures:
    jsr.w EndingCommonFigures
    ldy.w #$0014
    sty.b menu_scratch_byte_1
    ldy.w #$0002
    sty.b menu_scratch_byte_3
    ldx.w #$0360
    ldy.w #$3BF3
    jmp.w EndingMapCopyBlock

; @routine C3:F023 EndingStragoPictures
; WHAT IT DOES: Puts the picture of Strago's scene in place; two scenes with no cast member use it
; too.
; HOW: 14 by 6 cells of the scenes' map; there are no figures.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3F023, $C3FF5D)
EndingStragoPictures:
    ldy.w #$001C
    sty.b menu_scratch_byte_1
    ldy.w #$0006
    sty.b menu_scratch_byte_3
    ldx.w #$0BC8
    ldy.w #$3AD9
    jmp.w EndingMapCopyBlock

; @routine C3:F036 EndingCommonFigures
; WHAT IT DOES: Unpacks and sends the figures that most cast scenes take theirs from.
; HOW: Tiles to $6000, where the sprites have theirs.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3F036, $C3FF70)
EndingCommonFigures:
    ldy.w #ver($F6FB,$F1FB)
if !JP == 0
    lda.b #$C4
else
    lda.b #$CE
endif
    jsr.w EndingUnpack
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0DF0
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$6000
    jmp.w EndingSendWords

; @routine C3:F056 EndingGauFigures
; WHAT IT DOES: Unpacks and sends the figures of Gau's scene.
; HOW: Twelve tiles of 2 bits a dot, made wider on the way to $6000.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3F056, $C3FF90)
EndingGauFigures:
    ldy.w #$A4E5
    lda.b #$D9
    jsr.w EndingUnpack
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$00C0
    sty.b menu_scratch_address_2
    ldy.w #$6000
    jmp.w EndingSendTilesWidened

; @routine C3:F072 EndingUmaroPictures
; WHAT IT DOES: Puts the pictures of Umaro's scene in place.
; HOW: The common figures to $6000, the second set to $6800, and 5 by 5 cells of the scenes' map.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3F072, $C3FFAC)
EndingUmaroPictures:
    jsr.w EndingCommonFigures
    jsr.w EndingSecondFiguresUnpack
    ldy.w #$6800
    jsr.w EndingSendWords
    ldy.w #$000A
    sty.b menu_scratch_byte_1
    ldy.w #$0005
    sty.b menu_scratch_byte_3
    ldx.w #$0056
    ldy.w #$3B37
    jmp.w EndingMapCopyBlock

; The jump table of EndingMapPiecesTask.
    %at($C3EE08, $C3FD42)
EndingMapPiecesStateTable:
    dw lo16(EndingMapPiecesBegin)
    dw lo16(EndingMapPiecesWatch)
    dw lo16(EndingMapPiecesRun)
