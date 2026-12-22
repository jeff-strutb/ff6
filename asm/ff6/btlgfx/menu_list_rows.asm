; The lists a battle menu shows: items, spells, lores, rages, dances and the rest. Before
; a list's window opens, its rows are written and sent to video memory one a frame.

; @routine C1:5726 BattleGfxListRowDone
; WHAT IT DOES: Has the row just written sent to video memory and counts it.
; HOW: The low two bits of the count at $7BA5 pick the row's place from four addresses at
; C1:828E. $7BA9 asks the interrupt to send it. After the fourth row the count is cleared.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index.
; Exit: true when that was the last row.
    %at($C15726, $C1570D)
BattleGfxListRowDone:
    lda.w list_rows_count
    and.b #$03
    asl a
    tax
    lda.l list_ring_vram,x
    sta.w list_row_vram
    lda.l list_ring_vram+1,x
    sta.w list_row_vram+1
    inc.w list_row_send
    inc.w list_next_row
    inc.w list_rows_count
    lda.w list_rows_count
    cmp.b #$84
    bne .L1
    stz.w list_rows_count
    sec
    rts
.L1:
    clc
    rts

; @routine C1:5766 BattleGfxListItems
; WHAT IT DOES: Menu step 9, and the command Item: writes the rows of the item list, one a
; frame, and has its window opened.
; HOW: Sets itself as the step, starts at the member's top line at $8947, and after four
; rows gives job 7 and the item list's steps.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C15766, $C1574D)
BattleGfxListItems:
    stz.w item_held
    stz.w list_shows_pairs
    lda.b #$09
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w item_menu_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawItemRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$07
    sta.w menu_jobs
    lda.b #$02
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:579D BattleGfxListSpells
; WHAT IT DOES: Menu step $0D, and the command Magic: writes the rows of the spell list,
; one a frame, and has its window opened.
; HOW: As the item list, with the member's top line at $8913. Before the first row the
; cost of the spell under the cursor goes to $6178. Then job $0B and the spell list's
; steps.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C1579D, $C15784)
BattleGfxListSpells:
    lda.b #$0D
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxPlaceOfSpell
if !JP == 0
    lda.w spell_entries+3,x
else
    lda.w spell_entries-213,x
endif
    sta.w cost_shown
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w spell_list_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
if !JP == 0
    jsr.w BattleGfxDrawSpellRow
else
    jsr.w BattleGfxDrawSpellTripleRow
endif
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$0B
    sta.w menu_jobs
    lda.b #$04
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:57EB BattleGfxPickItems
; WHAT IT DOES: Picks the items that can be thrown, or used as tools, out of a part of the
; member's items.
; HOW: An item whose flags have the bit in $7BA4 is written to the list at $4005: its
; number, how many there are, and its place among the items. $7BA1 and $7B9F keep where
; reading and writing have got to, $7BA3 counts the places, and $7B9E goes on to the next
; part for the coming frame.
; WAITS: no.
; Entry: the offset at which this part ends. Exit: the end of the picked out list so
; far, carry set.
    %at($C157EB, $C157D2)
BattleGfxPickItems:
    stx.b battle_nmi_scratch_6
    lda.w pick_items_flag
    sta.b battle_nmi_scratch_7
    lda.w pick_items_place
    sta.b battle_nmi_scratch_7+1
if !JP == 0
    ldx.w pick_items_to
else
    ldx.w jp_pick_items_to
endif
    ldy.w pick_items_from
.L1:
    lda.w battle_inventory+1,y
    and.b battle_nmi_scratch_7
    beq .L2
    lda.w battle_inventory,y
    sta.w picked_items,x
    lda.w battle_inventory+3,y
    sta.w picked_items+1,x
    lda.w battle_inventory+2,y
    sta.w picked_items+2,x
    inx
    inx
    inx
.L2:
    inc.b battle_nmi_scratch_7+1
    iny
    iny
    iny
    iny
    iny
    cpy.b battle_nmi_scratch_6
    bne .L1
if !JP == 0
    stx.w pick_items_to
else
    stx.w jp_pick_items_to
endif
    sty.w pick_items_from
    inc.w pick_items_part
    lda.b battle_nmi_scratch_7+1
    sta.w pick_items_place
    rts

; @routine C1:5833 BattleGfxPickTools
; WHAT IT DOES: Starts picking out the tools, first of four frames.
; HOW: Bit 6 of an item's flags marks a tool.
; WAITS: no.
; Entry: nothing. Exit: the place count in A, carry set.
    %at($C15833, $C1581A)
BattleGfxPickTools:
    lda.b #$40
    bra BattleGfxPickItemsFirst

; @routine C1:5837 BattleGfxPickThrown
; WHAT IT DOES: Starts picking out what can be thrown, first of four frames.
; HOW: Bit 5 of an item's flags marks it.
; WAITS: no.
; Entry: nothing. Exit: the place count in A, carry set.
    %at($C15837, $C1581E)
