; The small figures of the party beside each saved game: which picture each one has.

; @routine C3:6F61 MenuSavedFiguresFirst
; WHAT IT DOES: Notes which pictures the party of the first saved game has.
; HOW: A sum of 0 at $91 means that there is no good game: four times nobody.
; WAITS: no.
; Entry: the saved game has been read into its place and its party found. Exit: nothing; the
; pictures are at $7E:AA71.
    %at($C36F61, $C376F5)
MenuSavedFiguresFirst:
    ldy.b menu_saved_first_sum
    beq .L4
    ldx.b zero_word
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuMemberPicture
    jsr.w MenuPictureByFlag
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.l menu_saved_figures,x
    inx
    cpx.w #$0004
    bne .L1
    rts
.L4:
    ldx.b zero_word
    bra MenuSavedFiguresNone

; @routine C3:6F84 MenuSavedFiguresNone
; WHAT IT DOES: Notes that a saved game has no figures.
; HOW: Four times $FF.
; WAITS: no.
; Entry: X is 0, 4 or 8 for the first, second or third game. Exit: nothing.
    %at($C36F84, $C37718)
MenuSavedFiguresNone:
    lda.b #$FF
    sta.l menu_saved_figures,x
    sta.l menu_saved_figures+1,x
    sta.l menu_saved_figures+2,x
    sta.l menu_saved_figures+3,x
    rts

; @routine C3:6F97 MenuMemberPicture
; WHAT IT DOES: Gives the number of the map picture that a party member wears.
; HOW: The second byte of his record, whose address is at $6D.
; WAITS: no.
; Entry: X is the place in the party. Exit: A is the picture.
    %at($C36F97, $C3772B)
MenuMemberPicture:
    phx
    rep #$20
    txa
    asl a
    tax
    ldy.b menu_member_records,x
    sep #$20
    plx
    lda.w zero_word+1,y
    rts

; @routine C3:6FA6 MenuPictureByFlag
; WHAT IT DOES: Puts picture $16 in place of picture $0E when a certain thing has happened.
; HOW: Bit 3 of the event flags at $1EA0.
; WAITS: no.
; Entry: A is the picture. Exit: A is the picture to show.
    %at($C36FA6, $C3773A)
MenuPictureByFlag:
    cmp.b #$0E
    bne .L2
    lda.w event_flags+32
    bit.b #$08
    beq .L1
    lda.b #$16
    bra .L2
.L1:
    lda.b #$0E
.L2:
    rts

; @routine C3:6FB8 MenuSavedFiguresSecond
; WHAT IT DOES: Notes which pictures the party of the second saved game has.
; HOW: As for the first, with the sum at $93 and the pictures at $7E:AA75.
; WAITS: no.
; Entry: the saved game has been read. Exit: nothing.
    %at($C36FB8, $C3774C)
MenuSavedFiguresSecond:
    ldy.b menu_saved_second_sum
    beq .L4
    ldx.b zero_word
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuMemberPicture
    jsr.w MenuPictureByFlag
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.l menu_saved_figures+4,x
    inx
    cpx.w #$0004
    bne .L1
    rts
.L4:
    ldx.w #$0004
    bra MenuSavedFiguresNone

; @routine C3:6FDC MenuSavedFiguresThird
; WHAT IT DOES: Notes which pictures the party of the third saved game has.
; HOW: As for the first, with the sum at $95 and the pictures at $7E:AA79.
; WAITS: no.
; Entry: the saved game has been read. Exit: nothing.
    %at($C36FDC, $C37770)
MenuSavedFiguresThird:
    ldy.b menu_saved_third_sum
    beq .L4
    ldx.b zero_word
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuMemberPicture
    jsr.w MenuPictureByFlag
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.l menu_saved_figures+8,x
    inx
    cpx.w #$0004
    bne .L1
    rts
.L4:
    ldx.w #$0008
    bra MenuSavedFiguresNone
