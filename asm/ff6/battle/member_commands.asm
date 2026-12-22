; The four commands of a character's menu: which they are, and which cannot be chosen now.

; @routine C2:527D BattleMenuCommandsJudge
; WHAT IT DOES: Marks which of a character's four commands cannot be chosen at this moment.
; HOW: The menu entries of three bytes lie where the table at C2:544A says; the flag is the top
; bit of the second byte, moved in from above. (battle_scratch_1 + 1) collects what the tests ask: $20 the
; character is an imp, $80 and $02 neither hand holds a weapon for Runic or SwdTech. Empty places
; and, for an imp, most commands are barred outright; the eight commands at C2:52E9 have a test
; each (table at C2:52F1). The character's bit at menus_to_refresh asks for the menu to be drawn again.
; WAITS: no.
; Entry: the character's slot. Exit: the slot, in Y.
    %at($C2527D, $C25265)
BattleMenuCommandsJudge:
    phx
    php
    rep #$30
    txy
    lda.l member_menu_places,x
    tax
    sep #$20
    lda.w battler_bit,y
    tsb.w menus_to_refresh
    lda.w fighter_states_1,y
    and.b #$20
    sta.b battle_scratch_1+1
    lda.w weapon_abilities,y
    ora.w weapon_abilities+1,y
    eor.b #$FF
    and.b #$82
    tsb.b battle_scratch_1+1
    lda.b #$04
    sta.b battle_scratch_1
.L1:
    phx
    sec
    tdc
    lda.w battle_work_ram,x
    bmi .L5
    pha
    clc
    lda.b battle_scratch_1+1
    bit.b #$20
    beq .L2
    lda.b 1,s
    asl a
    tax
    lda.l command_data,x
    bit.b #$04
    bne .L2
    sec
.L2:
    pla
    bcs .L5
    ldx.w #$0007
.L3:
    cmp.l menu_test_commands,x
    bne .L4
    txa
    asl a
    tax
    jsr.w (BattleMenuTestTable,x)
    bra .L5
.L4:
    dex
    bpl .L3
    clc
.L5:
    plx
    ror.w battle_work_ram+1,x
    inx
    inx
    inx
    dec.b battle_scratch_1
    bne .L1
    plp
    plx
    rts

; @routine C2:5301 BattleMenuTestFight
; WHAT IT DOES: Fight and Capture can always be chosen; with the relic for four attacks they are
; aimed another way.
; HOW: Bit 0 of fight_relics stands for the relic. The third byte of the menu entry, whose
; address the caller has on the stack, becomes $4E: a side at random, no choice.
; WAITS: no.
; Entry: the character's slot; the menu entry, on the caller's stack. Exit: always false, not
; barred.
    %at($C25301, $C252E9)
BattleMenuTestFight:
    lda.w fight_relics,y
    lsr a
    bcc .L1
    rep #$21
    lda.b 3,s
    tax
    sep #$20
    lda.b #$4E
    sta.w battle_work_ram+2,x
.L1:
    rts

; @routine C2:5314 BattleMenuTestVoice
; WHAT IT DOES: Magic, X-Magic and Lore are barred to somebody mute.
; HOW: Bit $08 of the second byte of statuses.
; WAITS: no.
; Entry: the character's slot; the answer when he is not mute. Exit: whether it is barred.
    %at($C25314, $C252FC)
BattleMenuTestVoice:
    lda.w fighter_states_1+1,y
    bit.b #$08
    beq .L1
    sec
.L1:
    rts

; @routine C2:531D BattleMenuTestSwdTech
; WHAT IT DOES: SwdTech is barred without a weapon for it.
; HOW: Bit 1 of (battle_scratch_1 + 1).
; WAITS: no.
; Entry: nothing. Exit: whether it is barred.
    %at($C2531D, $C25305)
BattleMenuTestSwdTech:
    lda.b battle_scratch_1+1
    lsr a
    lsr a
    rts

; @routine C2:5322 BattleMenuTestRunic
; WHAT IT DOES: Runic is barred without a weapon for it.
; HOW: Bit 7 of (battle_scratch_1 + 1).
; WAITS: no.
; Entry: nothing. Exit: whether it is barred.
    %at($C25322, $C2530A)
BattleMenuTestRunic:
    lda.b battle_scratch_1+1
    asl a
    rts

