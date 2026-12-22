; The menu's portraits on their way to video memory: which picture, which colours, and an empty one.

; @routine C3:6DF8 MenuSendTile
; WHAT IT DOES: Copies one tile of 32 bytes to video memory.
; HOW: Sixteen words from the pointer at $EB to where the video address stands. It is used for
; the characters' map pictures.
; WAITS: no; the screen is off.
; Entry: 24-bit pointer at $EB. Exit: nothing.
    %at($C36DF8, $C3758C)
MenuSendTile:
    ldy.b zero_word
.L1:
    lda.b [menu_scratch_address_2],y
    sta.w VMDATAL
    iny
    iny
    cpy.w #$0020
    bne .L1
    rts

; @routine C3:6E67 MenuSendSpriteTiles
; WHAT IT DOES: Copies the tiles of the menu's own sprites to video memory.
; HOW: $1400 bytes from ED:5AC0 to word address $2000.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: the word address, $2000.
    %at($C36E67, $C375FB)
MenuSendSpriteTiles:
    rep #$20
    ldy.w #$2000
    sty.w VMADDL
    ldx.b zero_word
.L1:
    lda.l menu_sprite_tiles,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$1400
    bne .L1
    sep #$20
    rts

; @routine C3:6E82 MenuSendPortraits
; WHAT IT DOES: Copies the portraits of all four party members to video memory.
; HOW: Each member's place comes from C3:6F51, his record from $6D. An imp has the imp's
; portrait; character 1 always has his own; anyone else has the one of the picture he wears.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36E82, $C37616)
MenuSendPortraits:
    ldx.b zero_word
.L1:
    rep #$20
    lda.l portrait_vram_places,x
    sta.w VMADDL
    ldy.b menu_member_records,x
    phx
    tdc
    sep #$20
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L2
    lda.b #$0F
    bra .L3
.L2:
    lda.w zero_word,y
    cmp.b #$01
    beq .L3
    lda.w zero_word+1,y
.L3:
    rep #$20
    asl a
    tax
    lda.l portrait_tile_offsets,x
    tax
    jsr.w MenuSendPortrait
    plx
    inx
    inx
    cpx.w #$0008
    bne .L1
    sep #$20
    rts

; @routine C3:6EBF MenuAskMemberPortrait
; WHAT IT DOES: Asks for one party member's portrait to be sent at the vertical blank.
; HOW: Fills the second request ($19 size, $1B place, $1D from where) with the portrait chosen
; as for the whole party.
; WAITS: no.
; Entry: the member's place in the party at $9C. Exit: nothing.
    %at($C36EBF, $C37653)
MenuAskMemberPortrait:
    lda.b #$ED
    sta.b menu_send_second_from+2
    ldy.w #$0320
    sty.b menu_send_second_size
    tdc
    lda.b menu_slide_speed
    asl a
    tax
    rep #$20
    lda.l portrait_vram_places,x
    sta.b menu_send_second_to
    ldy.b menu_member_records,x
    tdc
    sep #$20
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L1
    lda.b #$0F
    bra .L2
.L1:
    lda.w zero_word,y
    cmp.b #$01
    beq .L2
    lda.w zero_word+1,y
.L2:
    rep #$20
    asl a
    tax
    lda.l portrait_tile_offsets,x
    clc
    adc.w #$1D00
    sta.b menu_send_second_from
    sep #$20
    rts

; @routine C3:7000 MenuSendPortrait
; WHAT IT DOES: Copies one portrait to video memory.
; HOW: $190 words from ED:1D00 plus the offset to where the video address stands.
; WAITS: no; the screen is off.
; Entry: X is the portrait's offset. Exit: nothing.
    %at($C37000, $C37794)
MenuSendPortrait:
    ldy.w #$0190
.L1:
    lda.l portraits,x
    sta.w VMDATAL
    inx
    inx
    dey
    bne .L1
    rts

; @routine C3:7010 MenuClearEmptyPortrait
; WHAT IT DOES: Makes the empty portrait that is sent for a place with nobody in it.
; HOW: $320 zero bytes at $7E:9F51 through the work RAM port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37010, $C377A4)
MenuClearEmptyPortrait:
    ldx.w #$9F51
    stx.w WMADDL
    ldx.w #$0190
.L1:
    stz.w WMDATA
    stz.w WMDATA
    dex
    bne .L1
    rts

; @routine C3:7C2F MenuGroupAskPortrait
; WHAT IT DOES: When groups are formed: asks for the portrait of the character under the hand,
; or the empty one, to be sent at the vertical blank.
; HOW: The place is the sum of $4B, $4A and $5A; its character is in the list at $7E:9D89.
; WAITS: no.
; Entry: the hand's place. Exit: nothing.
    %at($C37C2F, $C383B6)
MenuGroupAskPortrait:
    ldy.w #$2600
    sty.b menu_send_second_to
    ldy.w #$0320
    sty.b menu_send_second_size
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_list_entries,x
    bmi MenuPortraitAskEmpty
    bra MenuPortraitAskCharacter

; @routine C3:7C4A MenuPortraitAskFirst
; WHAT IT DOES: Asks for the portrait of the character under the hand, for the first place in
; video memory.
; HOW: Sets the place and goes on. Nothing calls it.
; WAITS: no.
; Entry: the hand's number at $4B. Exit: nothing.
    %at($C37C4A, $C383D1)
