; What else happens to a battler when a status comes to it or leaves it.

; @routine C2:45CB BattleStatusVanishSet
; WHAT IT DOES: A battler vanishes: a monster is noted as one that is not drawn.
; HOW: The battler's bit among the monsters goes on in monsters_not_drawn; a character has none there.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C245CB, $C245B3)
BattleStatusVanishSet:
    phx
    ldx.w battler_bit+1,y
    txa
    tsb.w monsters_not_drawn
    plx
    rts

; @routine C2:45D5 BattleStatusVanishCleared
; WHAT IT DOES: A battler is seen again: a monster is taken off the list of those not drawn.
; HOW: The battler's bit among the monsters goes off in monsters_not_drawn.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C245D5, $C245BD)
BattleStatusVanishCleared:
    phx
    ldx.w battler_bit+1,y
    txa
    trb.w monsters_not_drawn
    plx
    rts

; @routine C2:45DF BattleStatusImpChanged
; WHAT IT DOES: A battler becomes an imp or stops being one.
; HOW: Bits $88 of the battler's list of things to put right, and for a character the
; equipment is worked out anew.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C245DF, $C245C7)
BattleStatusImpChanged:
    lda.w #$0088
    jsr.w BattlePutRightLater

; @routine C2:45E5 BattleStatusEquipmentAnew
; WHAT IT DOES: Asks for a character's figures to be worked out from the equipment again.
; Also what the end of rage does.
; HOW: Counts up the character's byte at hands_changed, as 16 bits: from $FF it would carry into
; the next character's. Monsters are left alone.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C245E5, $C245CD)
BattleStatusEquipmentAnew:
    cpy.b #$08
    bcs .L1
    phx
    tya
    lsr a
    tax
    inc.w hands_changed,x
    plx
.L1:
    rts

; @routine C2:45F2 BattleStatusFallenCleared
; WHAT IT DOES: Petrify or wound leaves a battler: it stands again.
; HOW: A monster goes back among those standing, whatever the battler was about to do is
; called off, and bit $40 joins its list of things to put right.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C245F2, $C245DA)
BattleStatusFallenCleared:
    jsr.w BattleMonsterStandsAgain
    lda.w #$4000
    jsr.w BattleBattlerFlagsSet
    lda.w #$0040
    bra BattlePutRightLater

; @routine C2:4600 BattleStatusWoundSet
; WHAT IT DOES: A battler is wounded: the statuses a wound takes away go.
; HOW: Petrify and condemned ($0140) go first, wound itself is kept from going, and the rest
; is as for petrify.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24600, $C245E8)
BattleStatusWoundSet:
    lda.w #$0140
    jsr.w BattleMeetOpposites
    lda.w #$0080
    trb.b states_to_clear_1

; @routine C2:460B BattleStatusPetrifySet
; WHAT IT DOES: A battler is petrified, or wounded: it is noted as fallen and loses the
; statuses that do not outlast that.
; HOW: Notes it in fell_just_now, takes away $FE15 of the first two bytes of statuses and $9BFF of
; the other two, those that are there or coming, clears bit $4000 at battler_act_marks and goes on as
; for sleep.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C2460B, $C245F3)
BattleStatusPetrifySet:
    jsr.w BattleNoteFallen
    lda.w #$FE15
    jsr.w BattleMeetOpposites
    lda.b states_held_2
    ora.b states_to_set_2
    and.w #$9BFF
    tsb.b states_to_clear_2
    lda.w battler_act_marks,y
    and.w #$BFFF
    sta.w battler_act_marks,y

; @routine C2:4626 BattleStatusOutOfAction
; WHAT IT DOES: What sleep, petrify and wound have in common.
; HOW: Clears bit $80 of the battler's flags at fighter_marks and sets bit $40 of its list of
; things to put right.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24626, $C2460E)
BattleStatusOutOfAction:
    lda.w fighter_marks,y
    and.w #$FF7F
    sta.w fighter_marks,y
    lda.w #$0040
    bra BattlePutRightLater

; @routine C2:4634 BattleStatusSleepSet
; WHAT IT DOES: A battler falls asleep.
; HOW: Winds up the sleep counter to 18.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24634, $C2461C)
BattleStatusSleepSet:
    php
    sep #$20
    lda.b #$12
    sta.w sleep_timer,y
    plp
    bra BattleStatusOutOfAction

; @routine C2:463F BattleStatusCondemnedSet
; WHAT IT DOES: A battler is condemned.
; HOW: Bit $20 of its list of things to put right, which starts the count.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C2463F, $C24627)
BattleStatusCondemnedSet:
    lda.w #$0020
    bra BattlePutRightLater

; @routine C2:4644 BattleStatusCondemnedCleared
; WHAT IT DOES: A battler is no longer condemned.
; HOW: Bit $10 of its list of things to put right, which ends the count.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24644, $C2462C)
BattleStatusCondemnedCleared:
    lda.w #$0010
    bra BattlePutRightLater

; @routine C2:4649 BattleStatusMuteChanged
; WHAT IT DOES: A battler loses its voice or finds it again.
; HOW: Bit $08 of its list of things to put right.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24649, $C24631)
BattleStatusMuteChanged:
    lda.w #$0008

