; The text of a battle: the message line at the top, and the pages of dialogue.

; @routine C1:9626 BattleGfxShadeMessageWindow
; WHAT IT DOES: Makes the background behind the message line darker from line to line, and
; the battlers go behind the window.
; HOW: 32 lines of the colour arithmetic table subtract a fixed colour from layer 1, a
; shade more at every second line. The figures' priority goes down with it.
; WAITS: no.
; Entry: nothing. Exit: as the change of priority leaves it.
    %at($C19626, $C195DC)
BattleGfxShadeMessageWindow:
    tdc
    tax
    lda.b #$E0
    sta.b display_scratch_1
    stz.b display_scratch_6
.L1:
    lda.b #$02
    sta.w fixed_colour_lines+30,x
    lda.b #$81
    sta.w fixed_colour_lines+31,x
    lda.b display_scratch_1
    sta.w fixed_colour_lines+32,x
    inc.b display_scratch_6
    lda.b display_scratch_6
    cmp.b #$02
    bne .L2
    stz.b display_scratch_6
    lda.b display_scratch_1
    cmp.b #$FF
    beq .L2
    inc.b display_scratch_1
.L2:
    inx
    inx
    inx
    inx
    cpx.w #$0080
    bne .L1
    jsr.w BattleGfxBattlersBehindWindow
    rts

; @routine C1:965C BattleGfxUnshadeMessageWindow
; WHAT IT DOES: Takes the shade of the message window away and brings the battlers before
; the background again.
; HOW: The fixed colour of the first 40 lines of the colour arithmetic table becomes black.
; WAITS: no.
; Entry: nothing. Exit: as the change of priority leaves it.
    %at($C1965C, $C19612)
BattleGfxUnshadeMessageWindow:
    tdc
    tax
    lda.b #$E0
.L1:
    sta.w fixed_colour_lines,x
    inx
    inx
    inx
    inx
    cpx.w #$00A0
    bne .L1
    jsr.w BattleGfxFiguresOver
    rts

; @routine C1:9670 BattleGfxBattlersBehindWindow
; WHAT IT DOES: Gives all battlers the priority that puts them behind the message window.
; HOW: Priority 2 for the four members and the six enemies, whose bytes also have the
; tile number's high bit.
; WAITS: no.
; Entry: nothing. Exit: $21.
    %at($C19670, $C19626)
BattleGfxBattlersBehindWindow:
    lda.b #$20
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    tdc
    tax
    lda.b #$21
.L1:
    sta.w enemy_layer,x
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:9692 BattleGfxStartDialogue
; WHAT IT DOES: Sets the text up for pages of dialogue, from the first line on.
; HOW: Letters go to the four lines from $5800 on, one at a time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19692, $C19648)
BattleGfxStartDialogue:
    lda.b #$81
    sta.w message_kind
    ldx.w #$5800
    stx.w text_page_vram
    stz.w message_line_next
    stz.w message_lines_full
    stz.w text_at_once
    rts

; @routine C1:96A7 BattleGfxSceneOpenDialogue
; WHAT IT DOES: Scene command 17: opens the dialogue window.
; HOW: A jump.
; WAITS: for a command menu to close and the window to open.
; Entry: a's high byte goes on. Exit: as the opening leaves it.
    %at($C196A7, $C1965D)
BattleGfxSceneOpenDialogue:
    jmp.w BattleGfxOpenDialogue

; @routine C1:96AA BattleGfxSceneCloseDialogue
; WHAT IT DOES: Scene command 16: closes the dialogue window.
; HOW: Has its picture cleared, puts the closing down as the next step of the menus and
; notes that the window is gone.
; WAITS: for the clearing to be sent, and a frame.
; Entry: nothing. Exit: as the frame leaves it.
    %at($C196AA, $C19660)
BattleGfxSceneCloseDialogue:
    jsr.w BattleGfxRestoreSmallFont
    lda.b #$3C
    sta.w menu_steps+1
    lda.b #$02
    sta.w menu_steps
    jsr.w BattleGfxFrameStep
    stz.w dialogue_open
    rts

