; The battle's command menu: moving through a member's commands, choosing one, and the two side
; windows with Row and Defend.

; @routine C1:7A4B BattleGfxCommandBarred
; WHAT IT DOES: Tells whether the command under a member's cursor cannot be chosen.
; HOW: Bit 7 of the command's flags, at three bytes a command from the member's list on.
; WAITS: no.
; Entry: the high byte of A goes into the index; X the member, Y where the member's list
; begins, the carry goes into the multiplication's scratch. Exit: true when barred.
    %at($C17A4B, $C179E7)
BattleGfxCommandBarred:
    phx
    lda.w command_cursor,x
    and.b #$03
    sta.w command_cursor,x
    sta.b battle_nmi_scratch_1
    lda.b #$03
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    tya
    clc
    adc.b battle_nmi_scratch_3
    tax
    lda.w member_commands+1,x
    bmi .L1
    plx
    clc
    rts
.L1:
    plx
    sec
    rts

; @routine C1:7A6D BattleGfxControlCommandBarred
; WHAT IT DOES: The same for the commands of an enemy that the member controls.
; HOW: As C1:7A4B, with the list at $205E.
; WAITS: no.
; Entry: as C1:7A4B. Exit: true when barred.
    %at($C17A6D, $C17A09)
BattleGfxControlCommandBarred:
    phx
    lda.w command_cursor,x
    and.b #$03
    sta.w command_cursor,x
    sta.b battle_nmi_scratch_1
    lda.b #$03
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    tya
    clc
    adc.b battle_nmi_scratch_3
    tax
    lda.w control_commands+1,x
    bmi .L1
    plx
    clc
    rts
.L1:
    plx
    sec
    rts

; @routine C1:7A8F BattleGfxCommandMenu
; WHAT IT DOES: One frame of the command menu: moves the hand, chooses a command, opens the
; Row and Defend windows, or hands the turn to another member.
; HOW: X and Y close the menu with $7BCC at 1 or 2, which says how the next member is picked.
; There are three layouts: the enemy under control ($62CC), the window ($2F2E is 0) where up
; and down step over barred commands and left and right open Row and Defend, and the cross
; ($2F2E is 1) where each direction is one command and L and R open those windows. $0094
; and $0096 ask for the cursor's and the choice's sound.
; With every command barred the steps would never end.
; WAITS: no.
; Entry: the high byte of A goes into indexes; the carry is handed back if the menu closes.
; Exit: A the last value stored, the carry of the last step.
    %at($C17A8F, $C17A2B)
BattleGfxCommandMenu:
    stz.w battle_menu_open
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$0F
    sta.w menu_steps
    rts
.L1:
    stz.w two_targets_wanted
    stz.w first_target_taken
    lda.b battle_pad_repeating
    cmp.b #$40
    bne .L2
    inc.b sound_hand_moves_asked
    inc.w menu_close_asked
    lda.b #$01
    sta.w menu_left_how
    rts
.L2:
    lda.b battle_pad_repeating+1
    cmp.b #$40
    bne .L3
    inc.b sound_hand_moves_asked
    inc.w menu_close_asked
    lda.b #$02
    sta.w menu_left_how
    rts
.L3:
    lda.w menu_member
    tax
    lda.w menu_kind,x
    bne .L5
    lda.w command_menu_short
    beq .L4
    jmp.w .L6
.L4:
    jmp.w .L20
.L5:
    jmp.w .L27
.L6:
    ldx.w menu_member
    lda.l member_commands_at,x
    tay
    jsr.w BattleGfxCommandBarred
    bcc .L8
.L7:
    inc.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcs .L7
.L8:
    lda.b battle_pad_repeating+1
    and.b #$08
    beq .L10
    lda.w command_cursor,x
    sta.b battle_nmi_scratch_6
    tdc
    sta.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcc .L9
    lda.b battle_nmi_scratch_6
    sta.w command_cursor,x
    bra .L10