BattleGfxPickThrown:
    lda.b #$20

; @routine C1:5839 BattleGfxPickItemsFirst
; WHAT IT DOES: Goes through the first 64 of the member's items for a picked out list.
; HOW: Keeps the bit looked for, sets all places to the start and does the first part.
; WAITS: no.
; Entry: the bit of the items' flags to look for.
; Exit: the place count in A, carry set.
    %at($C15839, $C15820)
BattleGfxPickItemsFirst:
    sta.w pick_items_flag
    tdc
    tax
if !JP == 0
    stx.w pick_items_to
else
    stx.w jp_pick_items_to
endif
    stx.w pick_items_from
    stz.w pick_items_place
    ldx.w #$0140
    jmp.w BattleGfxPickItems

; @routine C1:584D BattleGfxPickItemsSecond
; WHAT IT DOES: Goes through the second 64 of the member's items, on the next frame.
; HOW: As the first part, up to offset $0280.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C1584D, $C15834)
BattleGfxPickItemsSecond:
    ldx.w #$0280
    jmp.w BattleGfxPickItems

; @routine C1:5853 BattleGfxPickItemsThird
; WHAT IT DOES: Goes through the third 64 of the member's items, on the frame after.
; HOW: As the first part, up to offset $03C0.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C15853, $C1583A)
BattleGfxPickItemsThird:
    ldx.w #$03C0
    jmp.w BattleGfxPickItems

; @routine C1:5859 BattleGfxPickItemsLast
; WHAT IT DOES: Goes through the last 64 of the member's items and marks the rest of the
; picked out list as empty.
; HOW: Writes number $FF and count 0 up to the 256th entry.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C15859, $C15840)
BattleGfxPickItemsLast:
    ldx.w #$0500
    jsr.w BattleGfxPickItems
    lda.b #$FF
.L1:
    cpx.w #$0300
    beq .L2
    sta.w picked_items,x
    stz.w picked_items+1,x
    inx
    inx
    inx
    bra .L1
.L2:
    rts

; @routine C1:5872 BattleGfxListThrow
; WHAT IT DOES: Menu step $2B, and the command Throw: gathers what can be thrown, then
; shows the list of it.
; HOW: Sets itself as the step. $7B9E says which of five parts comes: four frames pick out
; the items, then the rows are written.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0, goes into the index. Exit: what the part hands back.
    %at($C15872, $C15859)
BattleGfxListThrow:
    lda.b #$2B
    sta.w menu_steps
    lda.w pick_items_part
    asl a
    tax
    jmp.w (BattleGfxListThrowStepTable,x)

; @routine C1:587F BattleGfxListThrowRows
; WHAT IT DOES: Writes the rows of the list of things to throw, one a frame, and has its
; window opened.
; HOW: As the item list, with the member's top line at $8953. The US version shows the
; kind of each thing in a row of its own, the Japanese one two things to a row. Then job
; $1D and the list's steps, and the gathering is set back to its first part.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C1587F, $C15866)
BattleGfxListThrowRows:
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w throw_list_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
if !JP == 0
    jsr.w BattleGfxDrawCountedRow
else
    jsr.w BattleGfxDrawToolPairRow
endif
    jsr.w BattleGfxListRowDone
    bcc .L2
    stz.w pick_items_part
    lda.b #$1D
    sta.w menu_jobs
    lda.b #$0E
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:58AE BattleGfxListTools
; WHAT IT DOES: Menu step $2E, and the command Tools: gathers the tools, then shows the
; list of them.
; HOW: Sets itself as the step. $7B9E says which of five parts comes: four frames pick out
; the tools, then the rows are written.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0, goes into the index. Exit: what the part hands back.
    %at($C158AE, $C15895)
BattleGfxListTools:
    lda.b #$2E
    sta.w menu_steps
    lda.w pick_items_part
    asl a
    tax
    jmp.w (BattleGfxListToolsStepTable,x)

