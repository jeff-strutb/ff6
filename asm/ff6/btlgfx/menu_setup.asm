; Taking a command menu up and putting things straight around it; what is drawn once a battle.

; @routine C1:43B6 BattleGfxRestoreSmallFont
; WHAT IT DOES: Clears the dialogue off the screen and brings the menu's small letters back.
; HOW: Clears the text's five map rows and queues $1000 bytes of font from C4:7FC0 for
; video memory at $5800, which the dialogue's drawn letters had taken.
; WAITS: while another transfer has the queue.
; Entry: nothing. Exit: A as the transfer left it.
    %at($C143B6, $C14391)
BattleGfxRestoreSmallFont:
    jsr.w BattleGfxEmptyDialogueMap
    ldx.w #$1000
    stx.b display_scratch_1
    ldx.w #$7FC0
    ldy.w #$5800
    lda.b #$C4
    jmp.w BattleGfxSendInPieces

; @routine C1:43C9 BattleGfxCloseDialogue
; WHAT IT DOES: Closes the dialogue window of a battle, if one is open.
; HOW: Restores the small letters, puts menu states 2 and $3C, which closes the window, in
; line, and clears the flag at $64D5.
; WAITS: as the transfer of the letters does.
; Entry: nothing. Exit: nothing.
    %at($C143C9, $C143A4)
BattleGfxCloseDialogue:
    lda.w dialogue_open
    beq .L1
    jsr.w BattleGfxRestoreSmallFont
    lda.b #$3C
    sta.w menu_steps+1
    lda.b #$02
    sta.w menu_steps
    stz.w dialogue_open
.L1:
    rts

; @routine C1:4442 BattleGfxTakeItemChanges
; WHAT IT DOES: Puts the items that wait in the ring at $602D into the battle inventory.
; HOW: Entry by entry until an empty one. An item the inventory has adds to its count, 99
; at the most; a new one takes the first free place, all five bytes. With no free place
; the rest goes on waiting. The original calls itself by a jump for the next entry.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: $FF, or what the search
; for a free place left.
    %at($C14442, $C1441D)
BattleGfxTakeItemChanges:
    lda.w item_queue_taken
    and.b #$0F
    sta.b display_scratch_1
    asl a
    asl a
    clc
    adc.b display_scratch_1
    tay
    sty.b display_scratch_2
    lda.w item_change_queue,y
    cmp.b #$FF
    beq .L6
    ldx.w #$0000
.L1:
    cmp.w battle_inventory,x
    beq .L3
    inx
    inx
    inx
    inx
    inx
    cpx.w #$0500
    bne .L1
    jsr.w BattleGfxFindEmptyItemPlace
    bcs .L6
    lda.b #$05
    sta.b display_scratch_1
.L2:
    lda.w item_change_queue,y
    sta.w battle_inventory,x
    iny
    inx
    dec.b display_scratch_1
    bne .L2
    bra .L5
.L3:
    lda.w item_change_queue+3,y
    clc
    adc.w battle_inventory+3,x
    cmp.b #$64
    bcc .L4
    lda.b #$63
.L4:
    sta.w battle_inventory+3,x
.L5:
    ldy.b display_scratch_2
    lda.b #$FF
    sta.w item_change_queue,y
    inc.w item_queue_taken
    jmp.w BattleGfxTakeItemChanges
.L6:
    rts

; @routine C1:449F BattleGfxOpenCommandMenu
; WHAT IT DOES: Opens the command menu of the member at $62CA.
; HOW: Holds the party window still, takes waiting items into the inventory, draws the
; party's side of the window and asks for its transfer; menu states 1 and 4 go in line,
; which wait and then open the command window.
; WAITS: for a window still on its way to video memory.
; Entry: the high byte of A is passed on. Exit: 1.
    %at($C1449F, $C1447A)
BattleGfxOpenCommandMenu:
    lda.b #$01
    sta.w party_window_held
    jsr.w BattleGfxTakeItemChanges
    jsr.w BattleGfxLayoutPartyMap
    lda.b #$04
    sta.w menu_steps+1
    lda.b #$01
    sta.w menu_steps
    inc.w window_send_asked
    inc.w menu_open
    rts