.L9:
    lda.w command_cursor,x
    cmp.b battle_nmi_scratch_6
    beq .L10
    inc.b sound_hand_moves_asked
.L10:
    lda.b battle_pad_repeating+1
    and.b #$04
    beq .L12
    lda.w command_cursor,x
    sta.b battle_nmi_scratch_6
    lda.b #$03
    sta.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcc .L11
    lda.b battle_nmi_scratch_6
    sta.w command_cursor,x
    bra .L12
.L11:
    lda.w command_cursor,x
    cmp.b battle_nmi_scratch_6
    beq .L12
    inc.b sound_hand_moves_asked
.L12:
    lda.b battle_pad_repeating+1
    and.b #$02
    beq .L14
    lda.w command_cursor,x
    sta.b battle_nmi_scratch_6
    lda.b #$01
    sta.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcc .L13
    lda.b battle_nmi_scratch_6
    sta.w command_cursor,x
    bra .L14
.L13:
    lda.w command_cursor,x
    cmp.b battle_nmi_scratch_6
    beq .L14
    inc.b sound_hand_moves_asked
.L14:
    lda.b battle_pad_repeating+1
    and.b #$01
    beq .L16
    lda.w command_cursor,x
    sta.b battle_nmi_scratch_6
    lda.b #$02
    sta.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcc .L15
    lda.b battle_nmi_scratch_6
    sta.w command_cursor,x
    bra .L16
.L15:
    lda.w command_cursor,x
    cmp.b battle_nmi_scratch_6
    beq .L16
    inc.b sound_hand_moves_asked
.L16:
    lda.b battle_pad_repeating
    and.b #$30
    cmp.b #$20
    bne .L17
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxEmptyCommandRecord
    jmp.w BattleGfxStepOpenRow
.L17:
    cmp.b #$10
    bne .L18
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxEmptyCommandRecord
    jmp.w BattleGfxStepOpenDefend
.L18:
    lda.b battle_pad_repeating
    bpl .L19
    inc.b sound_chosen_asked
    inc.w battle_menu_open
    jmp.w BattleGfxChooseCommand
.L19:
    ldx.w menu_member
    lda.w command_cursor,x
    asl a
    tax
    lda.l cross_hand_places,x
    sta.w menu_hand_x
    lda.l cross_hand_places+1,x
    sta.w menu_hand_y
    lda.b #$01
    sta.w hand_cursors
    rts
.L20:
    ldx.w menu_member
    lda.l member_commands_at,x
    tay
    jsr.w BattleGfxCommandBarred
    bcs .L22
    lda.b battle_pad_repeating+1
    and.b #$0C
    beq .L23
    inc.b sound_hand_moves_asked
    lda.b battle_pad_repeating+1
    and.b #$08
    beq .L22
.L21:
    dec.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcs .L21
    bra .L23
.L22:
    inc.w command_cursor,x
    jsr.w BattleGfxCommandBarred
    bcs .L22
.L23:
    lda.b battle_pad_repeating
    bpl .L24
    inc.b sound_chosen_asked
    inc.w battle_menu_open
    jmp.w BattleGfxChooseCommand
.L24:
    lda.b battle_pad_repeating+1
    and.b #$0F
    cmp.b #$02
    bne .L25
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxEmptyCommandRecord
    jmp.w BattleGfxStepOpenRow
.L25:
    cmp.b #$01
    bne .L26
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxEmptyCommandRecord
    jmp.w BattleGfxStepOpenDefend
.L26:
    ldx.w menu_member
    lda.w command_cursor,x
    asl a
    tax
    lda.l command_hand_places,x
    sta.w menu_hand_x
    lda.l command_hand_places+1,x
    sta.w menu_hand_y
    lda.b #$01
    sta.w hand_cursors
    rts
.L27:
    ldx.w menu_member
    lda.l member_commands_at,x
    tay
    jsr.w BattleGfxControlCommandBarred
    bcs .L29
    lda.b battle_pad_repeating+1
    and.b #$0C
    beq .L30
    inc.b sound_hand_moves_asked
    lda.b battle_pad_repeating+1
    and.b #$08
    beq .L29
