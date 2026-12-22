; The start of the commands that cast a spell or use an item: Magic, Item, Throw, Tools, Slot, Dance.

; @routine C2:171A BattleCommandShock
; WHAT IT DOES: Starts Shock.
; HOW: It is spell $82.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2171A, $C21715)
BattleCommandShock:
    lda.b #$82
    bra BattleCommandFixedSpell

; @routine C2:171E BattleCommandHealth
; WHAT IT DOES: Starts Health.
; HOW: It is spell $2E.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2171E, $C21719)
BattleCommandHealth:
    lda.b #$2E

; @routine C2:1720 BattleCommandFixedSpell
; WHAT IT DOES: Starts a command that is always the same spell.
; HOW: Notes the spell and goes on with caption kind 5.
; WAITS: no.
; Entry: spell; actor. Exit: x and y as the attack leaves them.
    %at($C21720, $C2171B)
BattleCommandFixedSpell:
    sta.b act_shown_number
    lda.b #$05
    bra BattleCastSpell

; @routine C2:1726 BattleCommandSlot
; WHAT IT DOES: Starts what the slot reels brought up.
; HOW: Spell $94 has caption 7. Below $51 it is an esper that comes. $FE, the worst spin,
; is told with message 7 and goes on like any other spell. The actor takes no step
; forward (bit 4 of B0).
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21726, $C21721)
BattleCommandSlot:
    lda.b #$10
    trb.b battle_start_marks
    lda.b act_shown_number
    cmp.b #$94
    bne .L1
    lda.b #$07
    bra BattleCastSpell
.L1:
    cmp.b #$51
    bcc BattleCommandSummon
    cmp.b #$FE
    bne BattleCommandMagic
    lda.b #$07
    sta.w act_message

; @routine C2:1741 BattleCommandMagic
; WHAT IT DOES: Starts Magic and X-Magic.
; HOW: Terra (character 0) in the scene that sets bit 1 of 3EBC: the bit is used up, act
; $23 number 6 is put in line, and this spell cannot miss. Then it is a spell like any other.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21741, $C2173C)
BattleCommandMagic:
    cpy.b #$08
    bcs BattleCommandSpell
    lda.w battler_character,y
    cmp.b #$00
    bne BattleCommandSpell
    lda.b #$02
    trb.w script_variables+12
    beq BattleCommandSpell
    ldx.b #$06
    lda.b #$23
    jsr.w BattleActNow
    lda.b #$20
    tsb.w attack_flags_3

; @routine C2:175F BattleCommandSpell
; WHAT IT DOES: Starts Lore, MagiTek and every act that is a spell with its own name.
; HOW: Caption kind 0.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2175F, $C2175A)
BattleCommandSpell:
    lda.b #$00
    bra BattleCastSpell

; @routine C2:1763 BattleCommandSummon
; WHAT IT DOES: Starts Summon.
; HOW: Caption kind 2.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21763, $C2175E)
BattleCommandSummon:
    lda.b #$02

; @routine C2:1765 BattleCastSpell
; WHAT IT DOES: Sets a spell out and carries it out.
; HOW: The spell in B6 is loaded with the command, then the caster's figures. What the
; slots bring (command $0F) costs no magic points.
; WAITS: no.
; Entry: caption, its kind; actor. Exit: x the actor, y as the attack leaves it.
    %at($C21765, $C21760)
BattleCastSpell:
    sta.w announce_kind
    tyx
    lda.b act_shown_number
    jsr.w BattleLoadWithCommand
    jsr.w BattleTakeAttackerStrength
    lda.b act_shown_kind
    cmp.b #$0F
    bne .L1
    stz.w attack_mp_cost
.L1:
    jmp.w BattleCarryOutAttack

; @routine C2:177D BattleCommandDance
; WHAT IT DOES: Starts Dance.
; HOW: The dancer is marked in 3EF8 and his dance kept in 32E1. If the ground (11E2)
; already is the dance's own, a step of it is cast. If not, he has an even chance: he
; brings the dance's ground with him (B7 and 11E2) and casts, or he stumbles, which ends
; the dance, shows message 6 and passes as command $20.
; WAITS: no.
; Entry: a, its high byte handed on when he stumbles; actor. Exit: x and y as the attack leaves
; them; x the actor when he stumbles.
    %at($C2177D, $C21778)
BattleCommandDance:
    lda.w fighter_states_2,y
    ora.b #$01
    sta.w fighter_states_2,y
    lda.b #$FF
    sta.b act_shown_detail
    lda.w dance_chosen,y
    bpl .L1
    lda.w dance_picked
    sta.w dance_chosen,y
.L1:
    ldx.w battle_ground
    cmp.l ground_dance,x
    beq BattleCommandMagic
    jsr.w BattleTossCoin
    bcc .L2
    tax
    lda.l dance_grounds,x
    sta.b act_shown_detail
    sta.w battle_ground
    jmp.w BattleCommandMagic