; @routine C1:58BB BattleGfxListToolsRows
; WHAT IT DOES: Writes the rows of the list of tools, one a frame, and has its window
; opened.
; HOW: As the item list, with the member's top line at $895F and two tools to a row. Then
; job $20 and the list's steps, and the gathering is set back to its first part.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C158BB, $C158A2)
BattleGfxListToolsRows:
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w tools_list_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawToolPairRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    stz.w pick_items_part
    lda.b #$20
    sta.w menu_jobs
    lda.b #$0F
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:58EA BattleGfxListLore
; WHAT IT DOES: Menu step $19, and the command Lore: writes the rows of the list of lores,
; one a frame, and has its window opened.
; HOW: As the spell list, with the member's top line at $891F. The cost of the lore under
; the cursor goes to $6178 first. Then job $11 and the list's steps.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C158EA, $C158D1)
BattleGfxListLore:
    lda.b #$19
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxPlaceOfLore
    lda.w lore_entries+3,x
    sta.w cost_shown
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w lore_list_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawLoreRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$11
    sta.w menu_jobs
    lda.b #$07
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:5924 BattleGfxListRage
; WHAT IT DOES: Menu step $1C, and the command Rage: writes the rows of the list of rages,
; one a frame, and has its window opened.
; HOW: As the item list, with the member's top line at $892B, then job $13 and the list's
; steps.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C15924, $C1590B)
BattleGfxListRage:
    lda.b #$1C
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    ldx.w menu_member
    lda.w rage_list_top,x
    sta.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawRageRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$13
    sta.w menu_jobs
    lda.b #$09
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:5955 BattleGfxListDance
; WHAT IT DOES: Menu step $1F, and the command Dance: writes the four rows of dances, one
; a frame, and has the window opened.
; HOW: The list does not scroll, so it starts at line 0. Then job $15 and the list's
; steps.
; WAITS: no; it is run again every frame.
; Entry: the high byte of A, always 0.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C15955, $C1593C)
BattleGfxListDance:
    lda.b #$1F
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    stz.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawDanceRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$15
    sta.w menu_jobs
    lda.b #$0A
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:5980 BattleGfxListMagitek
; WHAT IT DOES: Menu step $28, and the command of a member in Magitek armor: writes the
; four rows of its attacks, one a frame, and has the window opened.
; HOW: The list does not scroll, so it starts at line 0. Then job $1B and the list's
; steps.
; WAITS: no; it is run again every frame.
; Entry: nothing.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C15980, $C15967)
BattleGfxListMagitek:
    lda.b #$28
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    stz.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    lda.w list_next_row
    jsr.w BattleGfxDrawMagitekRow
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$1B
    sta.w menu_jobs
    lda.b #$0D
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:59AB BattleGfxListSlots
; WHAT IT DOES: Menu step 6, and the command Slot: sends four empty rows, one a frame, and
; has the slot machine's window opened over them.
; HOW: Clears 16 bytes of colours at $7E50 each time, empties the row once and sends it
; four times. Then job 4 and the steps of the slot machine.
; WAITS: no; it is run again every frame.
; Entry: nothing.
; Exit: carry set once the window is asked for; the last value in A.
    %at($C159AB, $C15992)
BattleGfxListSlots:
    jsr.w BattleGfxBlackGreys
    lda.b #$06
    sta.w menu_steps
    lda.w list_rows_count
    bmi .L1
    jsr.w BattleGfxClearListRow
    stz.w list_next_row
    lda.b #$80
    sta.w list_rows_count
.L1:
    jsr.w BattleGfxListRowDone
    bcc .L2
    lda.b #$04
    sta.w menu_jobs
    lda.b #$01
    jmp.w BattleGfxMenuSetSteps
.L2:
    rts

; @routine C1:5A14 BattleGfxClearListRow
; WHAT IT DOES: Empties the row of a list that is written next.
; HOW: Puts the empty tile $01FF into all 64 tiles at $5E4D, two lines of 32.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15A14, $C159FB)
BattleGfxClearListRow:
    rep #$20
    ldx.b zero_word
    lda.w #$01FF
.L1:
    sta.w list_row_tiles,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:5D96 BattleGfxSendListRow
; WHAT IT DOES: Sends the finished row of a list to video memory during the vertical
; blank, if one is waiting, and then this frame's share of the party window.
; HOW: 128 bytes from $5E4D to the place at $7BAA. While $6285 has its top bit set, which
; is the picture shaking sideways, the party window is left out.
; WAITS: no.
; Entry: the high byte of A, handed back when the party window is left out.
; Exit: the last value.
    %at($C15D96, $C15D7D)
BattleGfxSendListRow:
    lda.w list_row_send
    beq .L1
    ldx.w #$0080
    stx.b battle_nmi_scratch_6
    ldy.w list_row_vram
    ldx.w #$5E4D
    lda.b #$7E
    jsr.w BattleGfxSendToVideo
    stz.w list_row_send
.L1:
    lda.w screen_shake
    bmi .L2
    jsl BattleGfxSendPartyWindow
.L2:
    rts

; The jump table of BattleGfxListThrow.
    %at($C157D7, $C157BE)
BattleGfxListThrowStepTable:
    dw lo16(BattleGfxPickThrown)
    dw lo16(BattleGfxPickItemsSecond)
    dw lo16(BattleGfxPickItemsThird)
    dw lo16(BattleGfxPickItemsLast)
    dw lo16(BattleGfxListThrowRows)

; The jump table of BattleGfxListTools.
    %at($C157E1, $C157C8)
BattleGfxListToolsStepTable:
    dw lo16(BattleGfxPickTools)
    dw lo16(BattleGfxPickItemsSecond)
    dw lo16(BattleGfxPickItemsThird)
    dw lo16(BattleGfxPickItemsLast)
    dw lo16(BattleGfxListToolsRows)