.L28:
    dec.w command_cursor,x
    jsr.w BattleGfxControlCommandBarred
    bcs .L28
    bra .L30
.L29:
    inc.w command_cursor,x
    jsr.w BattleGfxControlCommandBarred
    bcs .L29
.L30:
    lda.b battle_pad_repeating
    bpl .L31
    inc.b sound_chosen_asked
    jsr.w BattleGfxPlaceOfCommand
    jsr.w BattleGfxEmptyCommandRecord
    lda.w control_commands+2,x
    sta.w targeting_flags
    lda.b #$0E
    sta.w command_records+1,y
    lda.w control_commands,x
    sta.w chosen_action
    jmp.w BattleGfxOpenTargets
.L31:
    ldx.w menu_member
    lda.w command_cursor,x
    asl a
    tax
    lda.l control_hand_places,x
    sta.w menu_hand_x
    lda.l control_hand_places+1,x
    sta.w menu_hand_y
    lda.b #$01
    sta.w hand_cursors
    rts

; @routine C1:7CA6 BattleGfxEmptyCommandRecord
; WHAT IT DOES: Empties the record of the command queue that the menu fills next.
; HOW: Eight bytes a record at $2BAE: the member, then two sets of command, what it is done
; with, and two bytes of targets. Commands and what goes with them become $FF, targets 0. The
; member's byte is left alone.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A 0, Y the record, the carry of C1:6D53.
    %at($C17CA6, $C17C42)
BattleGfxEmptyCommandRecord:
    jsr.w BattleGfxCommandRecord
    lda.b #$FF
    sta.w chosen_action
    sta.w command_records+1,y
    sta.w command_records+2,y
    sta.w command_records+5,y
    tdc
    sta.w command_records+3,y
    sta.w command_records+4,y
    sta.w command_records+6,y
    sta.w command_records+7,y
    rts

; @routine C1:7CC5 BattleGfxChooseCommand
; WHAT IT DOES: The player has chosen a command: opens what it needs, a list, a target or an
; input of its own.
; HOW: Empties the record, notes the command and its targeting, and goes to one of thirty
; routines by the command's number.
; WAITS: no.
; Entry: the high byte of A and the carry are passed on. Exit: what the routine hands back.
    %at($C17CC5, $C17C61)
BattleGfxChooseCommand:
    jsr.w BattleGfxPlaceOfCommand
    jsr.w BattleGfxEmptyCommandRecord
    lda.w member_commands+2,x
    sta.w targeting_flags
    lda.w member_commands,x
    sta.w command_records+1,y
    and.b #$7F
    asl a
    tax
    jmp.w (BattleGfxChooseCommandTable,x)

; @routine C1:7CDE BattleGfxOpenTwoSpells
; WHAT IT DOES: The command for two spells in a turn was chosen: opens the spell list for it.
; HOW: Raises $7AE8, by which the list knows, and goes on as for one spell.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: as C1:579D.
    %at($C17CDE, $C17C7A)
BattleGfxOpenTwoSpells:
    lda.b #$01
    sta.w two_targets_wanted
    jmp.w BattleGfxListSpells

; @routine C1:7E02 BattleGfxDefendWindow
; WHAT IT DOES: One frame of the Defend window, at the right of the commands.
; HOW: A files the command. The window closes by B or left, or in the cross layout as soon as
; R alone is no longer held.
; WAITS: no.
; Entry: the high byte of A goes into an index; the carry is handed back if the menu closes.
; Exit: A the last value stored.
    %at($C17E02, $C17D9E)
BattleGfxDefendWindow:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$26
    sta.w menu_steps
    rts
.L1:
    lda.b battle_pad_repeating
    bpl .L2
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxCommandRecord
    lda.b #$15
    sta.w command_records+1,y
    lda.w menu_member
    sta.w command_records,y
    inc.w command_records_filled
    inc.w menu_close_asked
    rts
