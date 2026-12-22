; The fixed texts of the battle's menu windows: names, labels, the scale of the SwdTech gauge.

; @routine C1:4584 BattleGfxWorstCondition
; WHAT IT DOES: Picks the one condition that is shown for a party member who has several.
; HOW: The first bit set in the four status bytes, each from bit 7 down.
; WAITS: no.
; Entry: the member's display record, 32 bytes apart. Exit: the condition's number, $1F
; for the last one or for none.
    %at($C14584, $C1455F)
BattleGfxWorstCondition:
    rep #$20
    lda.w member_roulette_barred,x
    beq .L3
    xba
    ldx.w #$0000
.L1:
    asl a
    bcs .L2
    inx
    cpx.w #$0010
    bne .L1
.L2:
    txa
    sep #$20
    rts
.L3:
    lda.w party_display_records+17,x
    ldx.w #$0010
    xba
.L4:
    asl a
    bcs .L5
    inx
    cpx.w #$001F
    bne .L4
.L5:
    txa
    sep #$20
    rts

if !JP == 0
; @routine C1:45B0 BattleGfxRecordOfLine
; WHAT IT DOES: Finds the display record of the member on a line of the party window.
; HOW: The member's number times 32. The Japanese version has no such routine and takes
; line and member for the same.
; WAITS: no.
; Entry: the line. Exit: carry set and X the record's offset; carry clear for an empty
; line, X then the line.
    %at($C145B0, $C145B0)
BattleGfxRecordOfLine:
    tax
    lda.w party_window_order,x
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    sec
    rts
.L1:
    clc
    rts
endif

; @routine C1:45C0 BattleGfxDrawConditions
; WHAT IT DOES: Draws the conditions of the four party members, one name each.
; HOW: Puts the condition's number into each line of text $21 and draws it. The US version
; goes by the order of the party window and stops at the first empty line.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C145C0, $C1458B)
BattleGfxDrawConditions:
    lda.b #$21
    jsr.w BattleGfxLoadText
    tdc
if !JP == 0
    jsr.w BattleGfxRecordOfLine
    bcc .L1
else
    tax
endif
    jsr.w BattleGfxWorstCondition
    sta.w fixed_text_codes+1
if !JP == 0
    lda.b #$01
    jsr.w BattleGfxRecordOfLine
    bcc .L1
else
    ldx.w #$0020
endif
    jsr.w BattleGfxWorstCondition
    sta.w fixed_text_codes+4
if !JP == 0
    lda.b #$02
    jsr.w BattleGfxRecordOfLine
    bcc .L1
else
    ldx.w #$0040
endif
    jsr.w BattleGfxWorstCondition
    sta.w fixed_text_codes+7
if !JP == 0
    lda.b #$03
    jsr.w BattleGfxRecordOfLine
    bcc .L1
else
    ldx.w #$0060
endif
    jsr.w BattleGfxWorstCondition
    sta.w fixed_text_codes+10
.L1:
    jmp.w BattleGfxDrawWindowText

; @routine C1:49FE BattleGfxDrawFixedTexts
; WHAT IT DOES: Draws all texts of the menu windows at the start of a battle: enemies,
; names, hit points, gauges, the Row and Def. labels and the scale of the SwdTech gauge.
; HOW: One after the other. The scale's figures 1 to 8 are white up to the number of
; techniques known and gray after it: each takes its attributes from a run of eight white
; and seven gray ones, begun the sooner the fewer are known. $2020 is that number less one.
; WAITS: no.
; Entry: nothing. Exit: A as the last drawing left it.
    %at($C149FE, $C149AB)
BattleGfxDrawFixedTexts:
    jsr.w BattleGfxDrawEnemyNames
    jsr.w BattleGfxDrawPartyNames
    jsr.w BattleGfxDrawPartyHp
    jsr.w BattleGfxDrawPartyBothHp
    jsr.w BattleGfxDrawRowAndDefend
    lda.b #$1E
    jsr.w BattleGfxLoadText
    ldx.w menu_member
    lda.b #$07
    sec
    sbc.w swordtechs_beyond_first
    tax
    tdc
    tay