; @routine C1:96BE BattleGfxSceneDialogue
; WHAT IT DOES: Scene command 1: shows a text of the scene as dialogue, page by page.
; HOW: Clears the window and its scroll, shows the text whose number follows the command,
; and clears both again. The scroll of the window's 48 lines is then copied to the table
; the hardware reads.
; WAITS: for the frames that the text and the buttons it waits for take.
; Entry: nothing. Exit: as the last frame leaves it.
    %at($C196BE, $C19674)
BattleGfxSceneDialogue:
    jsr.w BattleGfxClearDialogue
    jsr.w BattleGfxResetMenuScroll
    jsr.w BattleGfxStartDialogue
    jsr.w BattleGfxFindSceneText
    jsr.w BattleGfxMessageRun
    jsr.w BattleGfxClearDialogue
    jsr.w BattleGfxResetMenuScroll
    sep #$10
    tdc
    tax
    rep #$20
    lda.w #$0100
    pha
    pld
.L1:
    lda.b list_slide_table,x
    sta.w list_slide_shown,x
    lda.b list_slide_table+4,x
    sta.w list_slide_shown+4,x
    lda.b list_slide_table+8,x
    sta.w list_slide_shown+8,x
    lda.b list_slide_table+12,x
    sta.w list_slide_shown+12,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$C0
    bne .L1
    lda.w #$0000
    pha
    pld
    sep #$20
    rep #$10
    jsr.w BattleGfxFrameStep
    rts

; @routine C1:9709 BattleGfxSceneMessage
; WHAT IT DOES: Scene command 0: shows a text of the scene on the message line.
; HOW: Opens the line, takes the text whose number follows the command, and shows it
; letter by letter.
; WAITS: for the text, the time it stays, and the window.
; Entry: a's high byte goes on. Exit: as the closing leaves it.
    %at($C19709, $C196BF)
BattleGfxSceneMessage:
    jsr.w BattleGfxOpenLongMessageLine
    jsr.w BattleGfxFindSceneText
    stz.w text_at_once
    jsr.w BattleGfxShowTextAndClose
    rts

; @routine C1:9716 BattleGfxCommandDialogue
; WHAT IT DOES: Display command 10: shows a battle message as dialogue.
; HOW: Opens the window, shows the message whose number is the command's second byte, and
; closes it.
; WAITS: for the window, the text and the buttons it waits for.
; Entry: a's high byte goes on. Exit: nothing.
    %at($C19716, $C196CC)
BattleGfxCommandDialogue:
    jsr.w BattleGfxOpenDialogue
    jsr.w BattleGfxStartDialogue
    jsr.w BattleGfxFindMessage
    jsr.w BattleGfxMessageRun
    jmp.w BattleGfxCloseDialogue

; @routine C1:9725 BattleGfxCommandEnemyAttackName
; WHAT IT DOES: Display command 17: shows the name of an enemy's own attack.
; HOW: The names have 10 letters, 8 in the Japanese version, and are filled up with $FF.
; The enemy's number is the word after the command. The name is copied to $57D5, ended
; with 0, drawn at once and moved to the middle. The line of text is shown only when all
; is ready, and stays for 32 frames.
; WAITS: for the window, and 32 frames.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C19725, $C196DB)
BattleGfxCommandEnemyAttackName:
    lda.b #$0C
    jsr.w BattleGfxOpenMessageLine
    jsr.w BattleGfxLayMessageMap
    lda.b #$7E
    sta.w window_text_map_place
    ldx.w #$57D5
    stx.w window_text_address
    lda.b #$CF
    sta.b display_scratch_2
    ldy.w #$0001
    rep #$20
    lda.b (display_command_pointer),y
    asl a
if !JP == 0
    sta.b display_scratch_1
endif
    asl a
    asl a
if !JP == 0
    clc
    adc.b display_scratch_1
endif
    clc
    adc.w #ver($D0D0,$D400)
    sta.b display_scratch_1
    tdc
    sep #$20
    tay
.L1:
    lda.b [display_scratch_1],y
    cmp.b #$FF
    beq .L2
    sta.w message_buffer,y
    iny
    cpy.w #ver($000A,$0008)
    bne .L1
.L2:
    tdc
    sta.w message_buffer,y
    lda.b #$01
    sta.w text_at_once
    lda.w battle_main_layers
    pha
    lda.b #$12
    sta.w battle_main_layers
    jsr.w BattleGfxMessageRun
    jsr.w BattleGfxCentreMessage
    jsr.w BattleGfxSendEnemyLayer
    pla
    sta.w battle_main_layers
    lda.b #$20
    jsr.w BattleGfxWaitFrames
    lda.b #$12
    sta.w battle_main_layers
    jsr.w BattleGfxCloseMessageLine
    jsr.w BattleGfxFrameStep
    lda.b #$17
    sta.w battle_main_layers
    tdc
    tax
    stx.w scroll_table_c
    rts

; @routine C1:97A4 BattleGfxCommandName
; WHAT IT DOES: Display command 1: shows the name of what is being done: an item, a spell,
; an attack.
; HOW: The command's second byte picks one of six text codes, which says what list the name
; is in; the third byte is the number there. The code, the number and an end make a text of
; three bytes. A code with bit 7 has its text built by a routine of its own instead. The
; text is drawn at once, moved to the middle, and stays as long as the message speed says.
; WAITS: for the window and the time the name stays.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C197A4, $C19755)
BattleGfxCommandName:
    ldy.w #$0001
    lda.b (display_command_pointer),y
    tax
    lda.l name_text_codes,x
    pha
    tax
    iny
    lda.b (display_command_pointer),y
    pha
    phx
    lda.b #$12
    sta.w battle_main_layers
    lda.b #$0C
    jsr.w BattleGfxOpenMessageLine
    jsr.w BattleGfxLayMessageMap
    lda.b #$7E
    sta.w window_text_map_place
    ldx.w #$57D5
    stx.w window_text_address
    plx
    txa
    sta.w message_buffer
    pla
    sta.w message_buffer+1
    stz.w message_buffer+2
    pla
    bpl .L1
    jsl BattleGfxTextSpecialName
.L1:
    lda.b #$01
    sta.w text_at_once
    jsr.w BattleGfxMessageRun
    jsr.w BattleGfxCentreMessage
    jsr.w BattleGfxSendEnemyLayer
    lda.b #$17
    sta.w battle_main_layers
    jsr.w BattleGfxHoldMessage
    lda.b #$12
    sta.w battle_main_layers
    jsr.w BattleGfxCloseMessageLine
    jsr.w BattleGfxFrameStep
    lda.b #$17
    sta.w battle_main_layers
    tdc
    tax
    stx.w scroll_table_c
    rts

; @routine C1:980C BattleGfxOpenLongMessageLine
; WHAT IT DOES: Opens the message line for a text of full length.
; HOW: Draws the window, sends the layer it is on, and lays the letters' tiles out.
; WAITS: for the frames that sending takes.
; Entry: a's high byte goes on. Exit: as the last step leaves it.
    %at($C1980C, $C197BD)
BattleGfxOpenLongMessageLine:
    lda.b #$0B
    jsr.w BattleGfxOpenMessageLine
    jsr.w BattleGfxSendEnemyLayer
    jmp.w BattleGfxMessageMapNumbered

; @routine C1:9817 BattleGfxFindSceneText
; WHAT IT DOES: Finds a text of a scene.
; HOW: The number is the byte after the scene command; a list of pointers at the head of
; the texts gives the place. The scene goes on after the number.
; WAITS: no.
; Entry: a's high byte, always 0, goes into the number; $008F the scene's place. Exit: 0.
    %at($C19817, $C197C8)
BattleGfxFindSceneText:
    lda.b #$D0
    sta.w window_text_map_place
    ldy.w #$0001
    lda.b [scene_script_pointer],y
    rep #$20
    asl a
    tax
    lda.l scene_text_pointers,x
    sta.w window_text_address
    inc.b scene_script_pointer
    tdc
    sep #$20
    rts

