; The shop: the characters' figures under the goods, and the signs beside them.

; @routine C3:C09A ShopStartFigures
; WHAT IT DOES: Puts the figure of every character the party has under the goods.
; HOW: Makes the line of characters and the list of those in the party, then starts a task for
; each in group 2. The places are in two lists in this bank, seven to a row.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C09A, $C3CFF5)
ShopStartFigures:
    jsr.w ShopLineUp
    jsr.w ShopListParty
    tdc
    tax
.L1:
    lda.l menu_second_list,x
    bmi .L2
    phx
    pha
    lda.b #$02
    ldy.w #lo16(ShopFigureTask)
    jsr.w MenuTaskStart
    txy
    tdc
    pla
    sta.l menu_task_own,x
    asl a
    tax
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l figure_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    plx
    lda.l shop_figure_across,x
    sta.w menu_task_across,y
    lda.l shop_figure_down,x
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.b #$D8
    sta.w menu_task_animation_bank,y
    lda.b #$00
    pha
    plb
    inx
    bra .L1
.L2:
    rts

; @routine C3:C109 ShopLineUp
; WHAT IT DOES: Makes the line of the characters who are to be shown.
; HOW: Takes those of the sixteen records that the roster at $1EDC has and whose number is below
; 14, writes the numbers at $7E:9E09 on, and ends the line with $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C109, $C3D064)
ShopLineUp:
    ldx.w #$9E09
    stx.w WMADDL
    ldx.b zero_word
.L1:
    phx
    rep #$20
    txa
    asl a
    tax
    lda.w event_roster_first
    and.l character_bits,x
    beq .L2
    lda.l character_record_addresses,x
    tay
    tdc
    sep #$20
    lda.w zero_word,y
    cmp.b #$0E
    bcs .L2
    sta.w WMDATA
.L2:
    sep #$20
    plx
    inx
    cpx.w #$0010
    bne .L1
    lda.b #$FF
    sta.w WMDATA
    rts

; @routine C3:C141 ShopFigureTask
; WHAT IT DOES: Task: the figure of one character.
; HOW: Jump table of two states.
; WAITS: as the state does.
; Entry: A is twice the state. Exit: false ends the task, true keeps it.
    %at($C3C141, $C3D09C)
ShopFigureTask:
    tax
    jmp.w (ShopFigureStateTable,x)

; @routine C3:C149 ShopFigureBegin
; WHAT IT DOES: First state of a figure: keeps its list of pictures, marks it if he is in the
; party, and draws it.
; HOW: Sets bit 0 of $47, which keeps the figures and the signs going, and moves on to the next
; state. While bit 3 is set there are no marks.
; WAITS: for the part of a line outside the picture.
; Entry: the task at $2D. Exit: as ShopFigureDraw.
    %at($C3C149, $C3D0A4)
ShopFigureBegin:
    lda.b #$01
    tsb.b ending_names_end
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    rep #$20
    lda.w menu_task_animation,x
    sta.w menu_task_bar_begin,x
    sep #$20
    jsr.w MenuPicturesBegin
    lda.b ending_names_end
    and.b #$08
    bne .L1
    jsr.w ShopFigureMark
.L1:
    bra ShopFigureDraw

; @routine C3:C16A ShopFigureDraw
; WHAT IT DOES: Second state of a figure: he moves if he may wear the chosen one of the goods, and stands
; still if not.
; HOW: The list of pictures for moving is nine bytes behind the one for standing. The task ends
; when bit 0 of $47 is cleared.
; WAITS: for the part of a line outside the picture.
; Entry: the task at $2D. Exit: false ends the task, true keeps it.
    %at($C3C16A, $C3D0C5)
ShopFigureDraw:
    lda.b ending_names_end
    and.b #$01
    beq .L3
    ldx.b menu_task_slot
    lda.b ending_names_end
    and.b #$08
    bne .L1
    jsr.w ShopMayWear
    bcc .L1
    ldx.b menu_task_slot
    rep #$21
    lda.w menu_task_bar_begin,x
    adc.w #$0009
    bra .L2
.L1:
    ldx.b menu_task_slot
    rep #$20
    lda.w menu_task_bar_begin,x
.L2:
    sta.w menu_task_animation,x
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
.L3:
    clc
    rts

; @routine C3:C1CC ShopListParty
; WHAT IT DOES: Lists the characters in the party's four places.
; HOW: The records' addresses are at $6D on, 0 for none; the numbers go to $7E:9E01, $FF for none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C1CC, $C3D127)
ShopListParty:
    ldx.w #$9E01
    stx.w WMADDL
    ldx.b zero_word
.L1:
    rep #$20
    lda.w menu_member_records,x
    sep #$20
    beq .L2
    tay
    lda.w zero_word,y
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.w WMDATA
    inx
    inx
    cpx.w #$0008
    bne .L1
    rts

