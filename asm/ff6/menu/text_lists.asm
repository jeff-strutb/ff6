; Lists of texts written one after the other.

; @routine C3:69BA MenuTextList
; WHAT IT DOES: Writes a list of texts of this bank into the tile maps.
; HOW: Each word of the list is a text's address; each text begins with its place.
; WAITS: no.
; Entry: X is the list's address in bank $C3, Y its size in bytes; the attribute at $29. Exit: carry set.
    %at($C369BA, $C3712C)
MenuTextList:
    stx.b menu_scratch_word_1
    sty.b menu_scratch_address_3
    lda.b #$C3
    sta.b menu_scratch_word_2
    ldy.b zero_word
.L1:
    rep #$20
    lda.b [menu_scratch_word_1],y
    sta.b menu_scratch_address_1
    phy
    sep #$20
if !JP == 0
    lda.b #$C3
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    ply
    iny
    iny
    cpy.b menu_scratch_address_3
    bne .L1
    rts
else
    lda.b #$C3
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    ply
    iny
    iny
    cpy.b menu_scratch_address_3
    bne .L1
    rts
endif

if !JP
; @routine_jp C3:714E MenuTextListTall
; WHAT IT DOES: The same for texts whose letters have voicing marks above them.
; HOW: Calls the writer that uses two tiles to a letter. The carry it takes is of no account, as every
; text has letters.
; WAITS: no.
; Entry: X is the list's address in bank $C3, Y its size in bytes; the attribute at $29. Exit: carry set.
    %at($C3714E, $C3714E)
MenuTextListTall:
    stx.b menu_scratch_word_1
    sty.b menu_scratch_address_3
    lda.b #$C3
    sta.b menu_scratch_word_2
    ldy.b zero_word
.J1:
    rep #$20
    lda.b [menu_scratch_word_1],y
    sta.b menu_scratch_address_1
    phy
    sep #$20
    lda.b #$C3
    sta.b menu_scratch_bank_1
    jsr.w MenuTextTall
    ply
    iny
    iny
    cpy.b menu_scratch_address_3
    bne .J1
    rts
endif
