; Menu tasks that draw the hands and the arrow beside a list that scrolls.

; @routine C3:07B0 MenuHandTaskStart
; WHAT IT DOES: Starts the task that draws the hand.
; HOW: Task routine C3:07B8, in group 1.
; WAITS: no.
; Entry: nothing. Exit: carry as the starting leaves it.
    %at($C307B0, $C30833)
MenuHandTaskStart:
    lda.b #$01
    ldy.w #lo16(MenuHandTask)
    jmp.w MenuTaskStart

; @routine C3:07B8 MenuHandTask
; WHAT IT DOES: Task: the hand that shows the player's choice.
; HOW: Jump table of two states. MenuHandTaskStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C307B8, $C3083B)
MenuHandTask:
    tax
    jmp.w (MenuHandTaskStateTable,x)

; @routine C3:07C0 MenuHandTaskBegin
; WHAT IT DOES: First state of the hand: takes its picture, then draws.
; HOW: Pictures in ROM, next state, and the mark that keeps it from moving with the layer.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuHandTaskDraw.
    %at($C307C0, $C30843)
MenuHandTaskBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($088D,$0912)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_look,x

; @routine C3:07DC MenuHandTaskDraw
; WHAT IT DOES: Second state of the hand: draws it where the choice is.
; HOW: Ends when neither of bits 1 and 2 of $46 is set. While bit 2 of $45 is off the hand is
; hidden; otherwise it goes to the place at $55 and $57.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C307DC, $C3085F)
MenuHandTaskDraw:
    lda.b menu_hands_shown
    and.b #$06
    beq .L2
    lda.b menu_mode_flags
    bit.b #$04
    beq .L1
    ldx.b menu_task_slot
    rep #$20
    lda.b menu_hand_place_x
    sta.w menu_task_across,x
    lda.b menu_hand_place_y
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuTaskDraw
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C3:07FF MenuChosenHandTask
; WHAT IT DOES: Task: the blinking hand left on a first choice while a second is made.
; HOW: Jump table of four states: 0 and 2 begin, 1 follows a list that scrolls, 3 one that
; moves sideways. MenuChosenHandStart and MenuChosenHandStartAbove start it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C307FF, $C30882)
MenuChosenHandTask:
    tax
    jmp.w (MenuChosenHandStateTable,x)

; @routine C3:080B MenuChosenHandBegin
; WHAT IT DOES: First state of the blinking hand: takes its pictures and draws.
; HOW: Sets bit 0 of $46, which keeps the task going, and moves on to the next state.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuChosenHandScroll.
    %at($C3080B, $C3088E)
MenuChosenHandBegin:
    ldx.b menu_task_slot
    lda.b #$01
    tsb.b menu_hands_shown
    rep #$20
    lda.w #ver($0896,$091B)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    lda.b #$01
    sta.w menu_task_look,x
    inc.w menu_task_state,x

; @routine C3:082B MenuChosenHandScroll
; WHAT IT DOES: Draws the blinking hand on a chosen row and moves it with the list.
; HOW: The scroll at $41 is taken from its height each frame. When a list scrolls (bits 6 and 7
; of $46) it is hidden unless its row is among those shown: the row at $28 must lie from the
; first one at $4A to nine below it. The Japanese version's lists there have two entries to a row, so
; it compares entry numbers.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C3082B, $C308AE)
MenuChosenHandScroll:
    lda.b menu_hands_shown
    bit.b #$01
    beq MenuChosenHandEnd
    ldx.b menu_task_slot
    rep #$20
    lda.b menu_list_scroll_moved
    eor.w #$FFFF
    inc a
    clc
    adc.w menu_task_down,x
    sta.w menu_task_down,x
    sep #$20
    lda.b menu_hands_shown
    and.b #$C0
    beq .L1
    lda.b menu_chosen_number
if !JP == 0
    sta.b menu_scratch_byte_2
else
    and.b #$FE
endif
    inc a
    sta.b menu_scratch_byte_1
    lda.b menu_list_first_row
if !JP
    asl a
endif
    clc
if !JP == 0
    adc.b #$09
    cmp.b menu_scratch_byte_2
else
    adc.b #$13
    cmp.b menu_scratch_byte_1
