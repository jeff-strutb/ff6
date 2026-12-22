; Bringing in the attack behind a command: its figures, its targets, the item it uses.

; @routine C2:26D3 BattleLoadCommand
; WHAT IT DOES: Loads what a battle command does: how it may be aimed and the attack it stands for.
; HOW: Under $1E, the command's byte at C2:278A gives the first aiming bits for $BA and, in bits 1 and 2,
; which loader reads its second byte: none, item, magic or tool. The aiming byte $BB comes from the command
; table. A higher number takes the plain loader with aiming byte $40.
; WAITS: no.
; Entry: the command in the low half, the attack or item in the high. Exit: the command in the low half,
; what the loader left in the high, and the loader's carry.
    %at($C226D3, $C226CE)
BattleLoadCommand:
    phx
    phy
    pha
    stz.b act_aim_bits
    ldx.b #$40
    stx.b act_aim
    ldx.b #$00
    cmp.b #$1E
    bcs .L1
    tax
    lda.l command_load_ways,x
    pha
    and.b #$E1
    sta.b act_aim_bits
    lda.b 1,s
    and.b #$18
    lsr a
    tsb.b act_aim_bits
    txa
    asl a
    tax
    lda.l command_data+1,x
    sta.b act_aim
    pla
    and.b #$06
    tax
    xba
.L1:
    jsr.w (BattleLoadCommandTable,x)
    pla
    ply
    plx

; @routine C2:2707 BattleLoadCommandEnd
; WHAT IT DOES: Nothing: the common end of the loaders.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22707, $C22702)
BattleLoadCommandEnd:
    rts

; @routine C2:2708 BattleLoadTool
; WHAT IT DOES: Loader for tools: some are really attacks, the rest work as items.
; HOW: Five item numbers at C2:2778 have at C2:277D what must be taken off to get the attack's number.
; WAITS: no.
; Entry: the tool. Exit: what is left in A; true when no attack was loaded.
    %at($C22708, $C22703)
BattleLoadTool:
    ldx.b #$04
.L1:
    cmp.l tool_attack_items,x
    bne .L2
    sbc.l tool_attack_offsets,x
    bra BattleLoadSpell
.L2:
    dex
    bpl .L1
    sec

; @routine C2:271A BattleLoadItemAim
; WHAT IT DOES: Notes the item being used, and how it is aimed.
; HOW: The item's 30 byte record gives the aiming byte; an item that does nothing about wounds, stone or
; the undead ($C2 of its states) may not be used on the fallen, so bit 3 of $BA goes.
; WAITS: no.
; Entry: the item. Exit: the spell the item casts in the low half and the record's offset's
; high byte in the high; X its low byte; true for a spell byte with the top bit.
    %at($C2271A, $C22715)
BattleLoadItemAim:
    sta.w item_used
    jsr.w BattleItemRecordOffset
    rep #$10
    tax
    lda.l item_data+14,x
    sta.b act_aim
    lda.l item_data+21,x
    bit.b #$C2
    bne .L1
    lda.b #$08
    trb.b act_aim_bits
.L1:
    lda.l item_data+18,x
    sep #$10
    rts

; @routine C2:273C BattleLoadItem
; WHAT IT DOES: Loader for items. Gear that holds a spell casts it; potions and the like, from $E6 on,
; have no attack of their own.
; HOW: The spell number is the low six bits of the item's spell byte; without its top bit $B1
; gets bit 4, which keeps the item from being struck off as used.
; WAITS: no.
; Entry: the item. Exit: what is left in A; true when no attack was loaded.
    %at($C2273C, $C22737)
BattleLoadItem:
    cmp.b #$E6
    jsr.w BattleLoadItemAim
    bcs BattleLoadCommandEnd
    bmi .L1
    xba
    lda.b #$10
    tsb.b battle_marks
    xba
.L1:
    and.b #$3F

