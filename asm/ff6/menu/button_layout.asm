; Reading the pads: the player's own button layout, new presses, and buttons that repeat.

; @routine C3:A424 MenuPadsSetup
; WHAT IT DOES: Sets how soon and how fast held buttons repeat, and takes in the button layout.
; HOW: Any button repeats after 8 frames, then every 3; A alone has its own count, 32 frames
; first. Bit 6 of $1D54 says that the player has a layout of his own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A424, $C3AC4F)
MenuPadsSetup:
    lda.b #$08
    sta.w buttons_first_wait_from
    lda.b #$03
    sta.w buttons_repeat_wait_from
    sta.w button_a_repeat_wait
    lda.b #$20
    sta.w button_a_first_wait
    lda.w config_other
    and.b #$40
    beq .L1
    jsr.w MenuPadsOwnLayout
    rtl
.L1:
    jsr.w MenuPadsUsualLayout
    rtl

; @routine C3:A445 MenuPadsReadMember
; WHAT IT DOES: Reads the pad of the player who steers a party member, for the battle.
; HOW: With the setting for two players, the members whose bit is set in $1D4F are the second
; pad's. Then new presses, repeats, and the slower repeat of A.
; WAITS: no.
; Entry: the member at $0201. Exit: the buttons at $04 to $0D.
    %at($C3A445, $C3AC70)
MenuPadsReadMember:
    lda.w config_other
    bpl .L1
    tdc
    lda.w menu_operand
    tax
    lda.w second_pad_members
    and.l party_member_bits,x
    bne .L2
.L1:
    ldx.w JOY1L
    bra .L3
.L2:
    ldx.w JOY2L
    bra .L3
.L3:
    jsr.w MenuPadsTranslate
    jsr.w MenuPadsRepeat
    jsr.w MenuPadsRepeatA
    jmp.w MenuPadsRestore

; @routine C3:A46E MenuPadsRead
; WHAT IT DOES: Reads the first pad for the menu, with repeats.
; HOW: New presses, then repeats.
; WAITS: no.
; Entry: nothing. Exit: the buttons at $04 to $0D.
    %at($C3A46E, $C3AC99)
MenuPadsRead:
    ldx.w JOY1L
    jsr.w MenuPadsTranslate
    jsr.w MenuPadsRepeat
    jmp.w MenuPadsRestore

; @routine C3:A47A MenuPadsReadPlain
; WHAT IT DOES: Reads the first pad without repeats, for the field.
; HOW: New presses only.
; WAITS: no.
; Entry: nothing. Exit: the buttons at $04 to $09 and $0C.
    %at($C3A47A, $C3ACA5)
MenuPadsReadPlain:
    ldx.w JOY1L
    jsr.w MenuPadsTranslate
    jmp.w MenuPadsRestore

; @routine C3:A483 MenuPadsTranslate
; WHAT IT DOES: Turns a pad's buttons into what the player's layout has them do, and finds which
; are new.
; HOW: The scratch places it needs are put aside at $0213. The buttons of the last frame, without
; the pad's mark bits, stay at $E0 for the repeats. New is what is held now and was not then.
; $04 gets the bare buttons of both pads.
; WAITS: no.
; Entry: X is the pad's buttons. Exit: $06 the buttons held, $08 the new ones, $0C those held for
; the next time.
    %at($C3A483, $C3ACAE)
MenuPadsTranslate:
    ldy.b menu_scratch_byte_1
    sty.w pads_scratch_kept
    ldy.b menu_scratch_address_1
    sty.w pads_scratch_kept+2
    ldy.b menu_scratch_bank_1
    sty.w pads_scratch_kept+4
    ldy.b menu_scratch_address_2
    sty.w pads_scratch_kept+6
    stx.b menu_scratch_address_2
    rep #$20
    lda.b menu_buttons_before
    and.w #$FFF0
    sta.b menu_scratch_byte_1
    jsr.w MenuPadsLayout
    lda.b menu_buttons_before
    eor.w #$FFFF
    and.b menu_buttons_held
    sta.b menu_buttons_new
    ldy.b menu_buttons_held
    sty.b menu_buttons_before
    lda.w JOY1L
    ora.w JOY2L
    sta.b pads_bare_buttons
    sep #$20
    rts

; @routine C3:A4BD MenuPadsRepeat
; WHAT IT DOES: Makes held buttons come again and again.
; HOW: As long as the same buttons are held, $0227 counts the first wait down and then $0228 the
; time between repeats; when it is over, $0A gets all buttons held. In all other frames $0A gets
; the new ones. Any change starts both counts again.
; WAITS: no.
; Entry: the buttons at $06 and $08, those of the last frame at $E0. Exit: $0A.
    %at($C3A4BD, $C3ACE8)
MenuPadsRepeat:
    rep #$20
    lda.b menu_buttons_held
    and.w #$FFF0
    cmp.b menu_scratch_byte_1
    sep #$20
    bne .L2
    lda.w buttons_first_wait
    beq .L1
    dec.w buttons_first_wait
    bne .L3
.L1:
    dec.w buttons_repeat_wait
    bne .L3
    lda.w buttons_repeat_wait_from
    sta.w buttons_repeat_wait
    ldy.b menu_buttons_held
    sty.b menu_buttons_repeating
    bra .L4
