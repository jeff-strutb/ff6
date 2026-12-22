; The page on which a spell's target in the party is chosen: its windows, the spell and its cost.

; @routine C3:5807 MenuPortraitAskAway
; WHAT IT DOES: Asks a portrait's task to end.
; HOW: Sets the byte whose top bit the task looks at.
; WAITS: no.
; Entry: the task's place at $60. Exit: nothing.
    %at($C35807, $C35E66)
MenuPortraitAskAway:
    tdc
    lda.b menu_portrait_slots
    tax
    lda.b #$FF
    sta.l menu_task_own,x
    rts

; @routine C3:5812 MenuCastDraw
; WHAT IT DOES: Draws the page for casting a spell on the party: three windows, the members, the
; spell's name and its cost.
; HOW: The frames go out on layer 2, the members and the spell on layers 1 and 3. $35 moves a
; layer 64 lines.
; WAITS: for the part of a line outside the picture.
; Entry: the spell's place in the list at $4B, the member at $28. Exit: nothing.
    %at($C35812, $C35E71)
MenuCastDraw:
    jsr.w MenuClearLayer2
    ldy.w #ver($583F,$5E9E)
    jsr.w MenuWindowHere
    ldy.w #ver($5843,$5EA2)
    jsr.w MenuWindowHere
    ldy.w #ver($5847,$5EA6)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1Second
    ldy.w #$FFC0
    sty.b menu_layer1_across
    lda.b #$02
    tsb.b menu_mode_flags
    jsr.w MenuMembersDrawClean
    jsr.w MenuCastSpell
    jmp.w MenuMapsSend

; @routine C3:584B MenuCastSpell
; WHAT IT DOES: Writes the chosen spell's name on the casting page, and what it costs.
; HOW: The label "MP Needed" (US), the name by the list's common writer, then two digits. At the
; end the text at $7E:9E89, still the name, is written once more to no effect.
; WAITS: for the part of a line outside the picture.
; Entry: the spell's place in the list at $4B. Exit: carry from the last text.
    %at($C3584B, $C35EAA)
MenuCastSpell:
    lda.b #$20
    sta.b menu_text_attribute
if !JP == 0
    ldy.w #$5889
    jsr.w MenuTextHere
    ldy.w #$588E
else
    ldy.w #$5EE2
endif
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    tdc
    lda.b menu_hand_number
    sta.b menu_scratch_entry
    jsr.w MenuSpellNames
    rep #$20
    lda.w #ver($790D,$78CF)
    sta.l menu_built_text
    sep #$20
    jsr.w MenuListEntry
    jsr.w MenuBuildName
    jsr.w MenuBuiltText
    jsr.w MenuListEntry
    jsr.w MenuAttackCost
    jsr.w MenuNumberByte
    ldx.w #ver($7A0F,$7A53)
    jsr.w MenuDigitsLastTwoOfThree
    jmp.w MenuBuiltText
