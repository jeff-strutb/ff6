; Bits that stand for battlers, espers and the like: counting them, finding them, choosing.

; @routine C2:51F0 BattleHighestBit
; WHAT IT DOES: Which bit of a byte is the highest one set.
; HOW: Counts shifts until nothing is left. Nothing set gives 0, as bit 0 does. With a 16-bit A
; it looks through all sixteen.
; WAITS: no.
; Entry: the bits. Exit: the number of the bit, in X.
    %at($C251F0, $C251D8)
BattleHighestBit:
    ldx.b #$00
.L1:
    lsr a
    beq .L2
    inx
    bra .L1
.L2:
    rts

; @routine C2:51F9 BattleSlotOfBit
; WHAT IT DOES: Whose bit this is: the last battler with a bit in the word.
; HOW: Tries the battlers' own bits at battler_bit from the last monster down.
; WAITS: no.
; Entry: the bits. Exit: the battler's slot in Y, $FE when no bit is anybody's.
    %at($C251F9, $C251E1)
BattleSlotOfBit:
    phx
    php
    rep #$20
    sep #$10
    ldx.b #$12
.L1:
    bit.w battler_bit,x
    bne .L2
    dex
    dex
    bpl .L1
.L2:
    txy
    plp
    plx
    rts

; @routine C2:520E BattleCountBits
; WHAT IT DOES: Counts the bits that are set, so how many battlers are meant.
; HOW: Shifts them out one by one. With a 16-bit A it counts characters and monsters together.
; WAITS: no.
; Entry: the bits. Exit: how many, in X.
    %at($C2520E, $C251F6)
BattleCountBits:
    ldx.b #$00
.L1:
    lsr a
    bcc .L2
    inx
.L2:
    bne .L1
    rts

; @routine C2:5217 BattleBitInTable
; WHAT IT DOES: Where the flag of a number lies in a table of bits.
; HOW: The byte is the number divided by 8, with the carry as the number's ninth bit.
; WAITS: no.
; Entry: the number; its ninth bit. Exit: the bit; the byte's place in X.
    %at($C25217, $C251FF)
BattleBitInTable:
    phy
    pha
    ror a
    lsr a
    lsr a
    tax
    pla
    and.b #$07
    tay
    lda.b #$00
    sec
.L1:
    rol a
    dey
    bpl .L1
    ply
    rts

; @routine C2:522A BattlePickOneBit
; WHAT IT DOES: Picks one of the set bits at random: one target of several.
; HOW: Counts them, takes a random number below that and steps up to that bit. The bits stay at
; battle_scratch_1.
; WAITS: no.
; Entry: the bits. Exit: the one picked, 0 when there is none.
    %at($C2522A, $C25212)
BattlePickOneBit:
    phy
    php
    rep #$20
    sta.b battle_scratch_1
    jsr.w BattleCountBits
    txa
    beq .L2
    jsr.w BattleRandomBelow
    tax
    sec
    tdc
.L1:
    rol a
    bit.b battle_scratch_1
    beq .L1
    dex
    bpl .L1
.L2:
    plp
    ply
    rts

; @routine C2:5247 BattlePickByWeights
; WHAT IT DOES: Picks one of up to four things by chance, some likelier than others: how a
; battle begins, or how the monsters stand.
; HOW: Four weights lie together at C2:5269, each less one. A thing whose bit is off weighs
; nothing. The sums so far go to states_to_set_1, the first in the highest place, and a random number
; below the last sum is held against them. With no bit on at all the search would run on past
; the four; its callers always leave one.
; WAITS: no.
; Entry: the bits, from $80 for the first thing down to $10; where the four weights begin.
; Exit: which was picked in X, 3 for the first down to 0 for the last; A's high byte is the
; bits moved up by four.
    %at($C25247, $C2522F)
BattlePickByWeights:
    phy
    xba
    lda.b #$00
    ldy.b #$03
.L1:
    xba
    asl a
    xba
    bcc .L2
    adc.l pick_weights,x
.L2:
    sta.w states_to_set_1,y
    inx
    dey
    bpl .L1
    jsr.w BattleRandomBelow
    ldx.b #$04
.L3:
    dex
    cmp.b states_to_set_1,x
    bcs .L3
    ply
    rts