; @routine C2:274D BattleLoadSpell
; WHAT IT DOES: Loader for magic and everything else that is an attack by number.
; HOW: Notes the attack in $3410 and loads its record.
; WAITS: no.
; Entry: the attack. Exit: what is left in A; false, an attack was loaded.
    %at($C2274D, $C22748)
BattleLoadSpell:
    sta.w attack_used
    bra BattleLoadAttackAim

; @routine C2:2752 BattleLoadPlainAttack
; WHAT IT DOES: Loader for commands with no attack of their own: record $EE, the bare blow.
; HOW: Puts $EE in the attack's place and loads its record.
; WAITS: no.
; Entry: nothing. Exit: what is left in A; false.
    %at($C22752, $C2274D)
BattleLoadPlainAttack:
    lda.b #$EE

; @routine C2:2754 BattleLoadAttackAim
; WHAT IT DOES: Loads an attack's record and the way it is aimed.
; HOW: An aiming byte of $FF for the command means that the attack's own is to be used. Three bits of the
; attack's first flags go to $BA: bit 2 to bit 3, bit 4 to bit 6, bit 7 stays.
; WAITS: no.
; Entry: the attack. Exit: bit 7 of the flags in the low half; false.
    %at($C22754, $C2274F)
BattleLoadAttackAim:
    jsr.w BattleCopyAttackRecord
    lda.b act_aim
    inc a
    bne .L1
    lda.w attack_aim
    sta.b act_aim
.L1:
    lda.w attack_flags_1
    pha
    and.b #$04
    asl a
    tsb.b act_aim_bits
    lda.b 1,s
    and.b #$10
    asl a
    asl a
    tsb.b act_aim_bits
    pla
    and.b #$80
    tsb.b act_aim_bits
    rts

; @routine C2:2966 BattleCopyAttackRecord
; WHAT IT DOES: Copies an attack's 14 byte record from C4:6AC0 to $11A0, where the battle works on it.
; HOW: The special effect number at $11A9 is doubled for its jump tables; one past 127 becomes 0.
; WAITS: no.
; Entry: the attack. Exit: $FFFF, as the block move leaves A.
    %at($C22966, $C22961)
BattleCopyAttackRecord:
    phx
    php
    xba
    lda.b #$0E
    jsr.w BattleMultiplyBytes
    rep #$31
    adc.w #$6AC0
    tax
    ldy.w #$11A0
    lda.w #$000D
    mvn $7E,$C4
    sep #$20
    asl.w attack_effect
    bcc .L1
    stz.w attack_effect
.L1:
    plp
    plx
    rts

; @routine C2:298A BattleLoadBareCommand
; WHAT IT DOES: Loads the command now being carried out ($3A7C) as one without power of its own.
; HOW: Goes on with the next routine.
; WAITS: no.
; Entry: the command's second byte in the high half. Exit: $20 in the low half, the loader's in the high.
    %at($C2298A, $C22985)
BattleLoadBareCommand:
    lda.w command_given

; @routine C2:298D BattleLoadBareAttack
; WHAT IT DOES: Loads a command, then strips it: sure to hit, no special effect, no level or strength.
; HOW: Bit 5 of $11A4 set; $11A9, $11AF and $11AE cleared.
; WAITS: no.
; Entry: the command in the low half, its second byte in the high. Exit: $20 in the low half, the
; loader's in the high.
    %at($C2298D, $C22988)
BattleLoadBareAttack:
    jsr.w BattleLoadCommand
    lda.b #$20
    tsb.w attack_flags_3
    stz.w attack_effect
    stz.w attack_level
    stz.w attack_stat
    rts

; The jump table of BattleLoadCommand.
    %at($C22782, $C2277D)
BattleLoadCommandTable:
    dw lo16(BattleLoadPlainAttack)
    dw lo16(BattleLoadItem)
    dw lo16(BattleLoadSpell)
    dw lo16(BattleLoadTool)
