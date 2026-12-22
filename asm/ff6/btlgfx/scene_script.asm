; Battle scenes: the script that lets figures act and speak in the middle of a battle.

; @routine C1:FD7A BattleGfxPlayScene
; WHAT IT DOES: Display script command: plays a battle scene.
; HOW: The command's second byte is the scene. While $E9EF is not 0 the display holds the
; battle. Unless the battle is only just opening ($628C) the party's state is taken over
; first, in full for scenes $1B and $1F and in part for the others, since $E9EF is raised
; early for them, and four frames pass. Then the commands are carried out until the end mark.
; WAITS: for four frames, then as the scene's commands do.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1FD7A, $C1FD15)
BattleGfxPlayScene:
    ldy.w #$0001
    lda.b (display_command_pointer),y
    cmp.b #$1B
    beq .L1
    cmp.b #$1F
    beq .L1
    inc.w battle_held
.L1:
    lda.w battle_opening
    bne .L2
    jsr.w BattleGfxTakePartyState
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
    jsl BattleGfxFrameStepFull
.L2:
    inc.w battle_held
    ldy.w #$0001
    lda.b (display_command_pointer),y
    rep #$20
    asl a
    tax
    lda.l battle_scene_places,x
    sta.b scene_script_pointer
    tdc
    sep #$20
    lda.b #$D0
    sta.b scene_script_pointer+2
.L3:
    lda.b [scene_script_pointer]
    cmp.b #$FF
    beq .L4
    asl a
    tax
    jsr.w (BattleGfxSceneCommandTable,x)
    ldy.b scene_script_pointer
    iny
    sty.b scene_script_pointer
    bra .L3
.L4:
    stz.w battle_held
    rts

; @routine C1:FDFB BattleGfxSceneMemberBits
; WHAT IT DOES: Scene command 19: sets a party member's bit in $2F4E, or in $2F4C.
; HOW: Far call to the routine in the next bank. The parameter is the character, with bit
; 7 for the second of the two.
; WAITS: no.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1FDFB, $C1FD96)
BattleGfxSceneMemberBits:
    jsl BattleGfxSceneShowCharacter
    rts

; @routine C1:FE00 BattleGfxSceneMemberInList
; WHAT IT DOES: Scene command 20: puts a character into the list of the party's names or
; takes him out, and draws the windows anew.
; HOW: The list is changed by a routine in the next bank; then the names and the enemy
; window are drawn.
; WAITS: as the drawing of the windows does.
; Entry: nothing. Exit: A as the last of the three routines leaves it.
    %at($C1FE00, $C1FD9B)
BattleGfxSceneMemberInList:
    jsl BattleGfxSceneListCharacter
    jsr.w BattleGfxDrawPartyNames
    jsl BattleGfxRedrawEnemyWindow
    rts

; @routine C1:FE34 BattleGfxClearSceneAction
; WHAT IT DOES: Wipes the record that says who acts and on whom.
; HOW: 16 bytes at $2C6E.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1FE34, $C1FDCF)
BattleGfxClearSceneAction:
    tdc
    tax
.L1:
    sta.w display_actions,x
    inx
    cpx.w #$0010
    bne .L1
    rtl

; @routine C1:FE40 BattleGfxSceneAttack
; WHAT IT DOES: Scene command 13: starts the animation of an attack.
; HOW: Three parameters: the attack, by the list of data offsets at C1:FE0C; the character
; who acts; and on whom. From 0 to $7F the last is a mask of enemies. With bit 7 set the
; character acts on himself, and $FF makes the first enemy act on him.
; WAITS: as the starting of the animation does.
; Entry: nothing. Exit: A as the starting leaves it.
    %at($C1FE40, $C1FDDB)
BattleGfxSceneAttack:
    jsl BattleGfxClearSceneAction
    ldy.w #$0001
    lda.b [scene_script_pointer],y
    rep #$20
    asl a
    tax
    lda.l scene_attacks,x
    sta.b display_scratch_8
    tdc
    sep #$20
    iny
    lda.b [scene_script_pointer],y
    jsr.w BattleGfxSceneFindCharacter
    sta.w display_actions+1
    iny
    lda.b [scene_script_pointer],y
    bpl .L1
    lda.w display_actions+1
    jsr.w BattleGfxBitOfNumber
    sta.w display_actions+2
    sta.w display_actions+4
    sta.w aimed_members
    stz.w aimed_enemies
    lda.b #$00
    sta.w display_actions
    lda.b [scene_script_pointer],y
    cmp.b #$FF
    bne .L2
    lda.b #$80
    sta.w display_actions
    lda.b #$04
    sta.w display_actions+1
    bra .L2
