; Battle animations: the second family of script commands, those that touch the battle at large.

; @routine C2:C081 BattleGfxScriptExtraCommand
; WHAT IT DOES: Carries out one of eighteen more script commands.
; HOW: The byte the script pointer is at is the number; a table of routines does the rest.
; WAITS: as the command does.
; Entry: the high byte of A, always 0. Exit: A as the command leaves it, and the slot.
    %at($C2C081, $C2C023)
BattleGfxScriptExtraCommand:
    lda.b [anim_script_at]
    asl a
    tax
    jsr.w (BattleGfxScriptExtraTable,x)
    ldx.w animation_slot
    rtl

; @routine C2:C0B0 BattleGfxScriptHoldStatusPictures
; WHAT IT DOES: Script command: from here on the members' figures do not follow their
; status, and the battle cannot be run from.
; HOW: Sets bit 0 of $2F4B, which those routines look at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C0B0, $C2C052)
BattleGfxScriptHoldStatusPictures:
    lda.w battle_song_options
    ora.b #$01
    sta.w battle_song_options
    rts

; @routine C2:C0B9 BattleGfxScriptShowCharacter
; WHAT IT DOES: Script command: lets a character who was out of sight be seen.
; HOW: Looks up where in the party the character is and sets his bit at $6192. If he is not
; there the first member is taken.
; WAITS: no.
; Entry: nothing. Exit: the new mask.
    %at($C2C0B9, $C2C05B)
BattleGfxScriptShowCharacter:
    ldy.w #$0001
    lda.b [anim_script_at],y
    jsr.w BattleGfxFindCharacter
    tax
    lda.l number_bits,x
    ora.w members_seen
    sta.w members_seen
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C2:C0D2 BattleGfxFindCharacter
; WHAT IT DOES: Finds where in the party a character stands.
; HOW: Compares his number with $2EC6 of each of the four records, 32 bytes apart.
; WAITS: no.
; Entry: a, the character's number. Exit: the member, 0 to 3; 0 as well if he is not there.
    %at($C2C0D2, $C2C074)
BattleGfxFindCharacter:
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

; @routine C2:C0F2 BattleGfxScriptClearFlag2F52
; WHAT IT DOES: Script command: takes away bit 0 of $2F52, which is the battle program's.
; HOW: One change of the byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C0F2, $C2C094)
BattleGfxScriptClearFlag2F52:
    lda.b #$01
    trb.w script_cleared_flag
    rts

; @routine C2:C0F8 BattleGfxScriptShakeScreen
; WHAT IT DOES: Script command: starts the shaking of the screen, or ends it.
; HOW: The parameter goes to $6285. With 0 the shake's scroll at $64B0 and $64B2 is put
; back to nothing too.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: the parameter.
    %at($C2C0F8, $C2C09A)
BattleGfxScriptShakeScreen:
    ldy.w #$0001
    lda.b [anim_script_at],y
    beq .L1
    sta.w screen_shake
    bra .L2
.L1:
    stz.w screen_shake
    tdc
    tax
    stx.w shake_across
    stx.w shake_down
.L2:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C2:C136 BattleGfxScriptChangeLook
; WHAT IT DOES: Script command: gives a character in the party another look.
; HOW: The first parameter is his number, looked for at $2EC6; the second goes to $2EAE as
; the number of his picture. $7B78 is set to him, so that the routine that keeps the
; figures in line with their status sees to him at once and loads it. Nothing if he is not
; in the party.
; WAITS: as that routine does.
; Entry: nothing. Exit: A as that routine leaves it, or $80 when he was not found.
    %at($C2C136, $C2C0D8)
BattleGfxScriptChangeLook:
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    tdc
    tax
    stz.b display_scratch_1
.L1:
    lda.w member_character,x
    cmp.b display_scratch_2
    beq .L2
    inc.b display_scratch_1
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080
    bne .L1
    bra .L3
.L2:
    iny
    lda.b [anim_script_at],y
    sta.w party_display_records,x
    lda.b display_scratch_1
    sta.w status_picture_turn
    ldx.w animation_slot
    phx
    jsl BattleGfxShowStatusPictureFar
    plx
.L3:
    ldy.b anim_script_at
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C2:C171 BattleGfxScriptSoundOrder
; WHAT IT DOES: Script command: sends an order to the sound program.
; HOW: The three parameters are the order's bytes at $1300. $E9ED is not 0 meanwhile, so
; that the frame interrupt keeps off the ports.
; WAITS: for the sound program.
; Entry: nothing. Exit: the third parameter.
    %at($C2C171, $C2C113)
BattleGfxScriptSoundOrder:
    ldy.w #$0001
    inc.w sound_command_busy
    tdc
    tax
.L1:
    lda.b [anim_script_at],y
    sta.w sound_command,x
    iny
    inx
    cpx.w #$0003
    bne .L1
    jsl SoundDoorRequest
    stz.w sound_command_busy
    ldy.b anim_script_at
    iny
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C2:C194 BattleGfxScriptChangeBackground
; WHAT IT DOES: Script command: fades to another battle background.
; HOW: The parameter is its number; a far call does it.
; WAITS: for a frame at each step of the fades, and for the load.
; Entry: nothing. Exit: A as that routine leaves it.
    %at($C2C194, $C2C136)
BattleGfxScriptChangeBackground:
    ldy.w #$0001
    lda.b [anim_script_at],y
    jsl BattleGfxChangeBackgroundFar
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; The jump table of BattleGfxScriptExtraCommand.
    %at($C2C08C, $C2C02E)
BattleGfxScriptExtraTable:
    dw lo16(BattleGfxScriptFaceWay)
    dw lo16(BattleGfxScriptStayHere)
    dw lo16(BattleGfxScriptKeepPlace)
    dw lo16(BattleGfxScriptBackToKeptPlace)
    dw lo16(BattleGfxScriptGoalAtKeptPlace)
    dw lo16(BattleGfxScriptGoalAtCharacter)
    dw lo16(BattleGfxScriptPutMemberAt)
    dw lo16(BattleGfxScriptPoseByWay)
    dw lo16(BattleGfxScriptShiftGoal)
    dw lo16(BattleGfxScriptPoseByWayB)
    dw lo16(BattleGfxScriptChangeBackground)
    dw lo16(BattleGfxScriptSoundOrder)
    dw lo16(BattleGfxScriptChangeLook)
    dw lo16(BattleGfxScriptTurnedEnemyColours)
    dw lo16(BattleGfxScriptShakeScreen)
    dw lo16(BattleGfxScriptClearFlag2F52)
    dw lo16(BattleGfxScriptShowCharacter)
    dw lo16(BattleGfxScriptHoldStatusPictures)