.L2:
    lda.w fighter_states_2,y
    and.b #$FE
    sta.w fighter_states_2,y
    tyx
    lda.b #$06
    sta.w act_message
    lda.b #$20
    sta.b act_shown_kind
    jsr.w BattleLoadBareAttack
    jmp.w BattleStrikeSelf

; @routine C2:1885 BattleCommandTools
; WHAT IT DOES: Starts Tools.
; HOW: B6 becomes the tool's number, counted from item $A3: the subtraction of $A2 also
; takes the borrow of the clear carry that the jump to here leaves.
; WAITS: no.
; Entry: actor; no_borrow, false. Exit: x and y as the attack leaves them.
    %at($C21885, $C21880)
BattleCommandTools:
    lda.b act_shown_number
    sbc.b #$A2
    sta.b act_shown_number
    bra BattleUseItem

; @routine C2:188D BattleCommandThrow
; WHAT IT DOES: Starts Throw.
; HOW: The damage step BD is 2, twice the damage, and bit 4 of B3 is cleared.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C2188D, $C21888)
BattleCommandThrow:
    lda.b #$02
    sta.b strength_steps+1
    lda.b #$10
    trb.b act_switches_2
    bra BattleUseItem

; @routine C2:1897 BattleCommandItem
; WHAT IT DOES: Starts Item.
; HOW: Clears the mark at 3414 and bit 7 of B3.
; WAITS: no.
; Entry: actor. Exit: x and y as the attack leaves them.
    %at($C21897, $C21892)
BattleCommandItem:
    stz.w damage_varies
    lda.b #$80
    trb.b act_switches_2

; @routine C2:189E BattleUseItem
; WHAT IT DOES: Uses an item, thrown, worked as a tool or simply taken.
; HOW: The item at 3A7D is loaded with the command. The item is put back afterwards if
; bit 4 of B1 is set; if not, 32F4 forgets it. The loader's carry tells an item that has
; an effect of its own from one that casts a spell. The first kind is set out from 3411;
; unless it is for the fallen (the states $C2 at 11AA), those already gone from the
; battle are taken off its targets. The second kind casts the spell at 3410 (command 1
; then passes as 2) without magic points, reflection or a miss.
; WAITS: no.
; Entry: actor. Exit: x the actor, y as the attack leaves it.
    %at($C2189E, $C21899)
BattleUseItem:
    tyx
    lda.b #$01
    sta.w announce_kind
    lda.w command_given+1
    jsr.w BattleLoadWithCommand
    lda.b #$10
    trb.b battle_marks
    bne .L1
    lda.b #$FF
    sta.w battler_item_held,x
.L1:
    lda.w battler_bit,x
    tsb.w items_to_hand_back
    lda.b act_shown_kind
    bcc .L3
    cmp.b #$02
    lda.w item_used
    jsr.w BattleItemAsAttack
    lda.w attack_states
    bit.b #$C2
    bne .L2
    rep #$20
    lda.w members_able
    ora.w party_enemies_standing
    and.b act_targets
    sta.b act_targets
    sep #$20
    lda.b #$04
    trb.b act_switches_2
.L2:
    jmp.w BattleCarryOutAttack
.L3:
    cmp.b #$01
    bne .L4
    inc.b act_shown_kind
    lda.w attack_used
    sta.b act_shown_number
.L4:
    stz.b strength_steps+1
    jsr.w BattleTakeAttackerStrength
    lda.b #$02
    tsb.w attack_flags_2
    lda.b #$20
    tsb.w attack_flags_3
    lda.b #$08
    trb.b act_aim_bits
    stz.w attack_mp_cost
    jmp.w BattleCarryOutAttack

; @routine C2:19B2 BattleCommandLoreWithRequest
; WHAT IT DOES: Starts command $1E: a spell carried out as Lore, with a display request of its own after it.
; HOW: The command becomes $0C. Afterwards request 6 with detail $21 joins the list.
; WAITS: no.
; Entry: actor. Exit: x and y as the spell left them.
    %at($C219B2, $C219AD)
BattleCommandLoreWithRequest:
    lda.b #$0C
    sta.b act_shown_kind
    jsr.w BattleCommandSpell
    lda.b #$21
    xba
    lda.b #$06
    jmp.w BattleOrderAddWord

; @routine C2:19C1 BattleLoadWithCommand
; WHAT IT DOES: Loads an attack for the command being carried out.
; HOW: The loader wants the command in the low byte and its spell or item in the high one.
; WAITS: no.
; Entry: number, the spell or item. Exit: a and c as the loader leaves them.
    %at($C219C1, $C219BC)
BattleLoadWithCommand:
    xba
    lda.b act_shown_kind
    jmp.w BattleLoadCommand