.L1:
    sta.w display_actions+3
    sta.w display_actions+5
    sta.w aimed_enemies
    stz.w aimed_members
    lda.b #$40
    sta.w display_actions
.L2:
    rep #$20
    inc.b scene_script_pointer
    inc.b scene_script_pointer
    inc.b scene_script_pointer
    tdc
    sep #$20
    jmp.w BattleGfxStartAttackData

; @routine C1:FEAC BattleGfxSceneFindCharacter
; WHAT IT DOES: Finds which party member a character is.
; HOW: Looks for his number at $2EC6 of the four display records.
; WAITS: no.
; Entry: the character's number. Exit: the member, 0 to 3; 0 also if he is not there.
    %at($C1FEAC, $C1FE47)
BattleGfxSceneFindCharacter:
    sta.b display_scratch_1
    tdc
    tax
    stz.b display_scratch_2
.L1:
    lda.b display_scratch_1
    cmp.w member_character,x
    beq .L2
    inc.b display_scratch_2
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080
    bne .L1
    tdc
    rts
.L2:
    lda.b display_scratch_2
    and.b #$03
    rts

; @routine C1:FECC BattleGfxScenePartyPose
; WHAT IT DOES: Scene command 18: starts an animation on every party member that is shown.
; HOW: 24 script addresses follow the command: one for each kind of figure, the one after
; them for the party in magitek armour, which does not count when $628D is set, and the
; last for members who are down or whose byte at $2EC7 is set.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1FECC, $C1FE67)
BattleGfxScenePartyPose:
    tdc
    tax
    tay
.L1:
    lda.w members_seen
    and.l number_bits,x
    beq .L6
    lda.w party_display_records,y
    cmp.b #$FF
    beq .L6
    lda.w after_win_begun
    bne .L2
    lda.w party_in_armour
    beq .L2
    lda.b #$16
    bra .L5
.L2:
    lda.w member_has_own_place,y
    bne .L3
    lda.w member_roulette_barred,y
    and.b #$C0
    beq .L4
.L3:
    lda.b #$17
    bra .L5
.L4:
    lda.w party_display_records,y
    and.b #$1F
.L5:
    asl a
    inc a
    phy
    tay
    rep #$20
    lda.b [scene_script_pointer],y
    sta.b display_scratch_11
    tdc
    sep #$20
    phx
    jsr.w BattleGfxStartMemberScript
    plx
    ply
.L6:
    inx
    tya
    clc
    adc.b #$20
    tay
    cpy.w #$0080
    bne .L1
    rep #$20
    lda.b scene_script_pointer
    clc
    adc.w #$0030
    sta.b scene_script_pointer
    tdc
    sep #$20
    rts

; @routine C1:FF2E BattleGfxStartMemberScript
; WHAT IT DOES: Starts an animation script of the scene on a party member.
; HOW: In the first of his eight slots; he both acts and is acted on. The picture is one
; tile by one.
; WAITS: no.
; Entry: acc: high byte 0; member: 0 to 3; the script's address at $24. Exit: A as the
; starting leaves it.
    %at($C1FF2E, $C1FEC9)
BattleGfxStartMemberScript:
    txa
    sta.b display_scratch_1
    sta.w animation_target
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
    tdc
    sep #$20
    lda.b display_scratch_1
    sta.w display_actions+1
    stz.w display_actions
    lda.b #$D0
    sta.b display_scratch_12
    jsr.w BattleGfxStartScriptThread
    rts

; @routine C1:FF56 BattleGfxSceneReadyFar
; WHAT IT DOES: Gets ready for animations in a scene, for callers in another bank.
; HOW: Calls the routine that does it.
; WAITS: as that routine does.
; Entry: nothing. Exit: 0.
    %at($C1FF56, $C1FEF1)
BattleGfxSceneReadyFar:
    jsr.w BattleGfxSceneReady
    rtl

; @routine C1:FF5A BattleGfxSceneReady
; WHAT IT DOES: Scene command 14: gets ready for animations.
; HOW: Resets the settings and keeps colours and looks, fills the two lists of sprite
; frames with $FFFF and wipes all slots.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1FF5A, $C1FEF5)
BattleGfxSceneReady:
    jsl BattleGfxSceneAnimationStart
    jsr.w BattleGfxClearFrameLists
    jmp.w BattleGfxClearAnimationThreads

; @routine C1:FF64 BattleGfxScenePlayFar
; WHAT IT DOES: Plays the animations a scene has started, for callers in another bank.
; HOW: Calls the routine that does it.
; WAITS: until all of them have ended.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C1FF64, $C1FEFF)
BattleGfxScenePlayFar:
    jsr.w BattleGfxScenePlay
    rtl

