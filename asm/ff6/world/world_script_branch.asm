; The world map's script on foot: event flags, and jumps that hang on them, a button or the facing.

; @routine EE:7C06 WorldWalkScriptJumpIfAny
; WHAT IT DOES: Commands $AC to $B7: jumps in the script if any of one to eight event
; flags is as asked.
; HOW: The command's low three bits are the number of conditions less one. Each is a word:
; the flag's number, top bit set for a flag that must be on. The three bytes after them
; are where to go, counted from CA:0000. The first condition met jumps; if none is, the
; address is passed over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7C06, $EE7C00)
WorldWalkScriptJumpIfAny:
    sep #$20
    lda.b world_script_command
    and.b #$07
    inc a
    sta.b world_scratch_1
    ldy.b world_script_place
    rep #$20
    lda.b world_script_command
    and.w #$0007
    inc a
    asl a
    clc
    adc.b world_script_place
    sta.b world_script_place
.L1:
    rep #$20
    lda.b [world_script_pointer],y
    iny
    iny
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    and.w #$7FFF
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_2+1
    bmi .L2
    lda.w event_flags,x
    and.b world_scratch_3
    beq .L4
    bra .L3
.L2:
    lda.w event_flags,x
    and.b world_scratch_3
    bne .L4
.L3:
    dec.b world_scratch_1
    bne .L1
    ldy.b world_script_place
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldWalkScriptNext
.L4:
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    adc.b #$CA
    sta.b world_script_pointer+2
    ldy.b world_scratch_long_1
    sty.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldWalkScriptNext

; @routine EE:7C80 WorldWalkScriptJumpIfAll
; WHAT IT DOES: Commands $B8 to $BF: jumps in the script if all of one to eight event flags
; are as asked.
; HOW: Laid out like WorldWalkScriptJumpIfAny. The first condition not met passes over the
; address and ends the search.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7C80, $EE7C7A)
WorldWalkScriptJumpIfAll:
    sep #$20
    lda.b world_script_command
    and.b #$07
    inc a
    sta.b world_scratch_1
    ldy.b world_script_place
    rep #$20
    lda.b world_script_command
    and.w #$0007
    inc a
    asl a
    clc
    adc.b world_script_place
    sta.b world_script_place
.L1:
    rep #$20
    lda.b [world_script_pointer],y
    iny
    iny
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    and.w #$7FFF
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_2+1
    bmi .L2
    lda.w event_flags,x
    and.b world_scratch_3
    bne .L4
    bra .L3
.L2:
    lda.w event_flags,x
    and.b world_scratch_3
    beq .L4
.L3:
    dec.b world_scratch_1
    bne .L1
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    adc.b #$CA
    sta.b world_script_pointer+2
    ldy.b world_scratch_long_1
    sty.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldWalkScriptNext
.L4:
    ldy.b world_script_place
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldWalkScriptNext

; @routine EE:7D46 WorldWalkScriptSetFlag
; WHAT IT DOES: Command $C8: turns an event flag on.
; HOW: The word after the command is the flag's number: its low three bits the bit, the
; rest the byte from $1E80.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D46, $EE7D40)
WorldWalkScriptSetFlag:
    rep #$30
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    iny
    sty.b world_script_place
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.w event_flags,x
    ora.b world_scratch_3
    sta.w event_flags,x
    jmp.w WorldWalkScriptNext

; @routine EE:7D6F WorldWalkScriptClearFlag
; WHAT IT DOES: Command $C9: turns an event flag off.
; HOW: As WorldWalkScriptSetFlag, with the bit turned round in $5C first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D6F, $EE7D69)
WorldWalkScriptClearFlag:
    rep #$30
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    iny
    sty.b world_script_place
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_3
    eor.b #$FF
    sta.b world_scratch_3
    lda.w event_flags,x
    and.b world_scratch_3
    sta.w event_flags,x
    jmp.w WorldWalkScriptNext

; @routine EE:7EA7 WorldWalkScriptJumpUnlessButton
; WHAT IT DOES: Command $D4: jumps in the script unless a button is held.
; HOW: The button is the top bit of $08, which is A if $08 is laid out as the pad's own
; low byte. The address is three bytes, counted from CA:0000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7EA7, $EE7EA1)
WorldWalkScriptJumpUnlessButton:
    sep #$20
    lda.b world_buttons_new
    bit.b #$80
    bne .L1
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    adc.b #$CA
    sta.b world_script_pointer+2
    ldx.b world_scratch_long_1
    stx.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldWalkScriptNext
.L1:
    ldy.b world_script_place
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldWalkScriptNext

; @routine EE:7EDB WorldWalkScriptJumpUnlessFacing
; WHAT IT DOES: Command $D5: jumps in the script unless the party faces the way given.
; HOW: A byte for the facing (0 up, 1 right, 2 down, 3 left), then the address. Unlike the
; other jumps this one does not add $CA to the bank, so the address must be a whole one;
; that looks like an oversight of the original.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7EDB, $EE7ED5)
WorldWalkScriptJumpUnlessFacing:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    sty.b world_script_place
    cmp.b world_party_facing
    bne .L1
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldWalkScriptNext
.L1:
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    sta.b world_script_pointer+2
    ldy.b world_scratch_long_1
    sty.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldWalkScriptNext
