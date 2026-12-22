; The battle's small sounds: who may use the sound ports in this frame.

; @routine C1:17BD BattleGfxSoundRefuse
; WHAT IT DOES: Plays the sound of a choice that is not allowed.
; HOW: Sound command $22; the wish at $0095 is done with.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C117BD, $C11795)
BattleGfxSoundRefuse:
    lda.b #$22
    sta.l APUIO0
    stz.b sound_refused_asked
    rts

; @routine C1:17C6 BattleGfxSoundMove
; WHAT IT DOES: Plays the sound of the menu hand moving.
; HOW: Sound command $21; the wish at $0094 is done with.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C117C6, $C1179E)
BattleGfxSoundMove:
    lda.b #$21
    sta.l APUIO0
    stz.b sound_hand_moves_asked
    rts

; @routine C1:17CF BattleGfxSoundChoose
; WHAT IT DOES: Plays the sound of a choice made in a menu.
; HOW: Sound command $20; the wish at $0096 is done with.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C117CF, $C117A7)
BattleGfxSoundChoose:
    lda.b #$20
    sta.l APUIO0
    stz.b sound_chosen_asked
    rts

; @routine C1:17D8 BattleGfxSoundMenuOpens
; WHAT IT DOES: Plays the sound of a command menu opening, a different one for each party
; member.
; HOW: Sound command $28 and up, by the number $6198 keeps for the member whose menu it is.
; The wish at $0093 is done with.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: the carry of the sum,
; clear for every number in use.
    %at($C117D8, $C117B0)
BattleGfxSoundMenuOpens:
    lda.w menu_member
    and.b #$03
    tax
    lda.w member_menu_sound,x
    clc
    adc.b #$28
    sta.l APUIO0
    stz.b sound_menu_opens_asked
    rts

; @routine C1:17EB BattleGfxAskSoundFar
; WHAT IT DOES: Asks for a sound effect, for callers in other banks.
; HOW: Calls C1:17EF.
; WAITS: no.
; Entry: the effect's number, and its place at $0010. Exit: nothing.
    %at($C117EB, $C117C3)
BattleGfxAskSoundFar:
    jsr.w BattleGfxAskSound
    rtl

; @routine C1:17EF BattleGfxAskSound
; WHAT IT DOES: Asks for a sound effect, which the next frame interrupt sends.
; HOW: Leaves the three port values at $E9E8 and raises $E9EC. A second wish in the same
; frame takes the first one's place.
; WAITS: no.
; Entry: the effect's number, and at $0010 its place between the speakers. Exit: nothing.
    %at($C117EF, $C117C7)
BattleGfxAskSound:
    sta.w sound_ports_waiting+1
    lda.b display_scratch_1
    sta.w sound_ports_waiting+2
    lda.b #$18
    sta.w sound_ports_waiting
    inc.w sound_ports_asked
    rts

; @routine C1:1800 BattleGfxSendSound
; WHAT IT DOES: Sends one waiting sound to the sound program. Called once a frame.
; HOW: One a frame, the most important first: a sound effect, command $2C, then the
; menus' sounds (menu opens, hand moves, refused, chosen) and command $89. Nothing goes
; out while $E9ED says that a sound command is under way. Port 0 is written last, because
; it is what the sound program looks at.
; WAITS: no.
; Entry: the high byte of A, always 0, and the carry. Exit: the carry, changed only by the
; menu opening sound.
    %at($C11800, $C117D8)
BattleGfxSendSound:
    lda.w sound_command_busy
    bne .L7
    lda.w sound_ports_asked
    beq .L1
    lda.w sound_ports_waiting+2
    sta.l APUIO2
    lda.w sound_ports_waiting+1
    sta.l APUIO1
    lda.w sound_ports_waiting
    sta.l APUIO0
    stz.w sound_ports_asked
    rts
.L1:
    lda.w sound_command_2c_asked
    beq .L2
    lda.b #$2C
    sta.l APUIO0
    stz.w sound_command_2c_asked
    rts
.L2:
    lda.b sound_menu_opens_asked
    beq .L3
    jmp.w BattleGfxSoundMenuOpens
.L3:
    lda.b sound_hand_moves_asked
    beq .L4
    jmp.w BattleGfxSoundMove
.L4:
    lda.b sound_refused_asked
    beq .L5
    jmp.w BattleGfxSoundRefuse
.L5:
    lda.b sound_chosen_asked
    beq .L6
    jmp.w BattleGfxSoundChoose
.L6:
    lda.b sound_command_89_asked
    beq .L7
    lda.b #$89
    sta.l APUIO0
    stz.b sound_command_89_asked
.L7:
    rts