endif
    bcc .L2
    lda.b menu_list_first_row
if !JP
    asl a
endif
    cmp.b menu_scratch_byte_1
    bcs .L2
.L1:
    jsr.w MenuTaskDraw
.L2:
    sec
    rts

; @routine C3:0865 MenuChosenHandEnd
; WHAT IT DOES: Ends the blinking hand's task.
; HOW: The two states that follow the chosen row jump here when bit 0 of $46 is off; false tells
; the task loop to free the slot.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C30865, $C308EA)
MenuChosenHandEnd:
    clc
    rts

; @routine C3:0867 MenuChosenHandSideways
; WHAT IT DOES: Draws the blinking hand on a page that slides sideways.
; HOW: The movement at $97 is taken from its X place each frame; it is drawn only while that is
; below 256.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C30867, $C308EC)
MenuChosenHandSideways:
    lda.b menu_hands_shown
    bit.b #$01
    beq MenuChosenHandEnd
    ldx.b menu_task_slot
    rep #$20
    lda.b menu_page_slide_moved
    eor.w #$FFFF
    inc a
    clc
    adc.w menu_task_across,x
    sta.w menu_task_across,x
    sep #$20
    ldy.w menu_task_across,x
    cpy.w #$0100
    bcs .L1
    jsr.w MenuTaskDraw
.L1:
    sec
    rts

; @routine C3:089F MenuAllHandsStart
; WHAT IT DOES: Puts a hand beside every party member, for something used on all of them.
; HOW: The places are at $85, X and Y a byte each; a member whose X is 0 is not there. Each hand
; is a task of its own in group 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3089F, $C30924)
MenuAllHandsStart:
    tdc
    tax
.L1:
    lda.b menu_all_hands_places,x
    beq .L2
    phx
    lda.b #$01
    ldy.w #lo16(MenuAllHandsTask)
    jsr.w MenuTaskStart
    txy
    plx
    lda.b #$7E
    pha
    plb
    lda.b menu_all_hands_places,x
    sta.w menu_task_across,y
    lda.b menu_all_hands_places+1,x
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.b #$00
    pha
    plb
.L2:
    inx
    inx
    cpx.w #$0008
    bne .L1
    rts

; @routine C3:08D1 MenuAllHandsTask
; WHAT IT DOES: Task: one of the blinking hands beside all members.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C308D1, $C30956)
MenuAllHandsTask:
    tax
    jmp.w (MenuAllHandsStateTable,x)

; @routine C3:08D9 MenuAllHandsBegin
; WHAT IT DOES: First state of such a hand: takes its pictures and draws.
; HOW: Sets bit 3 of $46, which keeps these tasks going, and moves on to the next state.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuAllHandsDraw.
    %at($C308D9, $C3095E)
MenuAllHandsBegin:
    ldx.b menu_task_slot
    lda.b #$08
    tsb.b menu_hands_shown
    rep #$20
    lda.w #ver($0896,$091B)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_look,x

; @routine C3:08F9 MenuAllHandsDraw
; WHAT IT DOES: Second state of such a hand: draws it until bit 3 of $46 is cleared.
; HOW: The place was set when the task was started.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C308F9, $C3097E)
MenuAllHandsDraw:
    lda.b menu_hands_shown
    bit.b #$08
    beq .L1
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts
.L1:
    clc
    rts

; @routine C3:0908 MenuListArrowDirections
; WHAT IT DOES: Finds which ways a list can still scroll.
; HOW: Bits 6 and 7 of $46 are both set; at the first row bit 6, up, goes off, and at the last
; one, which is at $5C, bit 7, down.
; WAITS: no.
; Entry: the first row shown at $4A. Exit: nothing.
    %at($C30908, $C3098D)
MenuListArrowDirections:
    lda.b #$C0
    tsb.b menu_hands_shown
    lda.b menu_list_first_row
    bne .L1
    lda.b #$40
    trb.b menu_hands_shown
.L1:
    lda.b menu_list_first_row
    cmp.b menu_list_last_first_row
    bne .L2
    lda.b #$80
    trb.b menu_hands_shown
.L2:
    rts

