; The small walking figures on the group screen, and the mark on those who may not be moved.

; @routine C3:7683 MenuFiguresUpper
; WHAT IT DOES: Starts the figures of the characters in no group.
; HOW: One task for each place taken; the sixteen places' X and Y are at C3:76CA and C3:76DA.
; WAITS: no.
; Entry: the list at $7E:9D89. Exit: nothing.
    %at($C37683, $C37E17)
MenuFiguresUpper:
    ldx.b zero_word
.L1:
    tdc
    lda.l menu_list_entries,x
    bmi .L2
    phx
    pha
    lda.b #$00
    pha
    plb
    lda.b #$02
    ldy.w #lo16(MenuFigureUpperTask)
    jsr.w MenuTaskStart
    txy
    tdc
    pla
    sta.l menu_task_own,x
    jsr.w MenuFigureOfCharacter
    plx
    lda.l group_pool_figures_x,x
    sta.w menu_task_across,y
    lda.l group_pool_figures_y,x
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.b #$D8
    sta.w menu_task_animation_bank,y
.L2:
    inx
    cpx.w #$0010
    bne .L1
    lda.b #$00
    pha
    plb
    rts

; @routine C3:7853 MenuFiguresGroups
; WHAT IT DOES: Starts the figures of the characters in the groups.
; HOW: Each group stands 80 dots right of the one before; at $E4 is where it begins, for the
; first one -80 times the group shown first. The four places of a group are at C3:78E3
; and C3:78E7. $F3 points at the group's members, $E6 counts the groups.
; WAITS: for the part of a line outside the picture, before the multiplication.
; Entry: the ordered lists from $7E:9DC1 on, number of groups at $0201. Exit: nothing.
    %at($C37853, $C37FE7)
MenuFiguresGroups:
    lda.w menu_operand
    and.b #$07
    sta.b menu_scratch_row
    ldx.w #$9DC1
    stx.b menu_scratch_word_2
    lda.b #$7E
    sta.b menu_scratch_word_3
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    lda.b menu_screen_value_1
    sta.w M7A
    stz.w M7A
    lda.b #$B0
    sta.w M7B
    sta.w M7B
    ldx.w MPYL
    stx.b menu_scratch_byte_5
.L2:
    ldx.b zero_word
.L3:
    tdc
    txy
    lda.b [menu_scratch_word_2],y
    sta.b menu_scratch_word_3+1
    bmi .L4
    phx
    pha
    lda.b #$00
    pha
    plb
    lda.b #$02
    ldy.w #lo16(MenuFigureGroupTask)
    jsr.w MenuTaskStart
    txy
    tdc
    pla
    sta.l menu_task_own,x
    jsr.w MenuFigureOfCharacter
    plx
    tdc
    lda.l group_figures_x,x
    rep #$21
    adc.b menu_scratch_byte_5
    sta.w menu_task_across,y
    sep #$20
    lda.l group_figures_y,x
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_down+1,y
    lda.b #$D8
    sta.w menu_task_animation_bank,y
.L4:
    inx
    cpx.w #$0004
    bne .L3
    rep #$20
    lda.b menu_scratch_word_2
    clc
    adc.w #$0010
    sta.b menu_scratch_word_2
    lda.b menu_scratch_byte_5
    clc
    adc.w #$0050
    sta.b menu_scratch_byte_5
    sep #$20
    dec.b menu_scratch_row
    bne .L2
    lda.b #$00
    pha
    plb
    rts

; @routine C3:78EB MenuFigureOfCharacter
; WHAT IT DOES: Gives a task the pictures of a character's figure.
; HOW: Takes the number of his picture from the second byte of his record.
; WAITS: no.
; Entry: A is the character, Y the task's slot. Exit: nothing.
    %at($C378EB, $C3807F)
MenuFigureOfCharacter:
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    tax
    sep #$20
    tdc
    lda.w zero_word+1,x