MenuPortraitAskFirst:
    ldy.w #$2600
    sty.b menu_send_second_to
    bra MenuPortraitAskFromList

; @routine C3:7C51 MenuPortraitAskSecond
; WHAT IT DOES: The same for the second place in video memory.
; HOW: Sets the place and goes on. Nothing calls it.
; WAITS: no.
; Entry: the hand's number at $4B. Exit: nothing.
    %at($C37C51, $C383D8)
MenuPortraitAskSecond:
    ldy.w #$2800
    sty.b menu_send_second_to
    bra MenuPortraitAskFromList

; @routine C3:7C58 MenuPortraitAskSecondEmpty
; WHAT IT DOES: Asks for the empty portrait for the second place in video memory.
; HOW: Sets the place and goes on. It leaves the size at $19 as it is. Nothing calls it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37C58, $C383DF)
MenuPortraitAskSecondEmpty:
    ldy.w #$2800
    sty.b menu_send_second_to
    bra MenuPortraitAskEmpty

; @routine C3:7C5F MenuPortraitAskFromList
; WHAT IT DOES: Asks for the portrait of the character under the hand in the list at $7E:9DA9.
; HOW: Sets the size; an entry with bit 7 set means nobody and gives the empty portrait.
; WAITS: no.
; Entry: the hand's number at $4B, the place in video memory at $1B. Exit: nothing.
    %at($C37C5F, $C383E6)
MenuPortraitAskFromList:
    ldy.w #$0320
    sty.b menu_send_second_size
    tdc
    lda.b menu_hand_number
    tax
    lda.l group_members+16,x
    bmi MenuPortraitAskEmpty

; @routine C3:7C6E MenuPortraitAskCharacter
; WHAT IT DOES: Sets where a character's portrait is sent from.
; HOW: The record's address comes from C3:6969; the portrait is chosen as for the party.
; WAITS: no.
; Entry: A is the character's number. Exit: nothing.
    %at($C37C6E, $C383F5)
MenuPortraitAskCharacter:
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    tay
    tdc
    sep #$20
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L1
    lda.b #$0F
    bra .L2
.L1:
    lda.w zero_word,y
    cmp.b #$01
    beq .L2
    lda.w zero_word+1,y
.L2:
    rep #$20
    asl a
    tax
    lda.l portrait_tile_offsets,x
    clc
    adc.w #$1D00
    sta.b menu_send_second_from
    sep #$20
    lda.b #$ED
    sta.b menu_send_second_from+2
    rts

; @routine C3:7CA4 MenuPortraitAskEmpty
; WHAT IT DOES: Sets the empty portrait as the one to be sent.
; HOW: Points the second request at $7E:9F51.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37CA4, $C3842B)
MenuPortraitAskEmpty:
    ldy.w #$9F51
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_second_from+2
    rts

; @routine C3:7CAE MenuGroupPortraitColours
; WHAT IT DOES: When groups are formed: takes the colours of the portrait under the hand.
; HOW: For a place with nobody in it those of character 0, which do no harm under the empty
; picture. The colours go to the first sprite palette; the original pushes that offset and the
; common part pulls it.
; WAITS: no.
; Entry: the hand's place. Exit: nothing.
    %at($C37CAE, $C38435)
MenuGroupPortraitColours:
    ldy.b zero_word
    phy
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_list_entries,x
    bpl MenuPortraitColours
    tdc
    bra MenuPortraitColours

; @routine C3:7CC3 MenuPortraitColoursFromList
; WHAT IT DOES: Takes the colours of the portrait under the hand in the list at $7E:9DA9.
; HOW: As above. Nothing calls it.
; WAITS: no.
; Entry: the hand's number at $4B. Exit: nothing.
    %at($C37CC3, $C3844A)
MenuPortraitColoursFromList:
    ldy.b zero_word
    bra .L1
    %at($C37CCA, $C38451)
.L1:
    phy
    tdc
    lda.b menu_hand_number
    tax
    lda.l group_members+16,x
    bpl MenuPortraitColours
    tdc

; @routine C3:7CD6 MenuPortraitColours
; WHAT IT DOES: Copies the 16 colours of a character's portrait into the menu's palette in work RAM.
; HOW: The portrait's palette number is at C3:6F00, the colours from ED:5860 on. Unlike the
; choice of the picture this does not look for character 1, so that in disguise he would have
; the colours of another portrait. $E3 counts the colours.
; WAITS: no.
; Entry: A is the character's number; S1 is the offset behind $7E:3149. Exit: nothing.
    %at($C37CD6, $C3845D)
MenuPortraitColours:
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    tay
    tdc
    sep #$20
    lda.b #$10
    sta.b menu_scratch_byte_4
    lda.w menu_send_first_to,y
    and.b #$20
    beq .L1
    lda.b #$0F
    bra .L2
.L1:
    lda.w zero_word+1,y
.L2:
    tax
    lda.l portrait_palette_numbers,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ply
.L3:
    rep #$20
    phx
    lda.l portrait_palettes,x
    tyx
    sta.l menu_portrait_colours,x
    sep #$20
    plx
    inx
    inx
    iny
    iny
    dec.b menu_scratch_byte_4
    bne .L3
    sep #$20
    rts