; @routine C2:5326 BattleMenuTestMorph
; WHAT IT DOES: Morph is barred while there is too little of its time saved up.
; HOW: It takes 16 or more at morph_time.
; WAITS: no.
; Entry: nothing. Exit: whether it is barred.
    %at($C25326, $C2530E)
BattleMenuTestMorph:
    lda.b #$0F
    cmp.w morph_time
    rts

; @routine C2:532C BattleMenuCommandsSetUp
; WHAT IT DOES: Makes a character's battle menu from the four commands in the saved game.
; HOW: In Magitek armor Fight (and Gau's Rage) becomes MagiTek, Magic, Item and Mimic stay, the
; rest goes. Where bit 0 of (script_variables + 11) rules that only magic counts, Fight becomes Magic and Magic
; goes. Then relics turn five commands into their better forms (C2:5452 into C2:5457, a bit of
; relic_effects_commands each from $04 for the last). Six commands have a test of their own (C2:5468, table
; at C2:545C) that may strike them out. Each entry goes out through the work RAM port to the
; place that the table at C2:544A gives: the command twice and how it is aimed, 0 for an empty
; place. A character left without Magic and Lore has no magic points.
; WAITS: no.
; Entry: the character's slot. Exit: nothing.
    %at($C2532C, $C25314)
BattleMenuCommandsSetUp:
    phx
    php
    rep #$30
    ldy.w member_record,x
    lda.l member_menu_places,x
    sta.l WMADDL
    lda.w character_commands,y
    sta.b states_to_set_1
    lda.w character_commands+2,y
    sta.b states_to_set_2
    lda.w character_status,y
    sep #$30
    bit.b #$08
    bne .L1
    lda.w script_variables+11
    lsr a
    bcc .L10
.L1:
    lda.w battler_character,x
    xba
    ldx.b #$03
.L2:
    lda.b states_to_set_1,x
    cmp.b #$01
    beq .L9
    cmp.b #$12
    beq .L9
    xba
    cmp.b #$0B
    bne .L4
    xba
    cmp.b #$10
    bne .L3
    lda.b #$00
.L3:
    xba
.L4:
    xba
    cmp.b #$00
    bne .L5
    lda.b #$1D
    bra .L6
.L5:
    cmp.b #$02
    beq .L6
    lda.b #$FF
.L6:
    sta.b states_to_set_1,x
    lda.w script_variables+11
    lsr a
    bcc .L9
    lda.b states_to_set_1,x
    cmp.b #$02
    beq .L7
    cmp.b #$1D
    bne .L8
    lda.b #$02
    bra .L8
.L7:
    lda.b #$FF
.L8:
    sta.b states_to_set_1,x
.L9:
    dex
    bpl .L2
.L10:
    tdc
    sta.b states_held_1
    sta.l WMADDH
    tay
.L11:
    lda.w states_to_set_1,y
    ldx.b #$04
    pha
    lda.b #$04
    sta.b battle_scratch_1
.L12:
    lda.l relic_commands,x
    cmp.b 1,s
    bne .L13
    lda.w relic_effects_commands
    bit.b battle_scratch_1
    beq .L13
    lda.l relic_commands_become,x
    sta.b 1,s
.L13:
    asl.b battle_scratch_1
    dex
    bpl .L12
    lda.b 1,s
    ldx.b #$05
.L14:
    cmp.l menu_keep_commands,x
    bne .L15
    txa
    asl a
    tax
    jsr.w (BattleMenuKeepTable,x)
    bra .L16
.L15:
    dex
    bpl .L14
.L16:
    pla
    sta.l WMDATA
    sta.l WMDATA
    asl a
    tax
    tdc
    bcs .L17
    lda.l command_data+1,x
.L17:
    sta.l WMDATA
    iny
    cpy.b #$04
    bne .L11
    lsr.b states_held_1
    bcs .L18
    lda.b 2,s
    tax
    rep #$20
    stz.w fighter_mp,x
    stz.w fighter_mp_most,x
.L18:
    plp
    plx
    rts

; @routine C2:540B BattleMenuKeepMorph
; WHAT IT DOES: Whether Morph is in the menu: not before it is learnt, and not while the
; character is to stay morphed.
; HOW: Bit $04 of (script_variables + 12) says it is learnt. Bit $04 of (script_variables + 11) says that the morph is to last:
; the character is morphed from the start, his time is filled up, and the command goes.
; WAITS: no.
; Entry: the command and the character's slot, both on the caller's stack. Exit: the command,
; or $FF when it is struck out.
    %at($C2540B, $C253F3)
BattleMenuKeepMorph:
    lda.b #$04
    bit.w script_variables+12
    beq BattleMenuStrike
    bit.w script_variables+11
    beq BattleMenuKeep
    lda.b 5,s
    tax
    lda.w states_set_marked_2+1,x
    ora.b #$08
    sta.w states_set_marked_2+1,x
    lda.b #$FF
    sta.w morph_time
    bra BattleMenuStrike

; @routine C2:5429 BattleMenuKeepMagic
; WHAT IT DOES: Magic and X-Magic are in the menu if the character knows a spell or carries an
; esper; then he has magic points as well.
; HOW: states_to_clear_2 is how many spells he knows, (states_to_clear_2 + 1) his esper with $FF for none.
; WAITS: no.
; Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out;
; states_held_1 marked if it stays.
    %at($C25429, $C25411)
BattleMenuKeepMagic:
    lda.b states_to_clear_2
    bne BattleMenuUsesPoints
    lda.b states_to_clear_2+1
    inc a
    bne BattleMenuUsesPoints

; @routine C2:5432 BattleMenuStrikeIf
; WHAT IT DOES: Strikes the command out if there is nothing behind it.
; HOW: By the zero flag of the test before it.
; WAITS: no.
; Entry: whether there is nothing; the command, on the caller's stack. Exit: the command, or
; $FF when it is struck out.
    %at($C25432, $C2541A)
BattleMenuStrikeIf:
    bne BattleMenuKeep

; @routine C2:5434 BattleMenuStrike
; WHAT IT DOES: Strikes the command being judged out of the menu.
; HOW: Its byte on the caller's stack becomes $FF.
; WAITS: no.
; Entry: nothing. Exit: $FF, the command struck out.
    %at($C25434, $C2541C)
BattleMenuStrike:
    lda.b #$FF
    sta.b 3,s

; @routine C2:5438 BattleMenuKeep
; WHAT IT DOES: Leaves the command as it is.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25438, $C25420)
BattleMenuKeep:
    rts

