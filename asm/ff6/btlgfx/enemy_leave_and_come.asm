; The ways in which enemies leave the battle and others come into it: short scripts of
; effects, run by the display commands 18, 19 and 20.

; @routine C2:E63D BattleGfxRunEnemyEffect
; WHAT IT DOES: Runs one of the effects an enemy shows between attacks, or plays a sound.
; HOW: The command's second byte is the effect's number, the third the enemies it is on.
; Number 9 is a sound only: the third byte is its place, the fourth its number. The
; others are scripts listed at C2:E5D3.
; WAITS: as the script's animations do.
; Entry: only the high byte of `kept` counts, 0; $0076 the command. Exit: nothing.
    %at($C2E63D, $C2E5FF)
BattleGfxRunEnemyEffect:
    ldy.w #$0002
    lda.b (display_command_pointer),y
    sta.w enemies_coming
    dey
    lda.b (display_command_pointer),y
    cmp.b #$09
    bne .L1
    iny
    lda.b (display_command_pointer),y
    sta.b display_scratch_1
    iny
    lda.b (display_command_pointer),y
    jsl BattleGfxAskSoundFar
    rtl
.L1:
    rep #$20
    asl a
    tax
    lda.l enemy_effect_scripts,x
    sta.b scene_script_pointer
    tdc
    sep #$20
    bra BattleGfxRunEnemyScript

; @routine C2:E668 BattleGfxEnemiesLeaveAndCome
; WHAT IT DOES: Lets enemies leave the battle and others come, in one of 18 ways.
; HOW: The command's second byte is the way. Way $0D flickers between the two sets, way
; $11 simply loads the formation's pictures and draws it anew. The rest are scripts:
; from the list at C2:E4EB if anybody leaves, else from the one at C2:E50F.
; WAITS: for the picture to reach line 160, then as the way asks.
; Entry: only the high byte of `kept` counts, 0; $0076 the command. Exit: nothing.
    %at($C2E668, $C2E62A)
BattleGfxEnemiesLeaveAndCome:
    jsr.w BattleGfxWaitLine160
    ldy.w #$0001
    lda.b (display_command_pointer),y
    cmp.b #$0D
    bne .L1
    jsr.w BattleGfxSortLeavingAndComing
    jmp.w BattleGfxFlickerEnemies
.L1:
    cmp.b #$11
    bne .L2
    jsr.w BattleGfxSortLeavingAndComing
    jsl BattleGfxReloadFormation
    lda.b #$FF
    sta.w enemies_not_hidden
    lda.w enemies_left
    sta.w enemies_in_battle
    rtl
.L2:
    pha
    jsr.w BattleGfxSortLeavingAndComing
    pla
    rep #$20
    asl a
    tax
    lda.w enemies_leaving
    and.w #$00FF
    beq .L3
    lda.l enemies_leave_scripts,x
    bra .L4
.L3:
    lda.l enemies_come_scripts,x
.L4:
    sta.b scene_script_pointer
    tdc
    sep #$20

; @routine C2:E6B1 BattleGfxRunEnemyScript
; WHAT IT DOES: Carries out a script of enemies leaving or coming.
; HOW: Each code is a number in the table at C2:E6D7; a code's routine steps over its own
; parameters. $FF ends the script and lets every enemy be shown, $FE ends it without
; that. Then those the battle program still has are the ones on the screen.
; WAITS: as the animations do.
; Entry: only the high byte of `kept` counts, 0; $008F the script, in bank C2. Exit: nothing.
    %at($C2E6B1, $C2E673)
BattleGfxRunEnemyScript:
    lda.b #$C2
    sta.b scene_script_pointer+2
.L1:
    lda.b [scene_script_pointer]
    cmp.b #$FF
    beq .L2
    cmp.b #$FE
    beq .L3
    asl a
    tax
    jsr.w (BattleGfxEnemyScriptTable,x)
    ldy.b scene_script_pointer
    iny
    sty.b scene_script_pointer
    bra .L1
.L2:
    lda.b #$FF
    sta.w enemies_not_hidden
.L3:
    lda.w enemies_left
    sta.w enemies_in_battle
    rtl

; @routine C2:E6E3 BattleGfxLowestBit
; WHAT IT DOES: The number of the lowest bit that is set.
; HOW: Shifts until one falls out. The count starts from the word at $0000, always 0.
; WAITS: no.
; Entry: the bits in the low byte. Exit: 0 to 7, and 0 if there is none.
    %at($C2E6E3, $C2E6A5)
