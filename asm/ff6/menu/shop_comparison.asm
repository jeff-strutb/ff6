; The shop: whether a thing would be better than what each character wears.

; @routine C3:BCAE ShopSignFor
; WHAT IT DOES: Tells which sign belongs beside a character for the chosen one of the goods.
; HOW: If he cannot wear it there is none; else the answer is taken from the table at $7E:AA8D.
; WAITS: for the part of a line outside the picture.
; Entry: the character's place in the line at $E0, the choice at $4B. Exit: A is the sign, 0 for
; none; Z set if it is 0.
    %at($C3BCAE, $C3CC09)
ShopSignFor:
    jsr.w ShopMayWearInLine
    bcc .L1
    tdc
    lda.b menu_hand_number
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sep #$20
    clc
    adc.b menu_scratch_byte_1
    tax
    lda.l menu_work_list,x
    rts
.L1:
    tdc
    rts

; @routine C3:BCC9 ShopMayWearInLine
; WHAT IT DOES: Tells whether a character in the line may wear the chosen one of the goods.
; HOW: Clears $11D8, so that no relic's effect counts, makes the character's bit, and looks for it in
; bytes 1 and 2 of the item's record.
; WAITS: for the part of a line outside the picture.
; Entry: the character's place in the line at $E0, the choice at $4B. Exit: true if he may.
    %at($C3BCC9, $C3CC24)
ShopMayWearInLine:
    phb
    lda.b #$00
    pha
    plb
    tdc
    sta.w relic_effects_equipment
    tdc
    lda.b menu_scratch_byte_1
    tax
    lda.l menu_second_list,x
    jsr.w MenuWearerBit
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    rep #$20
    lda.l item_data+1,x
    and.b menu_scratch_address_1
    sep #$20
    beq .L1
    plb
    sec
    rts
.L1:
    plb
    clc
    rts

; @routine C3:BCFD ShopCompareGoods
; WHAT IT DOES: Finds for each of the goods whether it would make each character stronger.
; HOW: Writes a table at $7E:AA8D, sixteen bytes for each of the goods, through the work RAM port: 1 he
; wears it, 2 it is better, 3 it is worse, 4 it is the same; for relics only 1 or 0, for all else
; 0. Strength is byte $14 of the item's record. A place that is empty makes anything better. The
; answers follow the line of characters at $7E:9E09, but here numbers from 14 on are
; counted as well.
; WAITS: for the parts of lines outside the picture.
; Entry: the goods at $7E:9D89. Exit: nothing.
    %at($C3BCFD, $C3CC58)
ShopCompareGoods:
    jsr.w ShopClearComparison
    ldy.w #$AA8D
    sty.b menu_scratch_word_2
    tdc
    tax
.L1:
    ldy.b menu_scratch_word_2
    sty.w WMADDL
    phx
    lda.l menu_list_entries,x
    sta.b menu_step_save_left
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    sta.b menu_screen_value_2
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    beq .L15
    cmp.b #$02
    beq .L5
    cmp.b #$03
    beq .L3
    cmp.b #$04
    beq .L4
    cmp.b #$05
    beq .L2
    jmp.w .L46
.L2:
    jmp.w .L48
.L3:
    jmp.w .L27
.L4:
    jmp.w .L38
.L5:
    tdc
    tax
.L6:
    phx
    rep #$20
    lda.w event_roster_first
    and.l character_bits,x
    beq .L12
    lda.l character_record_addresses,x
    tay
    sep #$20
    tdc
    lda.w menu_swap_wait,y
    cmp.b menu_step_save_left
    beq .L9
    cmp.b #$FF
    beq .L7
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    cmp.b menu_screen_value_2
    beq .L10
    bcs .L8
.L7:
    lda.b #$02
    bra .L11
.L8:
    lda.b #$03
    bra .L11
.L9:
    lda.b #$01
    bra .L11
.L10:
    lda.b #$04
.L11:
    sta.w WMDATA
.L12:
    plx
    inx
    inx
    cpx.w #$0020
    bne .L6
.L13:
    rep #$21
    lda.b menu_scratch_word_2
    adc.w #$0010
    sta.b menu_scratch_word_2
    sep #$20
    plx
    inx
    cpx.w #$0008
    bne .L14
    rts
.L14:
    jmp.w .L1
.L15:
    tdc
    tax
.L16:
    phx
    rep #$20
    lda.w event_roster_first
    and.l character_bits,x
    beq .L25
    lda.l character_record_addresses,x
    tay
    sep #$20
    lda.w menu_send_second_from+2,y
    cmp.b menu_step_save_left
    beq .L22
    lda.w menu_wait_frames,y
    cmp.b menu_step_save_left
    beq .L22
    tdc
    lda.w menu_send_second_from+2,y
    cmp.b #$FF
    beq .L17
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    beq .L18
.L17:
    tdc
    lda.w menu_wait_frames,y
    cmp.b #$FF
    beq .L20
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$01
    bne .L18
    tdc
    lda.w menu_wait_frames,y
    bra .L19