.L2:
    lda.w command_menu_short
    beq .L3
    lda.b battle_pad_held
    and.b #$30
    cmp.b #$10
    bne .L4
    bra .L6
.L3:
    lda.b battle_pad_new+1
    bpl .L5
.L4:
    inc.b sound_hand_moves_asked
    jmp.w BattleGfxStepCloseDefend
.L5:
    cmp.b #$02
    beq .L4
.L6:
    ldx.w menu_member
    lda.w command_cursor,x
    asl a
    tax
    lda.w command_menu_short
    beq .L7
    lda.b #$70
    sta.w menu_hand_x
    lda.b #$A0
    sta.w menu_hand_y
    bra .L8
.L7:
    lda.b #$38
    sta.w menu_hand_x
    lda.l command_hand_places+1,x
    sta.w menu_hand_y
.L8:
    inc.w hand_cursors
    rts

; @routine C1:7E70 BattleGfxRowWindow
; WHAT IT DOES: One frame of the Row window, at the left of the commands.
; HOW: As the Defend window, with right to go back and L to hold it.
; WAITS: no.
; Entry: as C1:7E02. Exit: as C1:7E02.
    %at($C17E70, $C17E0C)
BattleGfxRowWindow:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L1
    lda.b #$23
    sta.w menu_steps
    rts
.L1:
    lda.b battle_pad_repeating
    bpl .L2
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxCommandRecord
    lda.b #$14
    sta.w command_records+1,y
    lda.w menu_member
    sta.w command_records,y
    inc.w command_records_filled
    inc.w menu_close_asked
    rts
.L2:
    lda.w command_menu_short
    beq .L3
    lda.b battle_pad_held
    and.b #$30
    cmp.b #$20
    bne .L4
    bra .L6
.L3:
    lda.b battle_pad_new+1
    bpl .L5
.L4:
    inc.b sound_hand_moves_asked
    jmp.w BattleGfxStepCloseRow
.L5:
    cmp.b #$01
    beq .L4
.L6:
    ldx.w menu_member
    lda.w command_cursor,x
    asl a
    tax
    lda.w command_menu_short
    beq .L7
    lda.b #$10
    sta.w menu_hand_x
    lda.b #$A0
    sta.w menu_hand_y
    bra .L8
.L7:
    lda.b #$08
    sta.w menu_hand_x
    lda.l command_hand_places+1,x
    sta.w menu_hand_y
.L8:
    inc.w hand_cursors
    rts

; @routine C1:84A8 BattleGfxPlaceOfCommand
; WHAT IT DOES: Finds the chosen command in the member's list.
; HOW: The cursor times three, added to where the member's list begins.
; WAITS: no.
; Entry: the high byte of A goes into the place, the carry into the multiplication's scratch.
; Exit: the place, counted from $202E (or $205E for an enemy under control).
    %at($C184A8, $C18454)
BattleGfxPlaceOfCommand:
    ldx.w menu_member
    lda.w command_cursor,x
    sta.b battle_nmi_scratch_1
    lda.b #$03
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyBytesByShifts
    ldx.w menu_member
    lda.l member_commands_at,x
    clc
    adc.b battle_nmi_scratch_3
    tax
    rts

; The jump table of BattleGfxChooseCommand.
    %at($C17CE6, $C17C82)
BattleGfxChooseCommandTable:
    dw lo16(BattleGfxOpenFightTargets)
    dw lo16(BattleGfxListItems)
    dw lo16(BattleGfxListSpells)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxStepOpenSwdTech)
    dw lo16(BattleGfxListThrow)
    dw lo16(BattleGfxListTools)
    dw lo16(BattleGfxOpenBlitzInput)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxListLore)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxListSlots)
    dw lo16(BattleGfxListRage)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxListDance)
    dw lo16(BattleGfxStepOpenRow)
    dw lo16(BattleGfxStepOpenDefend)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTwoSpells)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxOpenTargets)
    dw lo16(BattleGfxListMagitek)
