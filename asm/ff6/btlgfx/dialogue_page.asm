; The page the battle's dialogue is drawn on: making way for it, clearing it, laying it out.

; @routine C1:42E1 BattleGfxClearDialogue
; WHAT IT DOES: Empties the page the battle's speech is drawn on, tiles and map, and
; sets its colours.
; HOW: Clears the drawing block at $E33F and sends it four times, to $5800, $5A00, $5C00
; and $5E00 in video memory, then lays out the map.
; WAITS: for the vertical blanks the transfers take.
; Entry: nothing. Exit: what setting the colours hands back.
    %at($C142E1, $C142BC)
BattleGfxClearDialogue:
    jsr.w BattleGfxMessageClearPicture
    ldx.w #$5800
    stx.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    ldx.w #$5A00
    stx.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    ldx.w #$5C00
    stx.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    ldx.w #$5E00
    stx.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    jsr.w BattleGfxLayOutDialogueMap
    jsr.w BattleGfxMessageColours
    rts

; @routine C1:430F BattleGfxOpenDialogue
; WHAT IT DOES: Makes way for speech in the battle: closes the command menus and gets the
; page ready, if that has not been done yet.
; HOW: The menu queue at $4001 is emptied every frame until the open menu is gone, $7BCA.
; $64D5 remembers that the page is open. Otherwise the map's rows are emptied, command
; $3B is given to the display's queue at $7BC2, and once that has run the page is
; cleared.
; WAITS: for the menu to close, then for the display's queue and the window transfers.
; Entry: A, only handed on. Exit: what clearing the page hands back, or the flag $64D5 if
; the page was open.
    %at($C1430F, $C142EA)
BattleGfxOpenDialogue:
    ldx.w #$FFFF
    stx.w menu_queue_place
    stx.w menu_queue_place+2
    lda.w menu_open
    beq .L1
    jsr.w BattleGfxFrameStep
    bra BattleGfxOpenDialogue
.L1:
    lda.w dialogue_open
    bne .L4
    jsr.w BattleGfxEmptyDialogueMap
    inc.w dialogue_open
    lda.b #$3B
    sta.w menu_steps+1
    lda.b #$01
    sta.w menu_steps
.L2:
    lda.w menu_jobs
    ora.w menu_steps
    beq .L3
    jsr.w BattleGfxFrameStep
    bra .L2
.L3:
    jsr.w BattleGfxClearDialogue
.L4:
    rts

; @routine C1:4348 BattleGfxEmptyDialogueMap
; WHAT IT DOES: Fills the ten rows of the map the page of speech lies on with the empty
; tile.
; HOW: Two rows of the empty tile, sent five times from $7C00 in video memory on.
; WAITS: for the vertical blanks the transfers take.
; Entry: nothing. Exit: what the last transfer hands back.
    %at($C14348, $C14323)
BattleGfxEmptyDialogueMap:
    jsr.w BattleGfxClearMessageMap
    ldy.w #$7C00
    jsr.w BattleGfxSendDialogueRows
    ldy.w #$7C40
    jsr.w BattleGfxSendDialogueRows
    ldy.w #$7C80
    jsr.w BattleGfxSendDialogueRows
    ldy.w #$7CC0
    jsr.w BattleGfxSendDialogueRows
    ldy.w #$7D00
    jsr.w BattleGfxSendDialogueRows
    rts

; @routine C1:436A BattleGfxLayOutDialogueMap
; WHAT IT DOES: Lays the map for the page of speech: four lines, each two rows high, whose
; tiles are then drawn on.
; HOW: The lines' tiles start at $100, $140, $180 and $1C0, in palette 4 and with the
; priority bit set.
; WAITS: for the vertical blanks the transfers take.
; Entry: nothing. Exit: what the last transfer hands back.
    %at($C1436A, $C14345)
BattleGfxLayOutDialogueMap:
    jsr.w BattleGfxClearMessageMap
    ldx.w #$3100
    ldy.w #$7C00
    jsr.w BattleGfxLayOutDialogueLine
    ldx.w #$3140
    ldy.w #$7C40
    jsr.w BattleGfxLayOutDialogueLine
    ldx.w #$3180
    ldy.w #$7C80
    jsr.w BattleGfxLayOutDialogueLine
    ldx.w #$31C0
    ldy.w #$7CC0
    jsr.w BattleGfxLayOutDialogueLine
    rts

; @routine C1:4392 BattleGfxLayOutDialogueLine
; WHAT IT DOES: Lays the map for one line of speech and sends it: 26 columns, two tiles
; high.
; HOW: The tiles are numbered down each column first, beginning in the fourth column.
; WAITS: for the vertical blank the transfer takes.
; Entry: X the first tile's map entry, Y the line's place in video memory.
; Exit: what the transfer hands back.
    %at($C14392, $C1436D)
BattleGfxLayOutDialogueLine:
    rep #$20
    txa
    ldx.b zero_word
.L1:
    sta.w message_map+6,x
    inc a
    sta.w message_map+70,x
    inc a
    inx
    inx
    cpx.w #$0034
    bne .L1
    tdc
    sep #$20

; @routine C1:43A9 BattleGfxSendDialogueRows
; WHAT IT DOES: Sends the two rows of map entries at $E73F to video memory.
; HOW: 128 bytes through the queued transfer.
; WAITS: for the vertical blank the transfer takes.
; Entry: Y the place in video memory; the high byte of A is only handed on.
; Exit: what the transfer hands back.
    %at($C143A9, $C14384)
BattleGfxSendDialogueRows:
    ldx.w #$0080
    stx.b display_scratch_1
    ldx.w #ver($E73F,$E70F)
    lda.b #$7E
    jmp.w BattleGfxSendInPieces