; @routine C3:78FA MenuFigurePictures
; WHAT IT DOES: Gives a task the list of pictures of one figure.
; HOW: The table at D8:E917. The original comes back with the data bank set to $7E.
; WAITS: no.
; Entry: A is the picture's number, Y the task's slot. Exit: carry is the number's top bit.
    %at($C378FA, $C3808E)
MenuFigurePictures:
    asl a
    tax
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l figure_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    rts

; @routine C3:7A5F MenuFigureUpperTask
; WHAT IT DOES: Task: the figure of a character in no group. Also used on another screen.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: false when the task is finished.
    %at($C37A5F, $C381F3)
MenuFigureUpperTask:
    tax
    jmp.w (MenuFigureUpperStateTable,x)

; @routine C3:7A67 MenuFigureUpperBegin
; WHAT IT DOES: First state of such a figure: takes its pictures, adds the mark for one who may
; not be moved, and draws.
; HOW: The original loads 1 to say which kind of mark it wants, but the call after that puts the
; first picture's frame count in its place; as that is not 0 it does the same.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFigureUpperDraw.
    %at($C37A67, $C381FB)
MenuFigureUpperBegin:
    lda.b #$01
    tsb.b ending_names_end
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$01
    jsr.w MenuPicturesBegin
    jsr.w MenuFigureLockMark

; @routine C3:7A78 MenuFigureUpperDraw
; WHAT IT DOES: Second state of such a figure: draws it while bit 0 of $47 is set.
; HOW: Without the bit the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: false when the task is finished.
    %at($C37A78, $C3820C)
MenuFigureUpperDraw:
    lda.b ending_names_end
    and.b #$01
    beq .L1
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    clc
    rts

; @routine C3:7B42 MenuFigureGroupTask
; WHAT IT DOES: Task: the figure of a character in a group, and the marks for a character's states.
; HOW: Jump table of six states: 0 to 2 begin and go on with 3 to 5, which differ in
; the bit of $47 that they watch.
; WAITS: no.
; Entry: A is twice the state. Exit: false when the task is finished.
    %at($C37B42, $C382C9)
MenuFigureGroupTask:
    tax
    jmp.w (MenuFigureGroupStateTable,x)

; @routine C3:7B52 MenuFigureGroupBegin
; WHAT IT DOES: First state of a figure in a group: takes its pictures, adds the mark for one
; who may not be moved, and draws.
; HOW: Sets bit 0 of $47 and goes on with state 3.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFigureGroupDraw.
    %at($C37B52, $C382D9)
MenuFigureGroupBegin:
    lda.b #$01
    tsb.b ending_names_end
    ldx.b menu_task_slot
    lda.b #$03
    sta.w menu_task_state,x
    jsr.w MenuPicturesBegin
    tdc
    jsr.w MenuFigureLockMark
    bra MenuFigureGroupDraw

; @routine C3:7B66 MenuFigureBeginSecond
; WHAT IT DOES: The beginning for a picture that lasts until bit 1 of $47 is set.
; HOW: Goes on with state 4.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFigureUntilBit1.
    %at($C37B66, $C382ED)
MenuFigureBeginSecond:
    ldx.b menu_task_slot
    lda.b #$04
    sta.w menu_task_state,x
    jsr.w MenuPicturesBegin
    bra MenuFigureUntilBit1

; @routine C3:7B72 MenuFigureBeginThird
; WHAT IT DOES: The beginning for a picture that lasts until bit 2 of $47 is set.
; HOW: Goes on with state 5.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFigureUntilBit2.
    %at($C37B72, $C382F9)
MenuFigureBeginThird:
    ldx.b menu_task_slot
    lda.b #$05
    sta.w menu_task_state,x
    jsr.w MenuPicturesBegin
    bra MenuFigureUntilBit2

; @routine C3:7B7E MenuFigureGroupDraw
; WHAT IT DOES: Draws a figure in a group while bit 0 of $47 is set.
; HOW: Without the bit the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: false when the task is finished.
    %at($C37B7E, $C38305)
