; The Japanese version's screen where each button gets its job, and the clearing of kept hands.

if !JP
; @routine_jp C3:4B68 MenuButtonsDrawFourth
; WHAT IT DOES: Draws the fourth line of the button screen: the six jobs, the chosen one white.
; HOW: The low half of $1D51 chooses the text from the list for this line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B68, $C34B68)
MenuButtonsDrawFourth:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$5063
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout+1
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l button_4_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif

if !JP
; @routine_jp C3:4B8A MenuButtonsDrawFifth
; WHAT IT DOES: Draws the fifth line of the button screen.
; HOW: The high half of $1D52 chooses the text.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B8A, $C34B8A)
MenuButtonsDrawFifth:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$506F
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout+2
    and.b #$F0
    lsr a
    lsr a
    lsr a
    tax
    rep #$20
    lda.l button_5_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif

if !JP
; @routine_jp C3:4BAE MenuButtonsDrawSixth
; WHAT IT DOES: Draws the sixth line of the button screen.
; HOW: The low half of $1D52 chooses the text.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34BAE, $C34BAE)
MenuButtonsDrawSixth:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$507B
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout+2
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l button_6_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif

if !JP
; @routine_jp C3:4BD0 MenuButtonsDrawSeventh
; WHAT IT DOES: Draws the seventh line of the button screen.
; HOW: The low half of $1D53 chooses the text.
; WAITS: no.
; Entry: nothing. Exit: carry as the last text leaves it.
    %at($C34BD0, $C34BD0)
MenuButtonsDrawSeventh:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$5087
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout+3
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l button_7_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif

if !JP
; @routine_jp C3:4BF2 MenuButtonsChange
; WHAT IT DOES: Changes the job of the button whose line the hand is on.
; HOW: A jump table over the seven lines.
; WAITS: no.
; Entry: the hand's line at $4B; the pad's left or right at $0B. Exit: nothing.
    %at($C34BF2, $C34BF2)
MenuButtonsChange:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuButtonsChangeTable,x)
endif

if !JP
; @routine_jp C3:4C08 MenuButtonsChangeFirst
; WHAT IT DOES: Changes the first line's job by one and draws the line again.
; HOW: The high half of $1D50; right goes up to 6, left down to 1, and at the end nothing happens.
; WAITS: no.
; Entry: right in bit 0 of $0B, else it is left. Exit: nothing.
    %at($C34C08, $C34C08)
MenuButtonsChangeFirst:
    lda.w config_button_layout
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w config_button_layout
    and.b #$0F
    ora.b menu_scratch_byte_1
    sta.w config_button_layout
    jmp.w MenuButtonsLineFirst
endif

if !JP
; @routine_jp C3:4C44 MenuButtonsChangeSecond
; WHAT IT DOES: Changes the second line's job by one and draws the line again.
; HOW: The low half of $1D50.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34C44, $C34C44)
MenuButtonsChangeSecond:
    lda.w config_button_layout
    and.b #$0F
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.w config_button_layout
    and.b #$F0
    ora.b menu_scratch_byte_1
    sta.w config_button_layout
    jmp.w MenuButtonsLineSecond
endif

if !JP
; @routine_jp C3:4C74 MenuButtonsChangeThird
; WHAT IT DOES: Changes the third line's job by one and draws the line again.
; HOW: The high half of $1D51.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34C74, $C34C74)
MenuButtonsChangeThird:
    lda.w config_button_layout+1
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w config_button_layout+1
    and.b #$0F
    ora.b menu_scratch_byte_1
    sta.w config_button_layout+1
    jmp.w MenuButtonsLineThird
endif

if !JP
; @routine_jp C3:4CB0 MenuButtonsChangeFourth
; WHAT IT DOES: Changes the fourth line's job by one and draws the line again.
; HOW: The low half of $1D51.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34CB0, $C34CB0)
MenuButtonsChangeFourth:
    lda.w config_button_layout+1
    and.b #$0F
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.w config_button_layout+1
    and.b #$F0
    ora.b menu_scratch_byte_1
    sta.w config_button_layout+1
    jmp.w MenuButtonsDrawFourth
endif