; @routine C1:9832 BattleGfxCommandEnemyText
; WHAT IT DOES: Display command 16: shows a text that an enemy's script asked for on the
; message line.
; HOW: The number is the word after the command; the text is shown letter by letter.
; WAITS: for the text, the time it stays, and the window.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C19832, $C197E3)
BattleGfxCommandEnemyText:
    jsr.w BattleGfxOpenLongMessageLine
    lda.b #$CF
    sta.w window_text_map_place
    ldy.w #$0001
    rep #$20
    lda.b (display_command_pointer),y
    asl a
    tax
    lda.l enemy_text_pointers,x
    sta.w window_text_address
    tdc
    sep #$20
    stz.w text_at_once
    bra BattleGfxShowTextAndClose

; @routine C1:9852 BattleGfxCommandMessage
; WHAT IT DOES: Display command 2: shows a battle message on the message line.
; HOW: The number is the command's second byte. The line is hidden while it is opened, and
; the text is drawn at once.
; WAITS: for the window and the time the text stays.
; Entry: a's high byte goes on; $0076 the command. Exit: nothing.
    %at($C19852, $C19803)
BattleGfxCommandMessage:
    lda.w battle_main_layers
    pha
    lda.b #$12
    sta.w battle_main_layers
    jsr.w BattleGfxOpenLongMessageLine
    jsr.w BattleGfxFindMessage
    lda.b #$01
    sta.w text_at_once
    pla
    sta.w battle_main_layers
    jsr.w BattleGfxMessageRun
    bra BattleGfxHoldAndCloseMessage

; @routine C1:9877 BattleGfxShowTextAndClose
; WHAT IT DOES: Shows the text that was found, leaves it for its time and closes the line.
; HOW: Two calls.
; WAITS: for the text, its time and the window.
; Entry: a's high byte goes on; $88D7 the text. Exit: as the closing leaves it.
    %at($C19877, $C19828)
BattleGfxShowTextAndClose:
    jsr.w BattleGfxMessageRun
    jsr.w BattleGfxHoldAndCloseMessage
    rts

; @routine C1:987E BattleGfxHoldAndCloseMessage
; WHAT IT DOES: Leaves the message for its time and closes the line.
; HOW: Two calls.
; WAITS: for the message's time and the window.
; Entry: a's high byte goes on. Exit: as the closing leaves it.
    %at($C1987E, $C1982F)
BattleGfxHoldAndCloseMessage:
    jsr.w BattleGfxHoldMessage
    jmp.w BattleGfxCloseMessageLine

; @routine C1:9884 BattleGfxCentreMessage
; WHAT IT DOES: Moves the message to the middle of its window.
; HOW: Half of what the text's width in dots leaves of 104, and 2 more, comes off the
; layer's scroll. For a text wider than 104 the difference goes below 0 and the half is
; wrong, but no name is that wide.
; WAITS: no.
; Entry: a's high byte, always 0, goes into the width; $007A the width. Exit: 0.
    %at($C19884, $C19835)
BattleGfxCentreMessage:
    lda.b message_pen
    rep #$20
    sta.b display_scratch_1
    lda.w #$0068
    sec
    sbc.b display_scratch_1
    lsr a
    clc
    adc.w #$0002
    sta.b display_scratch_1
    lda.w scroll_table_c
    sec
    sbc.b display_scratch_1
    sta.w scroll_table_c
    tdc
    sep #$20
    rts

; @routine C1:98A4 BattleGfxHoldMessage
; WHAT IT DOES: Leaves a message on the screen for the time set in the configuration.
; HOW: The message speed, 0 to 7, picks 32 to 144 frames from a table. Nothing is waited
; for if the text had a wait of its own.
; WAITS: 32 to 144 frames, or not at all.
; Entry: a's high byte goes on. Exit: 0, or $E9F5's value.
    %at($C198A4, $C19855)
BattleGfxHoldMessage:
    lda.w text_waited
    bne .L2
    lda.l bank0(config_battle)
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    tax
    lda.l message_frames,x
.L1:
    pha
    jsr.w BattleGfxFrameStep
    pla
    dec a
    bne .L1