.L1:
    lda.l tech_figure_colors,x
    sta.w fixed_text_codes+3,y
    inx
    iny
    iny
    iny
    cpy.w #$0018
    bne .L1
    jsr.w BattleGfxDrawWindowText
    jmp.w BattleGfxDrawPartyGauges

; @routine C1:4A5E BattleGfxDrawEnemyNames
; WHAT IT DOES: Draws the names of the enemies.
; HOW: Text 0.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C14A5E, $C149FD)
BattleGfxDrawEnemyNames:
    tdc
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4A65 BattleGfxDrawRowAndDefend
; WHAT IT DOES: Draws the small windows' words Row and Def.
; HOW: Clears both places, 35 tiles each, and draws texts 8 and 9.
; WAITS: no.
; Entry: nothing. Exit: A as the last drawing left it.
    %at($C14A65, $C14A04)
BattleGfxDrawRowAndDefend:
    tdc
    tax
    rep #$20
    lda.w #$01FF
.L1:
    sta.w drawn_word_row,x
    sta.w drawn_word_defend,x
    inx
    inx
    cpx.w #$0046
    bne .L1
    tdc
    sep #$20
    lda.b #$08
    jsr.w BattleGfxLoadText
    jsr.w BattleGfxDrawWindowText
    lda.b #$09
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4A8C BattleGfxDrawPartyNames
; WHAT IT DOES: Draws the names of the party's members.
; HOW: Text 1.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14A8C, $C14A2B)
BattleGfxDrawPartyNames:
    lda.b #$01
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4B20 BattleGfxDrawPartyHp
; WHAT IT DOES: Draws the hit points of the party's members.
; HOW: Text 2.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14B20, $C14ABF)
BattleGfxDrawPartyHp:
    lda.b #$02
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4B48 BattleGfxDrawPartyBothHp
; WHAT IT DOES: Draws hit points and maximum of the party's members.
; HOW: Text 7.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: nothing.
    %at($C14B48, $C14AE7)
BattleGfxDrawPartyBothHp:
    lda.b #$07
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4B50 BattleGfxDrawPartyGauges
; WHAT IT DOES: Draws the waiting gauges of the party's members.
; HOW: Text 3.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14B50, $C14AEF)
BattleGfxDrawPartyGauges:
    lda.b #$03
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4E57 BattleGfxLoadText
; WHAT IT DOES: Makes one of the fixed texts ready to be drawn: its codes, where in work
; RAM the letters go and how wide its lines are.
; HOW: Copies 64 bytes, more than any text has, from the list at C2:E09A to $56D5, where
; numbers can be put into it. The place and the width are entries of four bytes at
; C2:DF12. The letters get attributes $21.
; WAITS: no.
; Entry: the text's number; the high byte of A is 0. $0000 is zero.
; Exit: $21, the attributes. $88D7 to $88DC are what the drawing takes.
    %at($C14E57, $C14E3E)
BattleGfxLoadText:
    pha
    asl a
    tax
    lda.b #$C2
    sta.b display_scratch_2
    rep #$20
    lda.l fixed_text_list,x
    sta.b display_scratch_1
    ldy.b zero_word
.L1:
    lda.b [display_scratch_1],y
    sta.w fixed_text_codes,y
    iny
    iny
    cpy.w #$0040
    bne .L1
    tdc
    sep #$20
    pla
    asl a
    asl a
    tax
    lda.l fixed_text_places,x
    sta.w window_text_map_place
    lda.l fixed_text_places+1,x
    sta.w window_text_map_place+1
    lda.l fixed_text_places+2,x
    sta.w window_text_width
    lda.b #$21
    sta.w window_text_attributes_start
    ldx.w #$56D5
    stx.w window_text_address
    rts