if !JP
; @routine_jp C3:4CE0 MenuButtonsChangeFifth
; WHAT IT DOES: Changes the fifth line's job by one and draws the line again.
; HOW: The high half of $1D52.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34CE0, $C34CE0)
MenuButtonsChangeFifth:
    lda.w config_button_layout+2
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w config_button_layout+2
    and.b #$0F
    ora.b menu_scratch_byte_1
    sta.w config_button_layout+2
    jmp.w MenuButtonsDrawFifth
endif

if !JP
; @routine_jp C3:4D1C MenuButtonsChangeSixth
; WHAT IT DOES: Changes the sixth line's job by one and draws the line again.
; HOW: The low half of $1D52.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34D1C, $C34D1C)
MenuButtonsChangeSixth:
    lda.w config_button_layout+2
    and.b #$0F
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.w config_button_layout+2
    and.b #$F0
    ora.b menu_scratch_byte_1
    sta.w config_button_layout+2
    jmp.w MenuButtonsDrawSixth
endif

if !JP
; @routine_jp C3:4D4C MenuButtonsChangeSeventh
; WHAT IT DOES: Changes the seventh line's job by one and draws the line again.
; HOW: The low half of $1D53.
; WAITS: no.
; Entry: as MenuButtonsChangeFirst. Exit: nothing.
    %at($C34D4C, $C34D4C)
MenuButtonsChangeSeventh:
    lda.w config_button_layout+3
    and.b #$0F
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .J2
    lda.b menu_scratch_byte_1
    cmp.b #$06
    beq .J1
    inc.b menu_scratch_byte_1
    bra .J4
.J1:
    rts
.J2:
    lda.b menu_scratch_byte_1
    cmp.b #$01
    beq .J3
    dec.b menu_scratch_byte_1
    bra .J4
.J3:
    rts
.J4:
    lda.w config_button_layout+3
    and.b #$F0
    ora.b menu_scratch_byte_1
    sta.w config_button_layout+3
    jmp.w MenuButtonsDrawSeventh
endif

if !JP
; @routine_jp C3:4D7C MenuButtonsCheck
; WHAT IT DOES: Tells if every one of the six jobs has a button, without which the screen may
; not be left.
; HOW: Lays the seven settings out from $7E:9D89, one to a byte, and looks for 1 to 6 in turn.
; WAITS: no.
; Entry: nothing. Exit: A 0 with zero set if all are there, else 7 with zero clear.
    %at($C34D7C, $C34D7C)
MenuButtonsCheck:
    lda.w config_button_layout
    and.b #$0F
    sta.l menu_list_entries
    lda.w config_button_layout
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.l menu_counted_list
    lda.w config_button_layout+1
    and.b #$0F
    sta.l menu_counted_list+1
    lda.w config_button_layout+1
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.l menu_counted_list+2
    lda.w config_button_layout+2
    and.b #$0F
    sta.l menu_counted_list+3
    lda.w config_button_layout+2
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.l menu_counted_list+4
    lda.w config_button_layout+3
    and.b #$0F
    sta.l menu_counted_list+5
    lda.b #$01
    sta.b menu_scratch_byte_1
    ldy.b zero_word
.J1:
    ldx.b zero_word
.J2:
    lda.l menu_list_entries,x
    cmp.b menu_scratch_byte_1
    beq .J3
    inx
    cpx.w #$0007
    bne .J2
    txa
    rts
.J3:
    inc.b menu_scratch_byte_1
    iny
    cpy.w #$0006
    bne .J1
    tdc
    rts
endif

; @routine C3:48F7 MenuForgetHands
; WHAT IT DOES: Forgets where the hand was left in every menu list.
; HOW: Clears 31 bytes from $022B.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348F7, $C34DE9)
MenuForgetHands:
    tdc
    tax
.L1:
    sta.w menu_main_hand_place,x
    inx
    cpx.w #$001F
    bne .L1
    rts

; The jump table of MenuButtonsChange.
if !JP
    %at($C34BFA, $C34BFA)
MenuButtonsChangeTable:
    dw lo16(MenuButtonsChangeFirst)
    dw lo16(MenuButtonsChangeSecond)
    dw lo16(MenuButtonsChangeThird)
    dw lo16(MenuButtonsChangeFourth)
    dw lo16(MenuButtonsChangeFifth)
    dw lo16(MenuButtonsChangeSixth)
    dw lo16(MenuButtonsChangeSeventh)
endif