; @routine C3:091F MenuListArrowStart
; WHAT IT DOES: Starts the arrow at the right edge that shows where in a list one is.
; HOW: A task in group 3 at X $E8. The caller sets its top place and how far a row moves it.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot, carry as the starting leaves it.
    %at($C3091F, $C309A4)
MenuListArrowStart:
    lda.b #$03
    ldy.w #lo16(MenuListArrowTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #$00E8
    sta.l menu_task_across,x
    sep #$20
    rts

; @routine C3:0933 MenuListArrowStartMiddle
; WHAT IT DOES: The same for a list in the left half of the screen.
; HOW: X is $78, in the Japanese version $70.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C30933, $C309B8)
MenuListArrowStartMiddle:
    lda.b #$03
    ldy.w #lo16(MenuListArrowTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($0078,$0070)
    sta.l menu_task_across,x
    sep #$20
    rts

; @routine C3:0947 MenuListArrowTask
; WHAT IT DOES: Task: the arrow beside a list.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C30947, $C309CC)
MenuListArrowTask:
    tax
    jmp.w (MenuListArrowStateTable,x)

; @routine C3:094F MenuListArrowBegin
; WHAT IT DOES: First state of the arrow: takes its pictures and draws.
; HOW: Sets bits 6 and 7 of $46, which keep the task going, and moves on to the next state.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuListArrowDraw.
    %at($C3094F, $C309D4)
MenuListArrowBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($09E3,$0A4E)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin
    lda.b #$C0
    tsb.b menu_hands_shown

; @routine C3:096A MenuListArrowDraw
; WHAT IT DOES: Second state of the arrow: draws it as high as the list is scrolled, pointing up,
; down or both ways.
; HOW: The height is the first row shown at $4A times the task's step (8 bits of fraction),
; plus its top place. The multiplier takes the row as signed, so the US version adds $70 for
; rows from 128 on. Bits 6 and 7 of $46 choose the picture from a table at C3:09DB. The task
; ends when both bits are clear. The Japanese version leaves the height's upper byte in the
; index of that table; it is 0 for any height on the screen, so nothing comes of it.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C3096A, $C309EF)
MenuListArrowDraw:
    lda.b menu_hands_shown
    and.b #$C0
    beq .L4
    ldx.b menu_task_slot
    jsr.w MenuListArrowDirections
.L1:
    lda.l HVBJOY
    and.b #$40
    beq .L1
    lda.w menu_task_bar_step,x
    sta.l M7A
    lda.w menu_task_bar_step+1,x
    sta.l M7A
    lda.b menu_list_first_row
    sta.l M7B
    sta.l M7B
if !JP == 0
    lda.b menu_list_first_row
    bmi .L2
endif
    tdc
    lda.l MPYM
    rep #$21
    adc.w menu_task_bar_begin,x
    sta.w menu_task_down,x
    sep #$20
if !JP == 0
    bra .L3
.L2:
    tdc
    lda.l MPYM
    rep #$21
    adc.w #$0070
    clc
    adc.w menu_task_bar_begin,x
    sta.w menu_task_down,x
    sep #$20
.L3:
    tdc
endif
    lda.b menu_hands_shown
    and.b #$C0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    txy
    tax
    rep #$20
    lda.l menu_list_arrow_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
.L4:
    clc
    rts

; The jump table of MenuHandTask.
    %at($C307BC, $C3083F)
MenuHandTaskStateTable:
    dw lo16(MenuHandTaskBegin)
    dw lo16(MenuHandTaskDraw)

; The jump table of MenuChosenHandTask.
    %at($C30803, $C30886)
MenuChosenHandStateTable:
    dw lo16(MenuChosenHandBegin)
    dw lo16(MenuChosenHandScroll)
    dw lo16(MenuChosenHandBegin)
    dw lo16(MenuChosenHandSideways)

; The jump table of MenuAllHandsTask.
    %at($C308D5, $C3095A)
MenuAllHandsStateTable:
    dw lo16(MenuAllHandsBegin)
    dw lo16(MenuAllHandsDraw)

; The jump table of MenuListArrowTask.
    %at($C3094B, $C309D0)
MenuListArrowStateTable:
    dw lo16(MenuListArrowBegin)
    dw lo16(MenuListArrowDraw)