BattleGfxLowestBit:
    ldx.b zero_word
.L1:
    lsr a
    bcs .L2
    inx
    cpx.w #$0008
    bne .L1
    tdc
    rts
.L2:
    txa
    and.b #$07
    rts

; @routine C2:E6F4 BattleGfxScriptAnimateLeaving
; WHAT IT DOES: Script code 3: an animation on the enemies who leave.
; HOW: Makes a display record by which the first of them attacks them all, and starts the
; animation whose record the script's next two bytes point out.
; WAITS: for the frames of the animation.
; Entry: nothing. Exit: as C1:B87D.
    %at($C2E6F4, $C2E6B6)
BattleGfxScriptAnimateLeaving:
    jsl BattleGfxClearSceneAction
    ldy.w #$0001
    rep #$20
    lda.b [scene_script_pointer],y
    sta.b display_scratch_8
    inc.b scene_script_pointer
    inc.b scene_script_pointer
    tdc
    sep #$20
    lda.w enemies_leaving
    jsr.w BattleGfxLowestBit
    clc
    adc.b #$04
    sta.w display_actions+1
    lda.w enemies_leaving
    sta.w display_actions+3
    sta.w display_actions+5
    sta.w aimed_enemies
    stz.w aimed_members
    stz.w display_actions+2
    stz.w display_actions+4
    lda.b #$C0
    sta.w display_actions
    jsl BattleGfxStartAttackDataFar
    rts

; @routine C2:E733 BattleGfxScriptAnimateComing
; WHAT IT DOES: Script code 4: an animation on the enemies who come.
; HOW: As C2:E6F4, with the other set.
; WAITS: for the frames of the animation.
; Entry: nothing. Exit: as C1:B87D.
    %at($C2E733, $C2E6F5)
BattleGfxScriptAnimateComing:
    jsl BattleGfxClearSceneAction
    ldy.w #$0001
    rep #$20
    lda.b [scene_script_pointer],y
    sta.b display_scratch_8
    inc.b scene_script_pointer
    inc.b scene_script_pointer
    tdc
    sep #$20
    lda.w enemies_coming
    jsr.w BattleGfxLowestBit
    clc
    adc.b #$04
    sta.w display_actions+1
    lda.w enemies_coming
    sta.w display_actions+3
    sta.w display_actions+5
    sta.w aimed_enemies
    stz.w aimed_members
    stz.w display_actions+2
    stz.w display_actions+4
    lda.b #$C0
    sta.w display_actions
    jsl BattleGfxStartAttackDataFar
    rts

; @routine C2:E772 BattleGfxScriptAnimateParty
; WHAT IT DOES: Script code 5: an animation on the whole party.
; HOW: The display record has the first member act on all four.
; WAITS: for the frames of the animation.
; Entry: nothing. Exit: as C1:B87D.
    %at($C2E772, $C2E734)
BattleGfxScriptAnimateParty:
    jsl BattleGfxClearSceneAction
    ldy.w #$0001
    rep #$20
    lda.b [scene_script_pointer],y
    sta.b display_scratch_8
    inc.b scene_script_pointer
    inc.b scene_script_pointer
    tdc
    sep #$20
    stz.w display_actions+1
    lda.b #$0F
    sta.w display_actions+2
    sta.w display_actions+4
    sta.w aimed_members
    stz.w aimed_enemies
    stz.w display_actions+3
    stz.w display_actions+5
    lda.b #$00
    sta.w display_actions
    jsl BattleGfxStartAttackDataFar
    rts

; @routine C2:E7A7 BattleGfxScriptStartThread
; WHAT IT DOES: Script code 2: starts one animation thread on the first enemy who leaves.
; HOW: The script's next two bytes are the thread's script in bank C2. The thread's place
; is the enemy's number times 128.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: as C1:B1BD.
    %at($C2E7A7, $C2E769)
BattleGfxScriptStartThread:
    lda.w enemies_leaving
    sta.w display_actions+3
    sta.w display_actions+5
    sta.w aimed_enemies
    stz.w aimed_members
    stz.w display_actions+2
    stz.w display_actions+4
    jsr.w BattleGfxLowestBit
    pha
    clc
    adc.b #$04
    sta.b display_scratch_1
    ora.b #$80
    sta.w display_actions+1
    sta.w animation_target
    lda.b #$C0
    sta.w display_actions
    pla
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w #$0101
    sta.b display_scratch_10
    inc.b scene_script_pointer
    lda.b [scene_script_pointer]
    sta.b display_scratch_11
    inc.b scene_script_pointer
    tdc
    sep #$20
    lda.b display_scratch_1
    ora.b #$80
    sta.b display_scratch_1
    lda.b #$C2
    sta.b display_scratch_12
    jsl BattleGfxStartScriptThreadFar
    rts