; @routine C2:464C BattlePutRightLater
; WHAT IT DOES: Adds to the list of things to put right for a battler once the act is over.
; HOW: Sets the bits at battler_requests. With a 16-bit A the byte after it, which belongs to the same
; battler, is written too, with the high byte's bits.
; WAITS: no.
; Entry: the bits; the battler's slot. Exit: nothing.
    %at($C2464C, $C24634)
BattlePutRightLater:
    ora.w battler_requests,y
    sta.w battler_requests,y
    rts

; @routine C2:4653 BattleStatusSleepCleared
; WHAT IT DOES: A battler wakes: whatever it was about to do is called off.
; HOW: Bit $4000 of its flags.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24653, $C2463B)
BattleStatusSleepCleared:
    lda.w #$4000

; @routine C2:4656 BattleBattlerFlagsSet
; WHAT IT DOES: Sets bits among a battler's flags.
; HOW: Both bytes at fighter_marks.
; WAITS: no.
; Entry: the bits; the battler's slot. Exit: nothing.
    %at($C24656, $C2463E)
BattleBattlerFlagsSet:
    ora.w fighter_marks,y
    sta.w fighter_marks,y
    rts

; @routine C2:465D BattleStatusSeizureSet
; WHAT IT DOES: Seizure ends regen.
; HOW: Regen joins the statuses that go.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2465D, $C24645)
BattleStatusSeizureSet:
    lda.w #$0002
    tsb.b states_to_clear_2
    rts

; @routine C2:4663 BattleStatusRegenSet
; WHAT IT DOES: Regen ends seizure.
; HOW: Seizure joins the statuses that go.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24663, $C2464B)
BattleStatusRegenSet:
    lda.w #$4000
    tsb.b states_to_clear_1
    rts

; @routine C2:4669 BattleStatusSlowSet
; WHAT IT DOES: Slow ends haste.
; HOW: Haste is the status to go; the rest is shared.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24669, $C24651)
BattleStatusSlowSet:
    lda.w #$0008
    bra BattleStatusSpeedReplaced

; @routine C2:466E BattleStatusHasteSet
; WHAT IT DOES: Haste ends slow.
; HOW: Slow is the status to go; the rest is shared.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C2466E, $C24656)
BattleStatusHasteSet:
    lda.w #$0004

; @routine C2:4671 BattleStatusSpeedReplaced
; WHAT IT DOES: The one of slow and haste that was there goes, and the speed is set anew.
; HOW: Joins it to the statuses that go.
; WAITS: no.
; Entry: the status to go; the battler's slot. Exit: nothing.
    %at($C24671, $C24659)
BattleStatusSpeedReplaced:
    tsb.b states_to_clear_2

; @routine C2:4673 BattleStatusSpeedChanged
; WHAT IT DOES: Slow or haste came or went.
; HOW: Bit $04 of the battler's list of things to put right.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24673, $C2465B)
BattleStatusSpeedChanged:
    lda.w #$0004
    bra BattlePutRightLater

; @routine C2:4678 BattleStatusMorphChanged
; WHAT IT DOES: A battler morphs or turns back.
; HOW: Bit $02 of its list of things to put right.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24678, $C24660)
BattleStatusMorphChanged:
    lda.w #$0002
    bra BattlePutRightLater

; @routine C2:467D BattleStatusStopSet
; WHAT IT DOES: A battler is stopped.
; HOW: Winds up the stop counter to 18.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C2467D, $C24665)
BattleStatusStopSet:
    php
    sep #$20
    lda.b #$12
    sta.w stop_timer,y
    plp
    rts

; @routine C2:4687 BattleStatusReflectSet
; WHAT IT DOES: A battler reflects spells.
; HOW: Winds up the reflect counter to 26.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24687, $C2466F)
BattleStatusReflectSet:
    php
    sep #$20
    lda.b #$1A
    sta.w reflect_timer,y
    plp
    rts

; @routine C2:4691 BattleStatusFrozenSet
; WHAT IT DOES: A battler is frozen.
; HOW: Winds up the freeze counter to 34.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C24691, $C24679)
BattleStatusFrozenSet:
    php
    sep #$20
    lda.b #$22
    sta.w freeze_timer,y
    plp
    rts

; @routine C2:469B BattleStatusNothingMore
; WHAT IT DOES: Nothing: most statuses have no more to them than their bit.
; HOW: A bare return, for the tables.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2469B, $C24683)
BattleStatusNothingMore:
    rts

; @routine C2:469C BattleMonsterStandsAgain
; WHAT IT DOES: Puts a monster back among those standing.
; HOW: Its bit goes on in enemies_left and off in monsters_fallen, the fallen. A character's is 0.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C2469C, $C24684)
BattleMonsterStandsAgain:
    phx
    ldx.w battler_bit+1,y
    txa
    tsb.w enemies_left
    trb.w monsters_fallen
    plx
    rts

; @routine C2:46A9 BattleNoteFallen
; WHAT IT DOES: Notes a battler as one that has fallen, for the last act some have.
; HOW: Its bit goes on in fell_just_now.
; WAITS: no.
; Entry: the battler's slot. Exit: nothing.
    %at($C246A9, $C24691)
BattleNoteFallen:
    lda.w battler_bit,y
    tsb.w fell_just_now
    rts