.L2:
    lda.w buttons_first_wait_from
    sta.w buttons_first_wait
    lda.w buttons_repeat_wait_from
    sta.w buttons_repeat_wait
.L3:
    ldy.b menu_buttons_new
    sty.b menu_buttons_repeating
.L4:
    rts

; @routine C3:A4F6 MenuPadsRepeatA
; WHAT IT DOES: Gives A its own slower repeat, and lets X, L and R come only once.
; HOW: While A is held $0225 counts 32 frames and $0226 the time between repeats; when that is over
; A is added to $0A, whose low byte then stays as the common repeat made it. In all other frames
; the low byte of $0A is that of the new buttons.
; WAITS: no.
; Entry: the buttons at $06 and $08. Exit: $0A.
    %at($C3A4F6, $C3AD21)
MenuPadsRepeatA:
    lda.b menu_buttons_held
    bit.b #$80
    beq .L2
    lda.w button_a_first_wait
    beq .L1
    dec.w button_a_first_wait
    bne .L3
.L1:
    dec.w button_a_repeat_wait
    bne .L3
    lda.w buttons_repeat_wait_from
    sta.w button_a_repeat_wait
    lda.b #$80
    tsb.b menu_buttons_repeating
    bra .L4
.L2:
    lda.b #$20
    sta.w button_a_first_wait
    lda.w buttons_repeat_wait_from
    sta.w button_a_repeat_wait
.L3:
    lda.b menu_buttons_new
    sta.b menu_buttons_repeating
.L4:
    rts

; @routine C3:A527 MenuPadsRestore
; WHAT IT DOES: Puts back the scratch places that reading the pads used.
; HOW: Four words from $0213 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A527, $C3AD52)
MenuPadsRestore:
    ldy.w pads_scratch_kept
    sty.b menu_scratch_byte_1
    ldy.w pads_scratch_kept+2
    sty.b menu_scratch_address_1
    ldy.w pads_scratch_kept+4
    sty.b menu_scratch_bank_1
    ldy.w pads_scratch_kept+6
    sty.b menu_scratch_address_2
    tdc
    rtl

; @routine C3:A541 MenuPadsLayout
; WHAT IT DOES: Builds the buttons as the layout has them from the pad's own.
; HOW: The directions go over as they are. Then pair after pair, A and B, X and Y, L and R, Start
; and Select: each pair has one byte of the layout, the first button in its high four bits.
; WAITS: no.
; Entry: the pad's buttons at $EB. Exit: the layout's at $06.
    %at($C3A541, $C3AD6C)
MenuPadsLayout:
    lda.b menu_scratch_address_2
    and.w #$0F00
    sta.b menu_buttons_held
    lda.w #$0080
    sta.b menu_scratch_address_1
    lda.w #$8000
    sta.b menu_scratch_bank_1
    ldy.b zero_word
    jsr.w MenuPadsLayoutPair
    lda.w #$0040
    sta.b menu_scratch_address_1
    lda.w #$4000
    sta.b menu_scratch_bank_1
    iny
    jsr.w MenuPadsLayoutPair
    lda.w #$0020
    sta.b menu_scratch_address_1
    lda.w #$0010
    sta.b menu_scratch_bank_1
    iny
    jsr.w MenuPadsLayoutPair
    lda.w #$1000
    sta.b menu_scratch_address_1
    lda.w #$2000
    sta.b menu_scratch_bank_1
    iny
    jmp.w MenuPadsLayoutPair

; @routine C3:A581 MenuPadsLayoutPair
; WHAT IT DOES: Adds what two buttons do, if they are held.
; HOW: The four bits for each in the layout pick a word from the eight at C3:A5B4: Start, A, B, X,
; Y, L, R, Select.
; WAITS: no.
; Entry: Y is the pair's number; the buttons' own bits at $E7 and $E9, the pad at $EB. Exit: bits
; added at $06.
    %at($C3A581, $C3ADAC)
MenuPadsLayoutPair:
    lda.b menu_scratch_address_2
    bit.b menu_scratch_address_1
    beq .L1
    tdc
    sep #$20
    lda.w button_layout,y
    and.b #$F0
    rep #$20
    lsr a
    lsr a
    lsr a
    tax
    lda.l button_works,x
    tsb.b menu_buttons_held
.L1:
    lda.b menu_scratch_address_2
    bit.b menu_scratch_bank_1
    beq .L2
    tdc
    sep #$20
    lda.w button_layout,y
    and.b #$0F
    rep #$20
    asl a
    tax
    lda.l button_works,x
    tsb.b menu_buttons_held
.L2:
    rts

; @routine C3:A5C4 MenuPadsOwnLayout
; WHAT IT DOES: Takes the player's own button layout.
; HOW: Four bytes from the saved settings at $1D50.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A5C4, $C3ADEF)
MenuPadsOwnLayout:
    ldy.w config_button_layout
    sty.w button_layout
    ldy.w config_button_layout+2
    sty.w button_layout+2
    rts

; @routine C3:A5D1 MenuPadsUsualLayout
; WHAT IT DOES: Takes the usual button layout, in which every button does its own work.
; HOW: The bytes $12, $34, $56 and $06. The last gives Select the number 6, that of R.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A5D1, $C3ADFC)
MenuPadsUsualLayout:
    ldy.w #$3412
    sty.w button_layout
    ldy.w #$0656
    sty.w button_layout+2
    rts