; @routine C2:E7FC BattleGfxScriptClearThreads
; WHAT IT DOES: Script code 0: clears all that animations have left behind.
; HOW: Far call to C1:FF56.
; WAITS: as that routine does.
; Entry: nothing. Exit: as C1:FF56.
    %at($C2E7FC, $C2E7BE)
BattleGfxScriptClearThreads:
    jsl BattleGfxSceneReadyFar
    rts

; @routine C2:E801 BattleGfxScriptPlayThreads
; WHAT IT DOES: Script code 1: runs the started threads until they end.
; HOW: Far call to C1:FF64.
; WAITS: for the frames of the animation.
; Entry: nothing. Exit: as C1:FF64.
    %at($C2E801, $C2E7C3)
BattleGfxScriptPlayThreads:
    jsl BattleGfxScenePlayFar
    rts

; @routine C2:E806 BattleGfxSortLeavingAndComing
; WHAT IT DOES: Works out who stands before and after enemies leave and come.
; HOW: $E9FA gets those there now, $E9FB who leaves, $E9FC who comes, $E9FD those there
; at the end. If nobody leaves, only those who are not there yet count as coming; they
; join the formation at once, hidden by the mask at $6191.
; WAITS: no.
; Entry: $0076 the command, leaving in its third byte, coming in the fourth. Exit: nothing.
    %at($C2E806, $C2E7C8)
BattleGfxSortLeavingAndComing:
    lda.w enemies_in_battle
    sta.w enemies_before_change
    ldy.w #$0002
    lda.b (display_command_pointer),y
    sta.w enemies_leaving
    eor.b #$FF
    sta.b display_scratch_1
    iny
    lda.b (display_command_pointer),y
    sta.w enemies_coming
    lda.w enemies_in_battle
    and.b display_scratch_1
    ora.w enemies_coming
    sta.w enemies_after_change
    lda.w enemies_leaving
    bne .L1
    lda.w enemies_before_change
    eor.b #$FF
    sta.b display_scratch_1
    lda.w enemies_coming
    and.b display_scratch_1
    sta.w enemies_coming
    eor.b #$FF
    sta.w enemies_not_hidden
    lda.w enemies_after_change
    sta.w enemies_in_battle
    sta.w enemies_shown
.L1:
    rts

; @routine C2:E88E BattleGfxFlickerEnemies
; WHAT IT DOES: Changes one set of enemies into another by flickering between them.
; HOW: 32 times the old set is shown, then the new one, for the frames that the lists at
; C2:E84C and C2:E86C say: the old set's times grow shorter and the new one's longer.
; WAITS: for all those frames.
; Entry: only the high byte of `kept` counts, 0; the sets at $E9FA and $E9FC. Exit: nothing.
    %at($C2E88E, $C2E850)
BattleGfxFlickerEnemies:
    stz.w enemy_flicker_turn
    lda.b #$FF
    sta.w enemies_not_hidden
.L1:
    lda.w enemies_before_change
    sta.w enemies_in_battle
    lda.w enemy_flicker_turn
    tax
    lda.l flicker_waits_old,x
    jsl BattleGfxWaitFramesFar
    lda.w enemies_coming
    sta.w enemies_in_battle
    lda.w enemy_flicker_turn
    tax
    lda.l flicker_waits_new,x
    jsl BattleGfxWaitFramesFar
    inc.w enemy_flicker_turn
    lda.w enemy_flicker_turn
    cmp.b #$20
    bne .L1
    lda.b #$FF
    sta.w enemies_not_hidden
    lda.w enemies_left
    sta.w enemies_in_battle
    rtl

; The jump table of BattleGfxRunEnemyScript.
    %at($C2E6D7, $C2E699)
BattleGfxEnemyScriptTable:
    dw lo16(BattleGfxScriptClearThreads)
    dw lo16(BattleGfxScriptPlayThreads)
    dw lo16(BattleGfxScriptStartThread)
    dw lo16(BattleGfxScriptAnimateLeaving)
    dw lo16(BattleGfxScriptAnimateComing)
    dw lo16(BattleGfxScriptAnimateParty)