; @routine C1:FF68 BattleGfxScenePlay
; WHAT IT DOES: Scene command 15: plays the animations that have been started, to their end.
; HOW: Runs the slots until none is left, forgets the attack's screen effect and cleans up.
; WAITS: until all of them have ended.
; Entry: nothing. Exit: A as the cleaning up leaves it.
    %at($C1FF68, $C1FF03)
BattleGfxScenePlay:
    jsr.w BattleGfxPlayAnimation
    stz.w animation_screen_effect
    jsl BattleGfxSceneAnimationEnd
    rts

; @routine C1:FF73 BattleGfxSceneEnemyScript
; WHAT IT DOES: Scene commands 7 to 12: start an animation script for an enemy.
; HOW: The command also says which group of slots, 4 to 9, is used. Parameters: the
; enemy, 0 to 5, and the script's address.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as the starting leaves it.
    %at($C1FF73, $C1FF0E)
BattleGfxSceneEnemyScript:
    lda.b [scene_script_pointer]
    sec
    sbc.b #$03
    pha
    ldy.w #$0001
    lda.b [scene_script_pointer],y
    clc
    adc.b #$04
    sta.b display_scratch_1
    ora.b #$80
    sta.w animation_target
    jmp.w BattleGfxSceneStartScript

; @routine C1:FF8B BattleGfxSceneMemberScript
; WHAT IT DOES: Scene commands 3 to 6: start an animation script for a character, if he
; is in the party.
; HOW: The command also says which group of slots, 0 to 3, is used. Parameters: the
; character's number, looked for at $2EC6 of the display records, and the script's
; address. If he is not there the command is stepped over.
; WAITS: no.
; Entry: nothing. Exit: A as the starting leaves it, or the group.
    %at($C1FF8B, $C1FF26)
BattleGfxSceneMemberScript:
    lda.b [scene_script_pointer]
    sec
    sbc.b #$03
    pha
    ldy.w #$0001
    lda.b [scene_script_pointer],y
    sta.b display_scratch_1
    tdc
    tax
    tay
.L1:
    lda.w member_character,y
    cmp.b display_scratch_1
    beq .L2
    tya
    clc
    adc.b #$20
    tay
    inx
    cpx.w #$0004
    bne .L1
    pla
    ldy.b scene_script_pointer
    iny
    iny
    iny
    sty.b scene_script_pointer
    rts
.L2:
    txa
    sta.b display_scratch_1
    sta.w animation_target

; @routine C1:FFBC BattleGfxSceneStartScript
; WHAT IT DOES: Starts an animation script of the scene in the first slot of a group.
; HOW: The group's number times $80 is the slot. The one who acts is noted in the record
; at $2C6E, with its two top bits set for an enemy. The picture is one tile by one.
; WAITS: no.
; Entry: acc: high byte 0; group: the group of slots; who acts at $10, the target at
; $613F. Exit: A as the starting leaves it.
    %at($C1FFBC, $C1FF57)
BattleGfxSceneStartScript:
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
    inc.b scene_script_pointer
    lda.b [scene_script_pointer]
    sta.b display_scratch_11
    inc.b scene_script_pointer
    tdc
    sep #$20
    lda.b display_scratch_1
    sta.w display_actions+1
    cmp.b #$04
    bcc .L1
    ora.b #$80
    sta.b display_scratch_1
    lda.b #$C0
    bra .L2
.L1:
    tdc
.L2:
    sta.w display_actions
    lda.b #$D0
    sta.b display_scratch_12
    jsr.w BattleGfxStartScriptThread
    rts

; @routine C1:FFF6 BattleGfxSceneNothing
; WHAT IT DOES: Scene command 2: nothing.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FFF6, $C1FF91)
BattleGfxSceneNothing:
    rts

; The jump table of BattleGfxPlayScene.
    %at($C1FDD1, $C1FD6C)
BattleGfxSceneCommandTable:
    dw lo16(BattleGfxSceneMessage)
    dw lo16(BattleGfxSceneDialogue)
    dw lo16(BattleGfxSceneNothing)
    dw lo16(BattleGfxSceneMemberScript)
    dw lo16(BattleGfxSceneMemberScript)
    dw lo16(BattleGfxSceneMemberScript)
    dw lo16(BattleGfxSceneMemberScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneEnemyScript)
    dw lo16(BattleGfxSceneAttack)
    dw lo16(BattleGfxSceneReady)
    dw lo16(BattleGfxScenePlay)
    dw lo16(BattleGfxSceneCloseDialogue)
    dw lo16(BattleGfxSceneOpenDialogue)
    dw lo16(BattleGfxScenePartyPose)
    dw lo16(BattleGfxSceneMemberBits)
    dw lo16(BattleGfxSceneMemberInList)
