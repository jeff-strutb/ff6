; Event commands for what the party owns: items, money, espers and learned skills.

; @routine C0:ACF0 EventGiveItem
; WHAT IT DOES: Event command $80: gives the party an item.
; HOW: Leaves the item's number in $1A for the routine that chests use too.
; WAITS: no.
; Entry: acc goes on; the item in $EB. Exit: what the event loop hands back.
    %at($C0ACF0, $C0AC25)
EventGiveItem:
    lda.b event_parameters
    sta.b field_scratch_1
    jsr.w FieldAddItem
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:ACFC FieldAddItem
; WHAT IT DOES: Puts one of an item in the party's bag.
; HOW: If the item has a slot its number goes up, to 99 at most. If not, the first empty
; slot takes it. The search for an empty slot has no end of its own: 256 slots are more
; than there are items.
; WAITS: no.
; Entry: the item in $1A. Exit: nothing.
    %at($C0ACFC, $C0AC31)
FieldAddItem:
    ldx.b zero_word
.L1:
    lda.w bag_items,x
    cmp.b field_scratch_1
    beq .L4
    inx
    cpx.w #$0100
    bne .L1
    ldx.b zero_word
.L2:
    lda.w bag_items,x
    cmp.b #$FF
    beq .L3
    inx
    bra .L2
.L3:
    lda.b field_scratch_1
    sta.w bag_items,x
    lda.b #$01
    sta.w bag_counts,x
    rts
.L4:
    lda.w bag_counts,x
    cmp.b #$63
    beq .L5
    inc.w bag_counts,x
.L5:
    rts

; @routine C0:AD2D EventTakeItem
; WHAT IT DOES: Event command $81: takes one of an item away from the party.
; HOW: Counts the item's slot down, and empties the slot when none is left. An item the
; party does not have is passed over.
; WAITS: no.
; Entry: acc goes on; the item in $EB. Exit: what the event loop hands back.
    %at($C0AD2D, $C0AC62)
EventTakeItem:
    ldx.b zero_word
.L1:
    lda.w bag_items,x
    cmp.b event_parameters
    beq .L2
    inx
    cpx.w #$0100
    bne .L1
    bra .L3
.L2:
    dec.w bag_counts,x
    lda.w bag_counts,x
    bne .L3
    lda.b #$FF
    sta.w bag_items,x
.L3:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:AD50 EventGiveMoney
; WHAT IT DOES: Event command $84: gives the party money, up to 9,999,999.
; HOW: A 24-bit sum. The cap is tested byte and word apart: a sum whose top byte is over
; $98 but whose low word is under $967F passes uncapped (an original slip).
; WAITS: no.
; Entry: the amount in $EB. Exit: what the event loop hands back.
    %at($C0AD50, $C0AC85)
EventGiveMoney:
    rep #$21
    lda.w party_money
    adc.b event_parameters
    sta.w party_money
    tdc
    sep #$20
    adc.w party_money+2
    sta.w party_money+2
    cmp.b #$98
    bcc .L1
    ldx.w party_money
    cpx.w #$967F
    bcc .L1
    ldx.w #$967F
    stx.w party_money
    lda.b #$98
    sta.w party_money+2
.L1:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AD7F EventTakeMoney
; WHAT IT DOES: Event command $85: has the party pay, or notes that it cannot.
; HOW: Event flag $1BE (bit 6 of $1EB7) is cleared, and set again if the money is not
; enough; then nothing is taken. "Not enough" is seen by the 24-bit difference having
; gone below zero, that is a top byte of $A0 or more.
; WAITS: no.
; Entry: the price in $EB. Exit: what the event loop hands back.
    %at($C0AD7F, $C0ACB4)
EventTakeMoney:
    lda.w event_flags+55
    and.b #$BF
    sta.w event_flags+55
    rep #$20
    lda.w party_money
    sec
    sbc.b event_parameters
    sta.b field_scratch_pointer
    tdc
    sep #$20
    lda.w party_money+2
    sbc.b #$00
    sta.b field_scratch_pointer+2
    cmp.b #$A0
    bcc .L1
    lda.w event_flags+55
    ora.b #$40
    sta.w event_flags+55
    bra .L2
.L1:
    ldx.b field_scratch_pointer
    stx.w party_money
    lda.b field_scratch_pointer+2
    sta.w party_money+2
.L2:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:ADB8 EventGiveEsper
; WHAT IT DOES: Event command $86: gives the party an esper.
; HOW: The script names espers from $36 up. One bit for each at $1A69; the number is
; left in $EB without its base.
; WAITS: no.
; Entry: acc, whose high byte goes on; the esper in $EB. Exit: what the event loop hands back.
    %at($C0ADB8, $C0ACED)
EventGiveEsper:
    lda.b event_parameters
    sec
    sbc.b #$36
    sta.b event_parameters
    and.b #$07
    tax
    lda.b event_parameters
    lsr a
    lsr a
    lsr a
    tay
    lda.w espers_owned,y
    ora.l bit_table,x
    sta.w espers_owned,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:ADD7 EventTakeEsper
; WHAT IT DOES: Event command $87: takes an esper from the party, and off whoever wears it.
; HOW: Clears its bit at $1A69, then empties the esper slot of each of the sixteen
; characters that has it.
; WAITS: no.
; Entry: acc, whose high byte goes on; the esper in $EB, from $36 up.
; Exit: what the event loop hands back.
    %at($C0ADD7, $C0AD0C)
EventTakeEsper:
    lda.b event_parameters
    sec
    sbc.b #$36
    sta.b event_parameters
    jsr.w FieldSplitFlagNumber
    lda.w espers_owned,y
    and.l bit_clear_table,x
    sta.w espers_owned,y
    ldy.b zero_word
.L1:
    lda.w character_step_healing_stat+2,y
    cmp.b event_parameters
    bne .L2
    lda.b #$FF
    sta.w character_step_healing_stat+2,y
.L2:
    rep #$21
    tya
    adc.w #$0025
    tay
    tdc
    sep #$20
    cpy.w #$0250
    bne .L1
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:AE0D EventTeachSpell
; WHAT IT DOES: Marks a spell as fully learned by a character. No command leads here.
; HOW: 54 bytes for each character at $1A6E, one for each spell; $FF is learned.
; WAITS: no.
; Entry: acc, whose high byte is that of the spell's number (0); the character in $EB, the
; spell in $EC. Exit: nothing.
    %at($C0AE0D, $C0AD42)
EventTeachSpell:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$36
    sta.w WRMPYB
    lda.b event_parameters+1
    rep #$21
    nop
    adc.w RDMPYL
    tax
    tdc
    sep #$20
    lda.b #$FF
    sta.w spells_known,x
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AFF8 EventTeachAllSwordSkills
; WHAT IT DOES: Event command $8F: teaches all eight sword skills.
; HOW: One bit for each at $1CF7.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0AFF8, $C0AF2D)
EventTeachAllSwordSkills:
    lda.b #$FF
    sta.w sword_techniques_known
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B002 EventTeachLastBlitz
; WHAT IT DOES: Event command $90: teaches the eighth and last blitz.
; HOW: Sets the top bit of $1D28, which has one bit for each.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B002, $C0AF37)
EventTeachLastBlitz:
    lda.w blitzes_known
    ora.b #$80
    sta.w blitzes_known
    lda.b #$01
    jmp.w EventNextCommand