MenuFigureGroupDraw:
    lda.b ending_names_end
    and.b #$01
    beq .L1
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    clc
    rts

; @routine C3:7B8D MenuFigureUntilBit1
; WHAT IT DOES: Draws a picture until bit 1 of $47 is set; then draws it once more and ends.
; HOW: The two ways differ only in the answer to the task loop.
; WAITS: no.
; Entry: the task at $2D. Exit: false when the task is finished.
    %at($C37B8D, $C38314)
MenuFigureUntilBit1:
    lda.b ending_names_end
    and.b #$02
    beq MenuFigureDrawAndStay
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    clc
    rts

; @routine C3:7B9A MenuFigureDrawAndStay
; WHAT IT DOES: Draws a picture and keeps its task.
; HOW: The common end of the routines before and after it.
; WAITS: no.
; Entry: the task at $2D. Exit: true.
    %at($C37B9A, $C38321)
MenuFigureDrawAndStay:
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts

; @routine C3:7BA1 MenuFigureUntilBit2
; WHAT IT DOES: Draws a picture until bit 2 of $47 is set; then draws it once more and ends.
; HOW: As the one for bit 1.
; WAITS: no.
; Entry: the task at $2D. Exit: false when the task is finished.
    %at($C37BA1, $C38328)
MenuFigureUntilBit2:
    lda.b ending_names_end
    and.b #$04
    beq MenuFigureDrawAndStay
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    clc
    rts

; @routine C3:7BAE MenuFigureLockMark
; WHAT IT DOES: On the group screen: puts a mark over the figure of a character who may not be moved.
; HOW: Only in menu mode 4, and only if the character's bit is set in the word at $0202. The
; mark is a task of its own in group 3, of the same kind as the figure and at its place; its character
; is $FF, so that it does not get a mark itself. $374A has the slot of the figure that started it.
; WAITS: no.
; Entry: A is 0 for a figure in a group, anything else for one in none; its task at $2D. Exit:
; nothing.
    %at($C37BAE, $C38335)
MenuFigureLockMark:
    sta.b menu_scratch_row
    lda.w menu_request
    cmp.b #$04
    bne .L3
    ldx.b menu_task_slot
    tdc
    lda.w menu_task_own,x
    bmi .L3
    asl a
    rep #$20
    tax
    lda.l party_character_bits,x
    sta.b menu_scratch_address_1
    lda.w menu_operand_second
    and.b menu_scratch_address_1
    sep #$20
    beq .L3
    lda.b #$00
    pha
    plb
    lda.b menu_scratch_row
    bne .L1
    ldy.w #lo16(MenuFigureGroupTask)
    bra .L2
.L1:
    ldy.w #lo16(MenuFigureUpperTask)
.L2:
    lda.b #$03
    jsr.w MenuTaskStart
    lda.b #$7E
    pha
    plb
    lda.b #$FF
    sta.w menu_task_own,x
    ldy.w menu_task_started_by,x
    rep #$20
    lda.w menu_task_across,y
    sta.w menu_task_across,x
    lda.w menu_task_down,y
    sta.w menu_task_down,x
    lda.w #ver($EBA9,$EC33)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$D8
    sta.w menu_task_animation_bank,x
.L3:
    rts

; The jump table of MenuFigureUpperTask.
    %at($C37A63, $C381F7)
MenuFigureUpperStateTable:
    dw lo16(MenuFigureUpperBegin)
    dw lo16(MenuFigureUpperDraw)

; The jump table of MenuFigureGroupTask.
    %at($C37B46, $C382CD)
MenuFigureGroupStateTable:
    dw lo16(MenuFigureGroupBegin)
    dw lo16(MenuFigureBeginSecond)
    dw lo16(MenuFigureBeginThird)
    dw lo16(MenuFigureGroupDraw)
    dw lo16(MenuFigureUntilBit1)
    dw lo16(MenuFigureUntilBit2)