; @routine C2:5439 BattleMenuKeepDance
; WHAT IT DOES: Dance is in the menu once a dance is known.
; HOW: The bits of the known dances at dances_known.
; WAITS: no.
; Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out.
    %at($C25439, $C25421)
BattleMenuKeepDance:
    lda.w dances_known
    bra BattleMenuStrikeIf

; @routine C2:543E BattleMenuKeepLeap
; WHAT IT DOES: Leap is in the menu only on the Veldt.
; HOW: Bit $02 of the battle's flags at battle_request_flags.
; WAITS: no.
; Entry: the command, on the caller's stack. Exit: the command, or $FF when it is struck out.
    %at($C2543E, $C25426)
BattleMenuKeepLeap:
    lda.w battle_request_flags
    bit.b #$02
    bra BattleMenuStrikeIf

; @routine C2:5445 BattleMenuUsesPoints
; WHAT IT DOES: Notes that the character has a command that takes magic points. Lore comes here
; directly.
; HOW: Bit 0 of states_held_1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25445, $C2542D)
BattleMenuUsesPoints:
    lda.b #$01
    tsb.b states_held_1
    rts

; The jump table of BattleMenuCommandsJudge.
    %at($C252F1, $C252D9)
BattleMenuTestTable:
    dw lo16(BattleMenuTestMorph)
    dw lo16(BattleMenuTestRunic)
    dw lo16(BattleMenuTestSwdTech)
    dw lo16(BattleMenuTestVoice)
    dw lo16(BattleMenuTestVoice)
    dw lo16(BattleMenuTestVoice)
    dw lo16(BattleMenuTestFight)
    dw lo16(BattleMenuTestFight)

; The jump table of BattleMenuCommandsSetUp.
    %at($C2545C, $C25444)
BattleMenuKeepTable:
    dw lo16(BattleMenuKeepMorph)
    dw lo16(BattleMenuKeepLeap)
    dw lo16(BattleMenuKeepDance)
    dw lo16(BattleMenuKeepMagic)
    dw lo16(BattleMenuKeepMagic)
    dw lo16(BattleMenuUsesPoints)
