; A battler's turn: the next action is taken from his queue, carried out, and remembered for Mimic.

; @routine C2:00E4 BattleTurnJumpLand
; WHAT IT DOES: A battler who jumped earlier has his turn while still in the air: he is marked as
; in the air again and sent back to wait for his gauge.
; HOW: Puts his bits back in the set at $3F2C, sets flag 8 and clears flag $20 of $3AA0, starts
; the wait at $3AB5 again and puts him on the list of full gauges.
; WAITS: no.
; Entry: A his two bits, X the battler. Exit: nothing.
    %at($C200E4, $C200E4)
BattleTurnJumpLand:
    tsb.w battlers_off_ground
    sep #$20
    lda.w fighter_marks,x
    ora.b #$08
    and.b #$DF
    sta.w fighter_marks,x
    stz.w turn_wait,x
    jmp.w BattleQueueGetReady

; @routine C2:00F9 BattleTurnTake
; WHAT IT DOES: A battler's turn: takes the first action of his queue and carries it out. A
; monster's turn first has its script, or chance, put real actions in the queue.
; HOW: The queue's head is at $32CC, each entry's next at $3184 (an entry that names itself is the
; last, and then the battler's Quick turns at $3402 go down by one). Command $1F is taken off the
; queue and replaced by what the script or chance gives, and the queue is looked at again. Mimic is
; replaced by what is remembered. A battler with flags $50 of $3AA0 keeps his action and is only
; marked. If he is in the battle at all (flag 1) the action is carried out and remembered for
; Mimic, and then the turn is closed. The original pushes the loop's address first, so every way
; out goes on with the battle loop.
; WAITS: as the action's display does.
; Entry: X the battler; A's high byte goes on to the action, Y is only carried through. Exit: as
; the battle loop.
    %at($C200F9, $C200F9)
BattleTurnTake:
    sec
    ror.w turn_battler
    pea.w $0018
.L1:
    lda.b #$12
    sta.b act_shown_kind
    sta.w command_given
    lda.w turn_queue,x
    bmi .L9
    asl a
    tay
    lda.w action_command,y
    cmp.b #$12
    bne .L2
    jsr.w BattleMimicRecall
.L2:
    sec
    jsr.w BattleActionLoad
    cmp.b #$1F
    bne .L5
    jsr.w BattleQueueDropFirst
    lda.w colosseum_match
    bne .L3
    lda.w charmed_by,x
    bpl .L3
    lda.w fighter_states_1+1,x
    bit.b #$30
    beq .L4
.L3:
    jsr.w BattleMonsterActAtRandom
    bra .L1
.L4:
    jsr.w BattleMonsterScriptRun
    bra .L1
.L5:
    cmp.b #$16
    bne .L6
    rep #$20
    lda.w battler_bit,x
    trb.w battlers_off_ground
    beq BattleTurnJumpLand
    sep #$20
.L6:
    lda.w turn_queue,x
    tay
    lda.w action_next,y
    cmp.w turn_queue,x
    bne .L7
    lda.b #$80
    trb.b battle_marks
    lda.b #$FF
    cpx.w quick_battler
    bne .L7
    dec.w quick_turns
    bne .L7
    sta.w quick_battler
.L7:
    xba
    lda.w fighter_marks,x
    bit.b #$50
    beq .L8
    lda.b #$80
    jmp.w BattleTurnFlagSet
.L8:
    lda.b #$FF
    sta.w action_next,y
    xba
    sta.w turn_queue,x
.L9:
    lda.w fighter_marks,x
    and.b #$D7
    ora.b #$40
    sta.w fighter_marks,x
    lsr a
    bcc .L10
    lda.w battler_requests,x
    ora.b #$04
    sta.w battler_requests,x
    lda.w battler_turn_bits,x
    ora.b #$80
    sta.w battler_turn_bits,x
    jsr.w BattleCarryOutCommand
    jsr.w BattleMimicRemember
.L10:
    lda.b #$A0
    tsb.b battle_start_marks
    lda.b #$10
    trb.w aim_exceptions
    bne .L11
    lda.w turn_queue,x
    inc a
    bne .L13
.L11:
    lda.w fighter_marks,x
    bit.b #$08
    bne .L12
    inc.w fighter_gauge,x
    bne .L12
    dec.w fighter_gauge,x
.L12:
    lda.b #$FF
    sta.w act_wait,x
    stz.w turn_wait,x
    lda.b #$80
    trb.b battle_start_marks
    jmp.w BattleTurnShowEnd
.L13:
    stx.w turn_battler

; @routine C2:01D8 BattleTurnDone
; WHAT IT DOES: Nothing: the return that two routines share.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C201D8, $C201D8)
BattleTurnDone:
    rts

; @routine C2:01D9 BattleMimicRecall
; WHAT IT DOES: Puts the action remembered for Mimic in the place of a Mimic in the queue.
; HOW: A remembered Jump (at $3F28) goes first; otherwise what is at $3F20, and then, if a second
; action was remembered at $3F24 (an X-Magic after the first), that one joins the queue as well, with
; flag $40 of $B1 set. Command $12, Mimic itself, stands for nothing remembered.
; WAITS: no.
; Entry: X the battler, Y the row of the queue tables. Exit: nothing.
    %at($C201D9, $C201D9)