; @routine C1:4903 BattleGfxDrawSlotReel
; WHAT IT DOES: Writes the pictures of one of the three Slot reels into the menu's map.
; HOW: 16 places from the top down. The reel's list at C2:A800 names a picture for each,
; the table at C1:4958 that picture's first tile; a picture is 4 tiles wide and 2 high,
; its second row 16 tiles on.
; WAITS: no; the display must be off.
; Entry: X the reel's offset in the list, Y the video memory address of the reel's corner.
; Exit: nothing.
    %at($C14903, $C148BE)
BattleGfxDrawSlotReel:
    sty.b display_scratch_1
    rep #$20
    lda.w #$0010
    sta.b display_scratch_5
.L1:
    lda.l slot_reels,x
    asl a
    phx
    tax
    lda.l slot_picture_tiles,x
    sta.b display_scratch_4
    plx
    lda.w #$0002
    sta.b display_scratch_3
.L2:
    lda.b display_scratch_1
    sta.l VMADDL
    lda.b display_scratch_4
    sta.l VMDATAL
    inc a
    sta.l VMDATAL
    inc a
    sta.l VMDATAL
    inc a
    sta.l VMDATAL
    lda.b display_scratch_1
    clc
    adc.w #$0020
    sta.b display_scratch_1
    lda.b display_scratch_4
    clc
    adc.w #$0010
    sta.b display_scratch_4
    dec.b display_scratch_3
    bne .L2
    inx
    inx
    dec.b display_scratch_5
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:4968 BattleGfxDrawSlotAndLabels
; WHAT IT DOES: Draws, at the start of a battle, what never changes: the three Slot reels,
; the labels beside the magic list and the headings of the two hands.
; HOW: The reels go straight to video memory. The labels, rows of seven tiles with their
; attributes at C1:4A34, three in the US version and two in the Japanese, are put into a
; cleared window, sent to $6AA0 and kept at $5D15 for later. Text 6 is drawn and sent to
; $7E00.
; WAITS: no; the display must be off.
; Entry: nothing. Exit: nothing.
    %at($C14968, $C14923)
BattleGfxDrawSlotAndLabels:
    ldy.w #$6C09
    ldx.w #$0000
    jsr.w BattleGfxDrawSlotReel
    ldy.w #$6C0E
    ldx.w #$0020
    jsr.w BattleGfxDrawSlotReel
    ldy.w #$6C13
    ldx.w #$0040
    jsr.w BattleGfxDrawSlotReel
    ldy.w #$00EE
    jsr.w BattleGfxFillPartyMap
    tdc
    tax
    tay
.L1:
    lda.l label_tiles,x
    sta.w party_window_map+46,y
    lda.l label_attributes,x
    sta.w party_window_map+47,y
    lda.l label_tiles+7,x
    sta.w party_window_map+174,y
    lda.l label_attributes+7,x
    sta.w party_window_map+175,y
if !JP == 0
    lda.l label_tiles+14,x
    sta.w party_window_map+302,y
    lda.l label_attributes+14,x
    sta.w party_window_map+303,y
endif
    iny
    iny
    inx
    cpx.w #$0007
    bne .L1
    ldx.w #ver($0180,$0100)
    stx.b battle_nmi_scratch_6
    ldx.w #$5855
    ldy.w #$6AA0
    lda.b #$7E
    jsr.w BattleGfxSendToVideo
    tdc
    tay
.L2:
    lda.w party_window_map+46,y
    sta.w name_line_tiles,y
if !JP == 0
    lda.w party_window_map+174,y
else
    lda.w party_window_map,y
endif
if !JP == 0
    sta.w number_line_tiles,y
else
    sta.w name_line_tiles+14,y
endif
    iny
    cpy.w #$000E
    bne .L2
    jsr.w BattleGfxClearListRow
    lda.b #$06
    jsr.w BattleGfxLoadText
    jsr.w BattleGfxDrawWindowText
    ldx.w #$0080
    stx.b battle_nmi_scratch_6
    ldx.w #$5E4D
    lda.b #$7E
    ldy.w #$7E00
    jsr.w BattleGfxSendToVideo
    rts
