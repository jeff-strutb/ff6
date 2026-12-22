; What time does in battle: ailments that wear off, those that bite, and the doom that runs out.

; @routine C2:5A83 BattleClockServeOne
; WHAT IT DOES: One tick of the battle's clock. Each tick serves one of the ten battlers
; or does one of six things for everybody.
; HOW: The low 4 bits of the counter at $3A91 choose. 10 to 15 go through the table at
; C2:5AFA. A battler who is there adds his speed at $3ADD to $3ADC and only goes on when
; that wraps: a stopped one counts his stop down, and the last count lifts it. Otherwise
; the doom count at $3B05 drops, and at 1 his doom is queued; then come the run from
; battle, ailments that are due, timers that run out, and one of eight steps at C2:5AEA
; by the count at $3AF0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25A83, $C25A6B)
BattleClockServeOne:
    lda.w clock_tick
    inc.w clock_tick
    and.b #$0F
    cmp.b #$0A
    bcs .L3
    asl a
    tax
    lda.w fighter_marks,x
    lsr a
    bcc BattleClockDone
    clc
    lda.w battler_clock,x
    adc.w battler_clock_speed,x
    sta.w battler_clock,x
    bcc BattleClockDone
    lda.w stop_timer,x
    beq .L1
    dec.w stop_timer,x
    bne BattleClockDone
    lda.b #$01
    bra BattleAilmentsWearOff
.L1:
    lda.w fighter_marks,x
    bit.b #$10
    bne BattleClockDone
    lda.w doom_timer,x
    cmp.b #$02
    bcc .L2
    dec a
    sta.w doom_timer,x
    dec a
    bne .L2
    jsr.w BattleDoomQueue
.L2:
    jsr.w BattleRunProgress
    jsr.w BattleTimedEffectQueue
    tdc
    jsr.w BattleAilmentsWearOff
    inc.w battler_clock_step,x
    lda.w battler_clock_step,x
    txy
    and.b #$07
    asl a
    tax
    jmp.w (BattleClockBattlerStepTable,x)
.L3:
    sbc.b #$0A
    asl a
    tax
    jmp.w (BattleClockOtherStepTable,x)

; @routine C2:5AE8 BattleClockStepNone
; WHAT IT DOES: Nothing, for the battler's steps that have nothing to do.
; HOW: Puts the battler back in x and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25AE8, $C25AD0)
BattleClockStepNone:
    tyx

; @routine C2:5AE9 BattleClockDone
; WHAT IT DOES: Nothing: the end of a tick, and three of the six common steps.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25AE9, $C25AD1)
BattleClockDone:
    rts

; @routine C2:5B06 BattleAilmentsWearOff
; WHAT IT DOES: Counts down a battler's timed states and queues the end of those that
; run out.
; HOW: Bits in $B8 name them for command $29: bit 0 stop, 1 reflect ($3F0C), 2 freeze
; ($3F0D), 3 sleep ($3CF9). Nothing is queued if no bit is set.
; WAITS: no.
; Entry: a bits set beforehand, x the battler. Exit: nothing.
    %at($C25B06, $C25AEE)
BattleAilmentsWearOff:
    sta.b act_targets
    lda.w reflect_timer,x
    beq .L1
    dec.w reflect_timer,x
    bne .L1
    lda.b #$02
    tsb.b act_targets
.L1:
    lda.w freeze_timer,x
    beq .L2
    dec.w freeze_timer,x
    bne .L2
    lda.b #$04
    tsb.b act_targets
.L2:
    lda.w sleep_timer,x
    beq .L3
    dec.w sleep_timer,x
    bne .L3
    lda.b #$08
    tsb.b act_targets
.L3:
    lda.b act_targets
    beq BattleClockDone
    lda.b #$29
    jmp.w BattleActNow

; @routine C2:5B3B BattlePoisonDue
; WHAT IT DOES: Notes that the battler's poison is due to bite.
; HOW: Sets bit 4 of $3E4C; step 2 of the eight.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C25B3B, $C25B23)
BattlePoisonDue:
    tyx
    lda.w battler_act_marks,x
    ora.b #$10
    sta.w battler_act_marks,x
    rts

; @routine C2:5B45 BattleSapDue
; WHAT IT DOES: Notes that the battler's loss or gain of hit points over time is due.
; HOW: Sets bit 3 of $3E4C; steps 0 and 4 of the eight.
; WAITS: no.
; Entry: y the battler. Exit: nothing.
    %at($C25B45, $C25B2D)
BattleSapDue:
    tyx
    lda.w battler_act_marks,x
    ora.b #$08
    sta.w battler_act_marks,x

; @routine C2:5B4E BattleTimedEffectNone
; WHAT IT DOES: Nothing: where the timed effects end that have nothing to do.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25B4E, $C25B36)
BattleTimedEffectNone:
    rts