.L18:
    tdc
    lda.w menu_send_second_from+2,y
.L19:
    cmp.b #$FF
    beq .L20
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    cmp.b menu_screen_value_2
    beq .L23
    bcs .L21
.L20:
    lda.b #$02
    bra .L24
.L21:
    lda.b #$03
    bra .L24
.L22:
    lda.b #$01
    bra .L24
.L23:
    lda.b #$04
.L24:
    sta.w WMDATA
.L25:
    plx
    inx
    inx
    cpx.w #$0020
    bne .L26
    jmp.w .L13
.L26:
    jmp.w .L16
.L27:
    tdc
    tax
.L28:
    phx
    rep #$20
    lda.w event_roster_first
    and.l character_bits,x
    beq .L36
    lda.l character_record_addresses,x
    tay
    sep #$20
    lda.w menu_send_second_from+2,y
    cmp.b menu_step_save_left
    beq .L33
    lda.w menu_wait_frames,y
    cmp.b menu_step_save_left
    beq .L33
    tdc
    lda.w menu_wait_frames,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$03
    beq .L29
    tdc
    lda.w menu_send_second_from+2,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$03
    bne .L31
    tdc
    lda.w menu_send_second_from+2,y
    bra .L30
.L29:
    tdc
    lda.w menu_wait_frames,y
.L30:
    cmp.b #$FF
    beq .L31
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    cmp.b menu_screen_value_2
    beq .L34
    bcs .L32
.L31:
    lda.b #$02
    bra .L35
.L32:
    lda.b #$03
    bra .L35
.L33:
    lda.b #$01
    bra .L35
.L34:
    lda.b #$04
.L35:
    sta.w WMDATA
.L36:
    plx
    inx
    inx
    cpx.w #$0020
    bne .L37
    jmp.w .L13
.L37:
    jmp.w .L28
.L38:
    tdc
    tax
.L39:
    phx
    rep #$20
    lda.w event_roster_first
    and.l character_bits,x
    beq .L45
    lda.l character_record_addresses,x
    tay
    sep #$20
    tdc
    lda.w menu_wait_frames+1,y
    cmp.b menu_step_save_left
    beq .L42
    cmp.b #$FF
    beq .L40
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+20,x
    cmp.b menu_screen_value_2
    beq .L43
    bcs .L41
.L40:
    lda.b #$02
    bra .L44
.L41:
    lda.b #$03
    bra .L44
.L42:
    lda.b #$01
    bra .L44
.L43:
    lda.b #$04
.L44:
    sta.w WMDATA
.L45:
    plx
    inx
    inx
    cpx.w #$0020
    bne .L39
    jmp.w .L13
.L46:
    tdc
    tax
.L47:
    sta.w WMDATA
    inx
    cpx.w #$0010
    bne .L47
    jmp.w .L13
.L48:
    tdc
    tax
.L49:
    phx
    rep #$20
    lda.w event_roster_first
    and.l character_bits,x
    beq .L52
    lda.l character_record_addresses,x
    tay
    sep #$20
    tdc
    lda.w menu_blank_count,y
    cmp.b menu_step_save_left
    beq .L50
    lda.w menu_frame_ready,y
    cmp.b menu_step_save_left
    beq .L50
    tdc
    bra .L51
.L50:
    lda.b #$01
.L51:
    sta.w WMDATA
.L52:
    plx
    inx
    inx
    cpx.w #$0020
    bne .L49
    jmp.w .L13

; @routine C3:BF4F ShopClearComparison
; WHAT IT DOES: Empties the table of signs.
; HOW: 128 bytes at $7E:AA8D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BF4F, $C3CEAA)
ShopClearComparison:
    phb
    lda.b #$7E
    pha
    plb
    tdc
    tax
    rep #$20
.L1:
    stz.w menu_work_list,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    sep #$20
    plb
    rts

; @routine C3:C19C ShopMayWear
; WHAT IT DOES: Tells whether the character a figure stands for may wear the chosen one of the goods.
; HOW: As ShopMayWearInLine, with the character from the figure's task.
; WAITS: for the part of a line outside the picture.
; Entry: X is the task's slot, the choice at $4B. Exit: true if he may.
    %at($C3C19C, $C3D0F7)
ShopMayWear:
    phb
    lda.b #$00
    pha
    plb
    tdc
    sta.w relic_effects_equipment
    lda.l menu_task_own,x
    jsr.w MenuWearerBit
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_list_entries,x
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    rep #$20
    lda.l item_data+1,x
    and.b menu_scratch_address_1
    sep #$20
    beq .L1
    plb
    sec
    rts
.L1:
    plb
    clc
    rts
