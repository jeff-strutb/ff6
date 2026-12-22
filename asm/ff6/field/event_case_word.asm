; Event commands that ask something and leave the answer in the case word, and the
; script's own numbers. The case word at $1EB4 is also event flags $1A0 to $1AF.

; @routine C0:B39E EventAskWhichParty
; WHAT IT DOES: Event command $E4: makes the number of the party in play the case.
; HOW: Shifts a bit up as often as $1A6D says, and clears the word's high byte.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B39E, $C0B2D3)
EventAskWhichParty:
    tdc
    sta.w event_case_word+1
    lda.w party_number
    inc a
    tax
    lda.b #$01
.L1:
    dex
    beq .L2
    asl a
    bra .L1
.L2:
    sta.w event_case_word
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B3B7 EventAskWhoIsInParties
; WHAT IT DOES: Event command $E3: marks in the case word the characters that are in any party.
; HOW: Looks at the party number in the objects of the sixteen characters, eight for each byte.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B3B7, $C0B2EC)
EventAskWhoIsInParties:
    tdc
    sta.w event_case_word
    sta.w event_case_word+1
    ldx.b zero_word
    txy
.L1:
    lda.w object_flags,y
    and.b #$07
    beq .L2
    lda.w event_case_word
    ora.l bit_table,x
    sta.w event_case_word
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L1
    ldx.b zero_word
    txy
.L3:
    lda.w object_flags_second_eight,y
    and.b #$07
    beq .L4
    lda.w event_case_word+1
    ora.l bit_table,x
    sta.w event_case_word+1
.L4:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L3
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B40B EventAskWhoIsHere
; WHAT IT DOES: Event command $DE: marks in the case word the characters of the party in play.
; HOW: Compares the party number in each character's object with the one at $1A6D.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B40B, $C0B340)
EventAskWhoIsHere:
    tdc
    sta.w event_case_word
    sta.w event_case_word+1
    ldx.b zero_word
    txy
.L1:
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    lda.w event_case_word
    ora.l bit_table,x
    sta.w event_case_word
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L1
    ldx.b zero_word
    txy
.L3:
    lda.w object_flags_second_eight,y
    and.b #$07
    cmp.w party_number
    bne .L4
    lda.w event_case_word+1
    ora.l bit_table,x
    sta.w event_case_word+1
.L4:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L3
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B465 EventAskWhoExists
; WHAT IT DOES: Event command $DF: marks in the case word the characters that have been made.
; HOW: Looks at bit 6 of each character's object.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B465, $C0B39A)
EventAskWhoExists:
    tdc
    sta.w event_case_word
    sta.w event_case_word+1
    ldx.b zero_word
    txy
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    lda.w event_case_word
    ora.l bit_table,x
    sta.w event_case_word
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L1
    ldx.b zero_word
    txy
.L3:
    lda.w object_flags_second_eight,y
    and.b #$40
    beq .L4
    lda.w event_case_word+1
    ora.l bit_table,x
    sta.w event_case_word+1
.L4:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0008
    bne .L3
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B4B9 EventAskWhoLeads
; WHAT IT DOES: Event command $E2: marks in the case word the character at the head of the party.
; HOW: Of the characters in the party in play, finds the one with the lowest place, and
; takes its bit from a table of words. With nobody in the party $1E is used as it was
; found (an original slip).
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B4B9, $C0B3EE)
EventAskWhoLeads:
    lda.b #$20
    sta.b field_scratch_1
    ldy.b zero_word
    tyx
.L1:
    lda.w character_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    lda.w character_flags,y
    and.b #$18
    cmp.b field_scratch_1
    bcs .L2
    sta.b field_scratch_1
    stx.b field_scratch_3
.L2:
    inx
    iny
    cpy.w #$0010
    bne .L1
    rep #$20
    lda.b field_scratch_3
    asl a
    tax
    lda.l bit_word_table,x
    sta.w event_case_word
    tdc
    sep #$20
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B513 EventAskFirstRoster
; WHAT IT DOES: Event command $E0: makes the first of the two rosters kept among the event
; flags the case word.
; HOW: Copies the word at $1EDC, which is event flags $2E0 to $2EF, one for each character.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B513, $C0B448)
EventAskFirstRoster:
    ldx.w event_roster_first
    stx.w event_case_word
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B51E EventAskSecondRoster
; WHAT IT DOES: Event command $E1: makes the second of the two rosters kept among the
; event flags the case word.
; HOW: Copies the word at $1EDE, event flags $2F0 to $2FF: the characters whose levels
; count when a new one's level is set.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0B51E, $C0B453)
EventAskSecondRoster:
    ldx.w event_roster_second
    stx.w event_case_word
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B529 EventNumberSet
; WHAT IT DOES: Event command $E8: sets one of the script's numbers.
; HOW: They are words at $1FC2.
; WAITS: no.
; Entry: acc, whose high byte goes on; which number in $EB, the value in $EC.
; Exit: what the event loop hands back.
    %at($C0B529, $C0B45E)
EventNumberSet:
    lda.b event_parameters
    asl a
    tay
    rep #$20
    lda.b event_parameters+1
    sta.w event_numbers,y
    tdc
    sep #$20
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:B53C EventNumberAdd
; WHAT IT DOES: Event command $E9: adds to one of the script's numbers.
; HOW: A sum over 65535 becomes the word at $0002, which is always $FFFF.
; WAITS: no.
; Entry: acc, whose high byte goes on; which number in $EB, the addend in $EC.
; Exit: what the event loop hands back.
    %at($C0B53C, $C0B471)
EventNumberAdd:
    lda.b event_parameters
    asl a
    tay
    rep #$21
    lda.w event_numbers,y
    adc.b event_parameters+1
    bcc .L1
    lda.b all_ones_word
.L1:
    sta.w event_numbers,y
    tdc
    sep #$20
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:B556 EventNumberSubtract
; WHAT IT DOES: Event command $EA: takes from one of the script's numbers.
; HOW: A difference below zero becomes zero.
; WAITS: no.
; Entry: acc, whose high byte goes on; which number in $EB, what to take in $EC.
; Exit: what the event loop hands back.
    %at($C0B556, $C0B48B)
EventNumberSubtract:
    lda.b event_parameters
    asl a
    tay
    rep #$20
    lda.w event_numbers,y
    sec
    sbc.b event_parameters+1
    bcs .L1
    lda.b zero_word
.L1:
    sta.w event_numbers,y
    tdc
    sep #$20
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:B571 EventNumberCompare
; WHAT IT DOES: Event command $EB: compares one of the script's numbers with a value.
; HOW: The case is 0 if they are the same, 1 if the number is more, 2 if it is less.
; WAITS: no.
; Entry: acc, whose high byte goes on; which number in $EB, the value in $EC.
; Exit: what the event loop hands back.
    %at($C0B571, $C0B4A6)
EventNumberCompare:
    lda.b event_parameters
    asl a
    tay
    ldx.w event_numbers,y
    cpx.b event_parameters+1
    bcc .L1
    beq .L2
    lda.b #$02
    bra .L3
.L1:
    lda.b #$04
    bra .L3
.L2:
    lda.b #$01
.L3:
    sta.w event_case_word
    stz.w event_case_word+1
    lda.b #$04
    jmp.w EventNextCommand