; @routine C2:5B4F BattleTimedEffectQueue
; WHAT IT DOES: Queues the ailment that is due to bite a battler.
; HOW: Bit 4 of $3AA1 says that one is waiting already. Poison goes first, then sap,
; then regeneration, each as command $22 with the state's bit as its number. If none of
; them is due and the battler holds somebody ($3358), command $2D is queued against the
; one held.
; WAITS: no.
; Entry: x the battler. Exit: nothing.
    %at($C25B4F, $C25B37)
BattleTimedEffectQueue:
    lda.b #$10
    bit.w fighter_marks_2,x
    bne BattleTimedEffectNone
    lda.w battler_act_marks,x
    bit.b #$10
    beq .L1
    and.b #$EF
    sta.w battler_act_marks,x
    lda.w fighter_states_1,x
    and.b #$04
    beq BattleTimedEffectNone
    bra .L2
.L1:
    bit.b #$08
    beq .L3
    and.b #$F7
    sta.w battler_act_marks,x
    lda.w fighter_states_1+1,x
    ora.w battler_lasting_marks,x
    and.b #$40
    bne .L2
    lda.w fighter_states_2,x
    and.b #$02
    beq BattleTimedEffectNone
.L2:
    sta.w action_to_queue+1
    lda.b #$22
    sta.w action_to_queue
    jsr.w BattleActAnswer
    bra .L4
.L3:
    ldy.w seized_one,x
    bmi BattleTimedEffectNone
    rep #$20
    lda.w battler_bit,y
    sta.b act_targets
    lda.w #$002D
    sta.w action_to_queue
    sep #$20
    jsr.w BattleActAnswer
.L4:
    lda.b #$10

; @routine C2:5BAB BattleTurnFlagSet
; WHAT IT DOES: Sets bits among a battler's turn flags.
; HOW: The byte at $3AA1.
; WAITS: no.
; Entry: a the bits, x the battler. Exit: nothing.
    %at($C25BAB, $C25B93)
BattleTurnFlagSet:
    ora.w fighter_marks_2,x
    sta.w fighter_marks_2,x
    rts

; @routine C2:5BB2 BattleRouletteDoom
; WHAT IT DOES: Queues the doom of the battler on whom the roulette has stopped.
; HOW: The display leaves the battler's bit in the word at $2F42. Nothing is done if its
; top bit is set, as in $FFFF for nobody. The last battler in the mask is taken, and the
; word goes back to $FFFF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25BB2, $C25B9A)
BattleRouletteDoom:
    lda.w roulette_target+1
    bmi BattleTimedEffectNone
    rep #$20
    lda.w roulette_target
    jsr.w BattleSlotOfBit
    tdc
    dec a
    sta.w roulette_target
    sep #$20
    tyx

; @routine C2:5BC7 BattleDoomQueue
; WHAT IT DOES: Queues the act that dooms a battler.
; HOW: Command $26 with spell $0D.
; WAITS: no.
; Entry: x the battler. Exit: nothing.
    %at($C25BC7, $C25BAF)
BattleDoomQueue:
    lda.b #$0D
    sta.b act_targets
    lda.b #$26
    jmp.w BattleActNow

; @routine C2:5BFC BattleTimersCount
; WHAT IT DOES: Counts the battle's time and the time of each battler.
; HOW: The word at $3A44, and the word at $3DC0 of everybody who is there and is neither
; dead nor a statue.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25BFC, $C25BE4)
BattleTimersCount:
    php
    rep #$20
    inc.w battle_time
    ldx.b #$12
.L1:
    lda.w fighter_marks,x
    lsr a
    bcc .L2
    lda.w fighter_states_1,x
    bit.w #$00C0
    bne .L2
    inc.w battler_time,x
.L2:
    dex
    dex
    bpl .L1
    plp

; The jump table of BattleClockServeOne.
    %at($C25AEA, $C25AD2)
BattleClockBattlerStepTable:
    dw lo16(BattleSapDue)
    dw lo16(BattleClockStepNone)
    dw lo16(BattlePoisonDue)
    dw lo16(BattleClockStepNone)
    dw lo16(BattleSapDue)
    dw lo16(BattleClockStepNone)
    dw lo16(BattleClockStepNone)
    dw lo16(BattleClockStepNone)

; The jump table of BattleClockServeOne.
    %at($C25AFA, $C25AE2)
BattleClockOtherStepTable:
    dw lo16(BattleRouletteDoom)
    dw lo16(BattleTimersCount)
    dw lo16(BattleClockDone)
    dw lo16(BattleClockDone)
    dw lo16(BattleClockDone)
    dw lo16(BattleRunCheckByClock)