BattleMimicRecall:
    lda.w mimic_jump_command
    cmp.b #$16
    bne .L1
    rep #$20
    lda.w mimic_jump_command
    sta.w action_command,y
    lda.w mimic_jump_targets
    sta.w action_targets,y
    sep #$20
    rts
.L1:
    rep #$20
    lda.w mimic_action
    sta.w action_command,y
    lda.w mimic_targets
    sta.w action_targets,y
    sep #$20
    lda.w mimic_second_action
    cmp.b #$12
    beq BattleTurnDone
    rep #$20
    lda.w mimic_second_action
    sta.w action_to_queue
    lda.w mimic_second_targets
    sta.b act_targets
    sep #$20
    lda.b #$40
    tsb.b battle_marks
    jmp.w BattleActTurn

; @routine C2:021E BattleMimicRemember
; WHAT IT DOES: Remembers a party member's action, for a Mimic that may follow.
; HOW: Only commands that the table at CF:FE00 marks with flag 2. Any such action forgets the
; remembered Jump. X-Magic goes to the second place at $3F24 and leaves the first alone;
; everything else goes to the first at $3F20 and empties the second.
; WAITS: no.
; Entry: X the battler, A carried through. Exit: A.
    %at($C2021E, $C2021E)
BattleMimicRemember:
    phx
    php
    cpx.b #$08
    bcs .L2
    lda.w command_given
    cmp.b #$1E
    bcs .L2
    asl a
    tax
    lda.l command_data,x
    bit.b #$02
    beq .L2
    lda.b #$12
    sta.w mimic_jump_command
    lda.w command_given
    cmp.b #$17
    beq .L1
    lda.b #$12
    sta.w mimic_second_action
    rep #$20
    lda.w command_given
    sta.w mimic_action
    lda.w targets_kept
    sta.w mimic_targets
    bra .L2
.L1:
    rep #$20
    lda.w command_given
    sta.w mimic_second_action
    lda.w targets_kept
    sta.w mimic_second_targets
.L2:
    plp
    plx
    rts

; @routine C2:0267 BattleTurnShowEnd
; WHAT IT DOES: Has the display play what was written for it, closed by its end marks.
; HOW: Writes the script $0D, $FF in the first two lines at $2D6E and makes request 4.
; WAITS: as the display's request does.
; Entry: nothing. Exit: A as the request leaves it.
    %at($C20267, $C20267)
BattleTurnShowEnd:
    lda.b #$0D
    sta.w display_script
    lda.b #$FF
    sta.w display_script+4
    lda.b #$04
    jmp.w BattleDisplayCall

; @routine C2:0276 BattleActionLoad
; WHAT IT DOES: Brings an action from the queue tables to where it is carried out, and turns an
; imp's command into Fight if imps cannot give it.
; HOW: Targets to $B8, command and attack to $B5 and $3A7C, magic points to $3A4C. On a battler's own
; turn (the carry; counterattacks and forced actions come with it clear) a command below $1D loses
; the targets chosen before if his bit is set at $3A4A. An imp's command that the table at CF:FE00
; does not let imps give (flag 4) becomes Fight against one of the same targets, taken at random.
; WAITS: no.
; Entry: X the battler, Y the row of the queue tables, the carry whether this is his own turn. Exit:
; A's low byte the command as it was queued, over it the attack or a leftover of the draw.
    %at($C20276, $C20276)
BattleActionLoad:
    php
    rep #$20
    lda.w action_targets,y
    sta.b act_targets
    lda.w action_command,y
    sta.w command_given
    sta.b act_shown_kind
    plp
    pha
    bcc .L1
    cmp.b #$1D
    bcs .L1
    lda.w battler_bit,x
    trb.w members_changed
    beq .L1
    stz.b act_targets
    stz.b act_targets+1
.L1:
    lda.w action_mp_cost,y
    sta.w act_mp_cost
    lda.w fighter_states_1,x
    bit.b #$20
    beq .L2
    lda.b act_shown_kind
    cmp.b #$1E
    bcs .L2
    phx
    asl a
    tax
    lda.l command_data,x
    plx
    bit.b #$04
    bne .L2
    stz.w act_mp_cost
    phx
    tdc
    cpx.b #$08
    rol a
    tax
    lda.b act_targets,x
    and.w party_as_enemies,x
    sta.b act_targets,x
    rep #$20
    stz.w command_given
    stz.b act_shown_kind
    lda.b act_targets
    jsr.w BattlePickOneBit
    sta.b act_targets
    sep #$20
    plx
.L2:
    pla
    rts

; @routine C2:02DC BattleMonsterScriptRun
; WHAT IT DOES: Runs the main part of a battler's script for one turn.
; HOW: The script's place, what is remembered of it, and its counter go from the battler's own
; places to $F0, $F2 and $F4, the interpreter runs, and the last two are put back.
; WAITS: no.
; Entry: X the battler. Exit: A, and Y as the interpreter leaves it.
    %at($C202DC, $C202DC)
BattleMonsterScriptRun:
    rep #$20
    stz.w script_asks_only
    lda.w script_start,x
    sta.b battle_scratch_2
    lda.w script_resume,x
    sta.b battle_scratch_3
    lda.w script_resume_part,x
    sta.b states_to_clear_1
    clc
    jsr.w BattleScriptRun
    lda.b battle_scratch_3
    sta.w script_resume,x
    sep #$20
    lda.b states_to_clear_1+1
    sta.w script_resume_part,x
    rts