.L2:
    rts

; @routine C1:98C1 BattleGfxOpenMessageLine
; WHAT IT DOES: Opens the message window at the top of the screen, empty.
; HOW: Notes that it is open, clears the layer it is drawn on, sends the window's tiles,
; keeps the colour of the text layer's third place, shades the background, clears the
; letters, and draws the window of the kind asked for.
; WAITS: for the frames that sending takes.
; Entry: a is the kind of window. Exit: as drawing the window leaves it.
    %at($C198C1, $C19872)
BattleGfxOpenMessageLine:
    pha
    inc.w message_opened
    stz.w draw_figures_way
    lda.b #$01
    sta.w message_kind
    ldy.w #$5000
    sty.w text_page_vram
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxQueueWindowTiles
    lda.w battle_layer1_2_tiles_reg
    sta.w message_kept_897D
    jsr.w BattleGfxShadeMessageWindow
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxMessageClearPicture
    ldy.w #$5000
    sty.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    pla
    jmp.w BattleGfxDrawFrameHighTiles

; @routine C1:98FB BattleGfxFindMessage
; WHAT IT DOES: Finds a battle message.
; HOW: The number is the command's second byte; a table of pointers gives the place.
; WAITS: no.
; Entry: a's high byte, always 0, goes into the number; $0076 the command. Exit: 0.
    %at($C198FB, $C198AC)
BattleGfxFindMessage:
    lda.b #$D1
    sta.w window_text_map_place
    ldy.w #$0001
    lda.b (display_command_pointer),y
    rep #$20
    asl a
    tax
    lda.l battle_message_pointers,x
    sta.w window_text_address
    tdc
    sep #$20
    rts

; @routine C1:9914 BattleGfxCloseMessageLine
; WHAT IT DOES: Closes the message window, if it is open.
; HOW: Hides the text layer, clears the text's map, the letters and the layer the window is
; on, takes the shade away, and puts back what was kept when it opened. $629E is not
; cleared here.
; WAITS: for the frames that sending takes.
; Entry: a's high byte goes on. Exit: the main screen's layers, or 0 if it was not open.
    %at($C19914, $C198C5)
BattleGfxCloseMessageLine:
    lda.w message_opened
    beq .L1
    lda.w battle_main_layers
    pha
    lda.b #$12
    sta.w battle_main_layers
    jsr.w BattleGfxClearMessageMap
    jsr.w BattleGfxMessageMapSend
    jsr.w BattleGfxMessageClearPicture
    ldy.w #$5000
    sty.w text_page_vram
    jsr.w BattleGfxMessageSendPicture
    jsr.w BattleGfxClearEnemyLayer
    jsr.w BattleGfxFrameStep
    jsr.w BattleGfxUnshadeMessageWindow
    lda.w message_kept_897D
    sta.w battle_layer1_2_tiles_reg
    pla
    sta.w battle_main_layers
.L1:
    rts

; @routine C1:9949 BattleGfxClearMessageMap
; WHAT IT DOES: Empties the two rows of the map that the message line's text is on.
; HOW: Fills 64 entries with the empty tile $1FF.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C19949, $C198FA)
BattleGfxClearMessageMap:
    rep #$20
    tdc
    tax
    lda.w #$01FF
.L1:
    sta.w message_map,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:995E BattleGfxLayMessageMap
; WHAT IT DOES: Lays the tiles of the letters out for a short message.
; HOW: 22 columns from the tenth on, each with two tiles, upper and lower, counted up from
; the first letter tile. Then the map is sent.
; WAITS: for the frame that sends it.
; Entry: nothing. Exit: 0, as sending leaves it.
    %at($C1995E, $C1990F)
BattleGfxLayMessageMap:
    jsr.w BattleGfxClearMessageMap
    rep #$20
    tdc
    tax
    lda.w #$3000
.L1:
    sta.w message_map+18,x
    inc a
    sta.w message_map+82,x
    inc a
    inx
    inx
    cpx.w #$002C
    bne .L1
    tdc
    sep #$20
    jmp.w BattleGfxMessageMapSend
