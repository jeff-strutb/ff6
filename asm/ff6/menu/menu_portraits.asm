; Menu tasks that draw the four party members' portraits in the main menu.

; @routine C3:0A22 MenuPortraitFirst
; WHAT IT DOES: Starts the first party member's portrait.
; HOW: A task in group 3 at height $15; its slot is kept at $60.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C30A22, $C30A8D)
MenuPortraitFirst:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots
    phb
    lda.b #$7E
    pha
    plb
    ldy.b zero_word
    jsr.w MenuPortraitRowPlace
    ldy.b zero_word
    jsr.w MenuPortraitPicture
    rep #$20
    lda.w #$0015
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:0A4B MenuPortraitSecond
; WHAT IT DOES: Starts the second party member's portrait.
; HOW: A task in group 3 at height $45; its slot is kept at $61.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C30A4B, $C30AB6)
MenuPortraitSecond:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots+1
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$0001
    jsr.w MenuPortraitRowPlace
    ldy.w #$0001
    jsr.w MenuPortraitPicture
    rep #$20
    lda.w #$0045
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:0A76 MenuPortraitThird
; WHAT IT DOES: Starts the third party member's portrait.
; HOW: A task in group 3 at height $75; its slot is kept at $62.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C30A76, $C30AE1)
MenuPortraitThird:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots+2
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$0002
    jsr.w MenuPortraitRowPlace
    ldy.w #$0002
    jsr.w MenuPortraitPicture
    rep #$20
    lda.w #$0075
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:0AA1 MenuPortraitFourth
; WHAT IT DOES: Starts the fourth party member's portrait.
; HOW: A task in group 3 at height $A5; its slot is kept at $63.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C30AA1, $C30B0C)
MenuPortraitFourth:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots+3
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$0003
    jsr.w MenuPortraitRowPlace
    ldy.w #$0003
    jsr.w MenuPortraitPicture
    rep #$20
    lda.w #$00A5
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:0ACC MenuPortraitPicture
; WHAT IT DOES: Gives a portrait's task the picture of its party member.
; HOW: Bits 3 and 4 of the member's byte at $75 are his place in the party, for which the
; portraits were loaded; a table at C3:0AE9 has a picture list for each. A's high byte goes into
; the index, so it has to be 0.
; WAITS: no.
; Entry: A's high byte is to be 0, X the task, Y the member. Exit: carry clear.
    %at($C30ACC, $C30B37)
MenuPortraitPicture:
    phx
    phx
    tyx
    lda.b menu_party_flags,x
    and.b #$18
    lsr a
    lsr a
    tax
    rep #$20
    lda.l menu_portrait_pictures,x
    ply
    sta.w menu_task_animation,y
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,y
    plx
    rts

; @routine C3:0AF1 MenuPortraitRowPlace
; WHAT IT DOES: Puts a portrait where the member's battle row has it: further right for the
; back row.
; HOW: Bit 5 of the member's byte at $75 is the back row. While bit 1 of $45 is set all stand
; as in the back row.
; WAITS: no.
; Entry: X is the task, Y the member. Exit: A is the X place.
    %at($C30AF1, $C30B5C)
MenuPortraitRowPlace:
    phx
    tyx
    lda.b #$02
    bit.b menu_mode_flags
    bne .L1
    lda.b menu_party_flags,x
    bit.b #$20
    beq .L2
.L1:
    rep #$20
    lda.w #$001A
    bra .L3
.L2:
    rep #$20
    lda.w #$000E
.L3:
    plx
    sta.w menu_task_across,x
    sep #$20
    rts

; @routine C3:0B12 MenuPortraitTask
; WHAT IT DOES: Task: one party member's portrait.
; HOW: Jump table of five states: begin, stand, slide right, slide left, sliding.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C30B12, $C30B7D)
MenuPortraitTask:
    tax
    jmp.w (MenuPortraitStateTable,x)

; @routine C3:0B20 MenuPortraitBegin
; WHAT IT DOES: State 0 of a portrait: marks it as one that does not move with the layer, and
; draws it.
; HOW: Moves on to state 1.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPortraitStand.
    %at($C30B20, $C30B8B)
MenuPortraitBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_look,x

; @routine C3:0B2A MenuPortraitStand
; WHAT IT DOES: State 1 of a portrait: draws it until somebody asks it to go.
; HOW: The top bit of the task's byte at $35C9 is the asking.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C30B2A, $C30B95)
MenuPortraitStand:
    ldx.b menu_task_slot
    lda.w menu_task_own,x
    bmi .L1
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    clc
    rts

; @routine C3:0B38 MenuPortraitSlideRight
; WHAT IT DOES: State 2 of a portrait: sets it sliding to the back row's place.
; HOW: Twelve steps of one dot to the right.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPortraitSlide.
    %at($C30B38, $C30BA3)
MenuPortraitSlideRight:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$0001
    sta.w menu_task_bar_begin,x
    lda.w #$000C
    sta.w menu_task_counter,x
    sep #$20
    bra MenuPortraitSlide

; @routine C3:0B4C MenuPortraitSlideLeft
; WHAT IT DOES: State 3 of a portrait: sets it sliding to the front row's place.
; HOW: Twelve steps of one dot to the left.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuPortraitSlide.
    %at($C30B4C, $C30BB7)
MenuPortraitSlideLeft:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$FFFF
    sta.w menu_task_bar_begin,x
    lda.w #$000C
    sta.w menu_task_counter,x
    sep #$20

; @routine C3:0B5E MenuPortraitSlide
; WHAT IT DOES: State 4 of a portrait: moves it one step and draws it; after the last step it
; stands again.
; HOW: The steps left are at $3349, the step at $34CA.
; WAITS: no.
; Entry: the task at $2D. Exit: true, which keeps the task.
    %at($C30B5E, $C30BC9)
MenuPortraitSlide:
    ldx.b menu_task_slot
    lda.b #$04
    sta.w menu_task_state,x
    rep #$20
    lda.w menu_task_counter,x
    beq .L1
    lda.w menu_task_bar_begin,x
    clc
    adc.w menu_task_across,x
    sta.w menu_task_across,x
    dec.w menu_task_counter,x
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    sep #$20
    lda.b #$01
    sta.w menu_task_state,x
    jsr.w MenuTaskDraw
    sec
    rts

; The jump table of MenuPortraitTask.
    %at($C30B16, $C30B81)
MenuPortraitStateTable:
    dw lo16(MenuPortraitBegin)
    dw lo16(MenuPortraitStand)
    dw lo16(MenuPortraitSlideRight)
    dw lo16(MenuPortraitSlideLeft)
    dw lo16(MenuPortraitSlide)