; @routine C3:C1F0 ShopFigureMark
; WHAT IT DOES: Puts a mark over a figure whose character is in the party.
; HOW: Looks for him in the four numbers at $7E:9E01 and starts a task in group 0 for each that
; fits, two dots above the figure's own place, which it finds by the slot kept at $374A.
; WAITS: no.
; Entry: the figure's task at $2D. Exit: nothing.
    %at($C3C1F0, $C3D14B)
ShopFigureMark:
    ldy.b zero_word
    ldx.b menu_task_slot
.L1:
    lda.w menu_task_own,x
    cmp.w shop_party,y
    bne .L2
    phx
    phy
    lda.b #$00
    pha
    plb
    lda.b #$00
    ldy.w #lo16(MenuFigureGroupTask)
    jsr.w MenuTaskStart
    lda.b #$7E
    pha
    plb
    tdc
    sta.w menu_task_own,x
    ldy.w menu_task_started_by,x
    rep #$20
    lda.w menu_task_across,y
    sta.w menu_task_across,x
    lda.w menu_task_down,y
    dec a
    dec a
    sta.w menu_task_down,x
    lda.w #ver($EBA9,$EC33)
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$D8
    sta.w menu_task_animation_bank,x
    ply
    plx
.L2:
    iny
    cpy.w #$0004
    bne .L1
    rts

; @routine C3:C23B ShopStartSigns
; WHAT IT DOES: Starts the signs that tell whether the chosen thing would make a character stronger.
; HOW: Fourteen tasks in group 4, one for each place in the line; those without a character draw
; nothing that the table of signs does not ask for.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C23B, $C3D196)
ShopStartSigns:
    tdc
    tay
.L1:
    phy
    lda.b #$04
    ldy.w #lo16(ShopSignTask)
    jsr.w MenuTaskStart
    ply
    tya
    sta.l menu_task_own,x
    iny
    cpy.w #$000E
    bne .L1
    rts

; @routine C3:C253 ShopSignTask
; WHAT IT DOES: Task: the sign beside one character.
; HOW: Jump table of two states.
; WAITS: as the state does.
; Entry: A is twice the state. Exit: false ends the task, true keeps it.
    %at($C3C253, $C3D1AE)
ShopSignTask:
    tax
    jmp.w (ShopSignStateTable,x)

; @routine C3:C25B ShopSignBegin
; WHAT IT DOES: First state of a sign: finds its place and goes on to draw it.
; HOW: The places are in two lists in bank $D8, seven to a row.
; WAITS: for the part of a line outside the picture.
; Entry: the task at $2D, the place in the line in its slot. Exit: as ShopSignDraw.
    %at($C3C25B, $C3D1B6)
ShopSignBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($EBCD,$EC57)
    sta.w menu_task_animation,x
    sta.w menu_task_bar_begin,x
    sep #$20
    inc.w menu_task_state,x
    lda.b #$D8
    sta.w menu_task_animation_bank,x
    tdc
    lda.w menu_task_own,x
    txy
    tax
    lda.l shop_sign_across,x
    sta.w menu_task_across,y
    lda.l shop_sign_down,x
    sta.w menu_task_down,y
    ldx.b menu_task_slot
    jsr.w MenuPicturesBegin

; @routine C3:C28B ShopSignDraw
; WHAT IT DOES: Second state of a sign: draws the one that fits the chosen thing.
; HOW: The four lists of pictures are twelve bytes apart: he wears it, it is better, worse, or the same.
; With no sign nothing is drawn. The task ends when bit 0 of $47 is cleared.
; WAITS: for the part of a line outside the picture.
; Entry: the task at $2D. Exit: false ends the task, true keeps it.
    %at($C3C28B, $C3D1E6)
ShopSignDraw:
    lda.b ending_names_end
    and.b #$01
    beq .L6
    ldx.b menu_task_slot
    tdc
    lda.w menu_task_own,x
    sta.b menu_scratch_byte_1
    jsr.w ShopSignFor
    beq .L5
    cmp.b #$01
    beq .L1
    cmp.b #$02
    beq .L3
    cmp.b #$04
    beq .L2
    ldx.b menu_task_slot
    rep #$21
    lda.w menu_task_bar_begin,x
    adc.w #$0018
    bra .L4
.L1:
    ldx.b menu_task_slot
    rep #$20
    lda.w menu_task_bar_begin,x
    bra .L4
.L2:
    ldx.b menu_task_slot
    rep #$21
    lda.w menu_task_bar_begin,x
    adc.w #$0024
    bra .L4
.L3:
    ldx.b menu_task_slot
    rep #$21
    lda.w menu_task_bar_begin,x
    adc.w #$000C
.L4:
    sta.w menu_task_animation,x
    sep #$20
    jsr.w MenuTaskDraw
.L5:
    sec
    rts
.L6:
    clc
    rts

; The jump table of ShopFigureTask.
    %at($C3C145, $C3D0A0)
ShopFigureStateTable:
    dw lo16(ShopFigureBegin)
    dw lo16(ShopFigureDraw)

; The jump table of ShopSignTask.
    %at($C3C257, $C3D1B2)
ShopSignStateTable:
    dw lo16(ShopSignBegin)
    dw lo16(ShopSignDraw)
