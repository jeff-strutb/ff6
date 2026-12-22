; Running from battle: who has run far enough, and when the party leaves.

; @routine C2:5BD0 BattleRunCheckByClock
; WHAT IT DOES: Now and then lets those who have run far enough leave.
; HOW: Only while the player holds the run buttons ($2F45). If bit 1 of $B1 says there
; is no escape, the act is queued at once whoever is ready; otherwise only one round of
; the clock in eight looks.
; WAITS: no.
; Entry: x is passed on to the queue. Exit: nothing.
    %at($C25BD0, $C25BB8)
BattleRunCheckByClock:
    lda.w party_running
    beq BattleRunDone
    lda.b battle_marks
    bit.b #$02
    bne BattleRunQueue
    lda.w clock_tick
    and.b #$70
    bne BattleRunDone

; @routine C2:5BE2 BattleRunIfReady
; WHAT IT DOES: Queues the escape if the player is running and somebody is ready.
; HOW: The ready ones are in the mask at $3A38. There is no running in the arena
; ($3A97).
; WAITS: no.
; Entry: a its high byte is only passed on, x goes to the queue. Exit: a, as the queue
; leaves it if the act is queued.
    %at($C25BE2, $C25BCA)
BattleRunIfReady:
    lda.w party_running
    beq BattleRunDone
    lda.w ready_to_run
    beq BattleRunDone
    lda.w colosseum_match
    bne BattleRunDone

; @routine C2:5BF1 BattleRunQueue
; WHAT IT DOES: Queues the act of leaving, once.
; HOW: Bit 2 of $B0 says that it waits already. Command $2A.
; WAITS: no.
; Entry: a its high byte is only passed on, x goes to the queue. Exit: a, as the queue
; leaves it if the act is queued.
    %at($C25BF1, $C25BD9)
BattleRunQueue:
    lda.b #$04
    tsb.b battle_start_marks
    bne BattleRunDone
    lda.b #$2A
    jmp.w BattleActNow

; @routine C2:5C1A BattleRunDone
; WHAT IT DOES: Nothing: where the checks for running end.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C1A, $C25C02)
BattleRunDone:
    rts

; @routine C2:5C1B BattleRunProgress
; WHAT IT DOES: Lets a party member run a little further, and marks him ready when he
; has run far enough.
; HOW: Only party members, while the run buttons are held, who are neither gone nor in
; $3A40. The way is as long as the monsters make it ($3A3B); if it is nothing the member
; is ready and the escape is queued. Otherwise $3D70 grows by a random part of $3D71
; plus 1 until it reaches that. The sum wraps at 256.
; WAITS: no.
; Entry: x the battler. Exit: nothing.
    %at($C25C1B, $C25C03)
BattleRunProgress:
    cpx.b #$08
    bcs BattleRunProgressDone
    lda.w party_running
    beq BattleRunProgressDone
    lda.w members_gone
    ora.w party_as_enemies
    bit.w battler_bit,x
    bne BattleRunProgressDone
    lda.w run_distance
    bne .L1
    jsr.w BattleRunReady
    jmp.w BattleRunIfReady
.L1:
    lda.w run_speed,x
    jsr.w BattleRandomBelow
    inc a
    clc
    adc.w run_progress,x
    sta.w run_progress,x
    cmp.w run_distance
    bcc BattleRunProgressDone

; @routine C2:5C4D BattleRunReady
; WHAT IT DOES: Marks a party member as ready to leave.
; HOW: Sets his bit in $3A38.
; WAITS: no.
; Entry: x the member's slot times 2. Exit: nothing.
    %at($C25C4D, $C25C35)
BattleRunReady:
    lda.w battler_bit,x
    tsb.w ready_to_run

; @routine C2:5C53 BattleRunProgressDone
; WHAT IT DOES: Nothing: where the run of one member ends.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C53, $C25C3B)
BattleRunProgressDone:
    rts
