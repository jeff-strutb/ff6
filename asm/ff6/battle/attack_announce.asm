; The attack's entry in the list of things to show, and the line that names it on the screen.

; @routine C2:35AD BattleShowAttack
; WHAT IT DOES: Adds the attack as it now stands to the list of things to show, and remembers where.
; HOW: The place of the new entry is kept at $3A71 so that it can be rewritten later. Then the
; command, the attack and the two bytes after them are taken from $B4 and queued. Entered with a
; 16-bit A it does the same, and goes on in the same width.
; WAITS: no.
; Entry: nothing. Exit: what the queueing routine hands back.
    %at($C235AD, $C235A8)
BattleShowAttack:
    phx
    ldx.w display_orders_end
    stx.w display_order_rewritten
    plx
    jsr.w BattleAttackToEntry
    jmp.w BattleOrderAdd

; @routine C2:35BB BattleShowAttackInstead
; WHAT IT DOES: Rewrites the entry last added by BattleShowAttack with the attack as it now stands.
; HOW: Takes the four bytes from $B4 and runs on into BattleRewriteShown. The same with a 16-bit A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C235BB, $C235B6)
BattleShowAttackInstead:
    jsr.w BattleAttackToEntry

; @routine C2:35BE BattleRewriteShown
; WHAT IT DOES: Puts the four bytes at $3A28 over the entry at $3A71 of the list of things to show.
; HOW: The end of the list is moved back for the moment and put right afterwards. The same with a
; 16-bit A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C235BE, $C235B9)
BattleRewriteShown:
    phx
    php
    ldx.w display_orders_end
    phx
    ldx.w display_order_rewritten
    stx.w display_orders_end
    jsr.w BattleOrderAdd
    plx
    stx.w display_orders_end
    plp
    plx
    rts

; @routine C2:35D4 BattleAttackToEntry
; WHAT IT DOES: Puts the attack at $B4 to $B7 into the entry being made at $3A28.
; HOW: Two words.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C235D4, $C235CF)
BattleAttackToEntry:
    php
    rep #$20
    lda.b act_shown_order
    sta.w display_order
    lda.b act_shown_number
    sta.w display_order+2
    plp
    rts

; @routine C2:3666 BattleShowAttackName
; WHAT IT DOES: Queues the line at the top of the screen that names the attack, once for each attack.
; HOW: Bit 0 of $B2 is set while the name is still to be shown. $3412 is the kind of name; its
; routine gives the number to print, and may change the entry's first two bytes.
; WAITS: no.
; Entry: x the attacker, y anything. Exit: y, which is the attacker once a name was shown.
    %at($C23666, $C23661)
BattleShowAttackName:
    lda.b #$01
    trb.b act_switches
    beq BattleAttackReturn
    lda.w announce_kind
    bmi BattleAttackReturn
    phx
    txy
    sta.w display_order+1
    asl a
    tax
    lda.b #$01
    sta.w display_order
    jsr.w (BattleAttackNameTable,x)
    sta.w display_order+2
    plx
    jmp.w BattleOrderAdd

; @routine C2:3687 BattleNameOfAttack
; WHAT IT DOES: Names the attack by its own number.
; HOW: Hands back $B6.
; WAITS: no.
; Entry: nothing. Exit: the number to print.
    %at($C23687, $C23682)
BattleNameOfAttack:
    lda.b act_shown_number
    rts

; @routine C2:368A BattleNameOfChosen
; WHAT IT DOES: Names the attack by the number that was chosen for the command.
; HOW: Hands back $3A7D.
; WAITS: no.
; Entry: nothing. Exit: the number to print.
    %at($C2368A, $C23685)
BattleNameOfChosen:
    lda.w command_given+1
    rts

; @routine C2:368E BattleNameOfEsper
; WHAT IT DOES: Names a summons.
; HOW: The espers' attacks begin at $36, so the number is $B6 less that.
; WAITS: no.
; Entry: nothing. Exit: the number to print; false for an attack below the first esper.
    %at($C2368E, $C23689)
BattleNameOfEsper:
    sec
    lda.b act_shown_number
    sbc.b #$36
    rts

; @routine C2:3694 BattleNameOfCommand
; WHAT IT DOES: Names the attack by its command.
; HOW: Hands back $B5.
; WAITS: no.
; Entry: nothing. Exit: the number to print.
    %at($C23694, $C2368F)
BattleNameOfCommand:
    lda.b act_shown_kind
    rts

; @routine C2:3697 BattleNameOfEnemyOwnAttack
; WHAT IT DOES: Names the attack that an enemy has for itself.
; HOW: The entry becomes one of kind $11, which has a 16-bit number: the enemy's at $33A8.
; WAITS: no.
; Entry: y the attacker. Exit: the number's high byte.
    %at($C23697, $C23692)
BattleNameOfEnemyOwnAttack:
    lda.b #$11
    sta.w display_order
    lda.w rage_monster,y
    sta.w display_order+1
    lda.w rage_monster+1,y
    rts

; @routine C2:36A6 BattleNameOfDesperation
; WHAT IT DOES: Names attack $55, and makes the attack one that cannot be dodged.
; HOW: Sets bit 1 of $3A46, takes bit 1 off $11A2, sets bit 5 of $11A4, and makes the name one
; of the first kind.
; WAITS: no.
; Entry: nothing. Exit: the number to print.
    %at($C236A6, $C236A1)
BattleNameOfDesperation:
    lda.b #$02
    tsb.w aim_exceptions
    trb.w attack_flags_1
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$00
    sta.w display_order+1
    lda.b #$55
    rts

; @routine C2:36BB BattleNameOfChosenAttack
; WHAT IT DOES: Names the attack chosen for the command, from the list of attack names.
; HOW: Makes the name one of the first kind and hands back $3A7D.
; WAITS: no.
; Entry: nothing. Exit: the number to print.
    %at($C236BB, $C236B6)
BattleNameOfChosenAttack:
    lda.b #$00
    sta.w display_order+1
    lda.w command_given+1
    rts

; The jump table of BattleShowAttackName.
    %at($C236C4, $C236BF)
BattleAttackNameTable:
    dw lo16(BattleNameOfAttack)
    dw lo16(BattleNameOfChosen)
    dw lo16(BattleNameOfEsper)
    dw lo16(BattleAttackReturn)
    dw lo16(BattleNameOfAttack)
    dw lo16(BattleNameOfCommand)
    dw lo16(BattleNameOfEnemyOwnAttack)
    dw lo16(BattleNameOfDesperation)
    dw lo16(BattleNameOfChosenAttack)
