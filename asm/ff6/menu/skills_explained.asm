; The line at the top of a list that explains what the hand is on.

; @routine C3:56DF MenuExplainEsper
; WHAT IT DOES: Puts the explanation of the esper under the hand ready.
; HOW: Chooses the espers' texts and goes on with the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C356DF, $C35D3C)
MenuExplainEsper:
    jsr.w MenuHelpTextsEspers
    jmp.w MenuExplainListed

; @routine C3:56E5 MenuExplainSpell
; WHAT IT DOES: Puts the explanation of the spell under the hand ready.
; HOW: Chooses the spells' texts and goes on with the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C356E5, $C35D42)
MenuExplainSpell:
    jsr.w MenuHelpTextsSpells
    jmp.w MenuExplainListed

; @routine C3:56EB MenuExplainLore
; WHAT IT DOES: Puts the explanation of the lore under the hand ready.
; HOW: Its offsets and texts, then the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C356EB, $C35D48)
MenuExplainLore:
    ldx.w #ver($7A70,$FF3E)
    stx.b menu_scratch_address_1
    ldx.w #ver($77A0,$FE00)
    stx.b menu_scratch_address_2
if !JP == 0
    lda.b #$ED
else
    lda.b #$CF
endif
    sta.b menu_scratch_bank_1
    lda.b #$ED
    sta.b menu_scratch_bank_2
    jmp.w MenuExplainListed

; @routine C3:5700 MenuExplainSwordTech
; WHAT IT DOES: Puts the explanation of the sword skill under the hand ready.
; HOW: Its offsets and texts, then the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35700, $C35D5D)
MenuExplainSwordTech:
    ldx.w #$FFAE
    stx.b menu_scratch_address_1
    ldx.w #$FD00
    stx.b menu_scratch_address_2
    lda.b #$CF
    sta.b menu_scratch_bank_1
    lda.b #$CF
    sta.b menu_scratch_bank_2
    jmp.w MenuExplainListed

; @routine C3:5715 MenuExplainBlitz
; WHAT IT DOES: Puts the explanation of the blitz under the hand ready.
; HOW: Its offsets and texts, then the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35715, $C35D72)
MenuExplainBlitz:
    ldx.w #$FF9E
    stx.b menu_scratch_address_1
    ldx.w #$FC00
    stx.b menu_scratch_address_2
    lda.b #$CF
    sta.b menu_scratch_bank_1
    lda.b #$CF
    sta.b menu_scratch_bank_2
    jmp.w MenuExplainListed

; @routine C3:572A MenuExplainListed
; WHAT IT DOES: Copies the explanation of the entry under the hand to $7E:9EC9.
; HOW: The entry is read from the list at $7E:9D89 by the hand's choice at $4B.
; WAITS: no.
; Entry: the pointers at $E7 and $EB. Exit: nothing.
    %at($C3572A, $C35D87)
MenuExplainListed:
    ldx.w #$9EC9
    stx.w WMADDL
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x

; @routine C3:5738 MenuExplain
; WHAT IT DOES: Copies an explanation to where the work RAM port points, or a blank for none.
; HOW: $FF is none.
; WAITS: no.
; Entry: A is the number, its high byte 0. Exit: nothing.
    %at($C35738, $C35D95)
MenuExplain:
    cmp.b #$FF
    beq MenuExplainNothing

; @routine C3:573C MenuExplainNumber
; WHAT IT DOES: Finds the text of a number and copies it.
; HOW: A table of words at the pointer $E7 has the offsets.
; WAITS: no.
; Entry: A is the number. Exit: nothing.
    %at($C3573C, $C35D99)
MenuExplainNumber:
    rep #$20
    asl a
    tay
    lda.b [menu_scratch_address_1],y
    tay
    sep #$20

; @routine C3:5745 MenuExplainCopy
; WHAT IT DOES: Copies a text up to its end.
; HOW: A 0 ends it, unless the code before it is one of $1C to $1F: those take a number after
; them, which may be 0, so the copying goes on.
; WAITS: no.
; Entry: Y is the text's offset from the pointer at $EB. Exit: nothing.
    %at($C35745, $C35DA2)
MenuExplainCopy:
    lda.b [menu_scratch_address_2],y
    beq .L1
    sta.w WMDATA
    iny
    bra MenuExplainCopy
.L1:
    dey
    lda.b [menu_scratch_address_2],y
    iny
    cmp.b #$1C
    beq MenuExplainZeroNumber
    cmp.b #$1D
    beq MenuExplainZeroNumber
    cmp.b #$1E
    beq MenuExplainZeroNumber
    cmp.b #$1F
    beq MenuExplainZeroNumber

; @routine C3:5763 MenuExplainEnd
; WHAT IT DOES: Ends the copied text.
; HOW: Writes a 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35763, $C35DC0)
MenuExplainEnd:
    stz.w WMDATA
    rts

; @routine C3:5767 MenuExplainZeroNumber
; WHAT IT DOES: Copies a 0 that belongs to the code before it and goes on with the text.
; HOW: Writes it and returns to the copying one byte on.
; WAITS: no.
; Entry: Y is the 0's offset. Exit: nothing.
    %at($C35767, $C35DC4)
MenuExplainZeroNumber:
    stz.w WMDATA
    iny
    bra MenuExplainCopy

; @routine C3:576D MenuExplainNothing
; WHAT IT DOES: Makes the explanation a single blank.
; HOW: Writes $FF and the end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3576D, $C35DCA)
MenuExplainNothing:
    lda.b #$FF
    sta.w WMDATA
    bra MenuExplainEnd
