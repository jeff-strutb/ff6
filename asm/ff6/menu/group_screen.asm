; What stands on the group screen: windows, texts, and the portrait and vitals of who is under the hand.

; @routine C3:7522 MenuGroupsDraw
; WHAT IT DOES: Draws the group screen: windows, one more for each group, and the texts.
; HOW: The frames go to layer 2 and are sent at once, then layer 3's map is cleared and sent,
; then layer 1's map with the texts is built and sent.
; WAITS: no; the screen is off.
; Entry: number of groups at $0201. Exit: nothing.
    %at($C37522, $C37CB6)
MenuGroupsDraw:
    ldy.w #ver($75A0,$7D34)
    jsr.w MenuWindowHere
    ldy.w #ver($759C,$7D30)
    jsr.w MenuWindowHere
    ldy.w #ver($75A4,$7D38)
    jsr.w MenuWindowHere
    ldy.w #ver($75A8,$7D3C)
    jsr.w MenuWindowHere
    ldy.w #ver($7598,$7D2C)
    jsr.w MenuWindowHere
    jsr.w MenuGroupsWindows
    jsr.w MenuSendLayer2
    jsr.w MenuGroupsClearLayer3
    jsr.w MenuSendLayer3
    jsr.w MenuClearLayer1
    lda.b #$24
    sta.b menu_text_attribute
    ldy.w #ver($7AAE,$823D)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuGroupsTitle
    jmp.w MenuSendLayer1

; @routine C3:755F MenuGroupsClearLayer3
; WHAT IT DOES: Clears the first screen of layer 3's tile map.
; HOW: A jump to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3755F, $C37CF3)
MenuGroupsClearLayer3:
    jmp.w MenuClearLayer3

; @routine C3:7562 MenuGroupsTitle
; WHAT IT DOES: Writes how many groups are to be formed.
; HOW: The text, then the number put into the gap in it.
; WAITS: no.
; Entry: number of groups at $0201. Exit: carry as MenuGroupsNumber.
    %at($C37562, $C37CF6)
MenuGroupsTitle:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7A95,$8229)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
if !JP == 0
    ldx.w #$3927
else
    ldx.w #$3929
endif
    jmp.w MenuGroupsNumber

; @routine C3:7572 MenuGroupsWindows
; WHAT IT DOES: Draws the windows of the groups, as many as there are.
; HOW: Jump table by the number of groups, 1 to 3; the entry for 0 holds no address.
; WAITS: no.
; Entry: number of groups at $0201. Exit: nothing.
    %at($C37572, $C37D06)
MenuGroupsWindows:
    tdc
    lda.w menu_operand
    and.b #$7F
    asl a
    tax
    jmp.w (MenuGroupsWindowTable,x)

; @routine C3:7585 MenuGroupsWindowThird
; WHAT IT DOES: Draws the third group's window, then the two others.
; HOW: Runs on into the next routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37585, $C37D19)
MenuGroupsWindowThird:
    ldy.w #ver($75B4,$7D48)
    jsr.w MenuWindowHere

; @routine C3:758B MenuGroupsWindowSecond
; WHAT IT DOES: Draws the second group's window, then the first.
; HOW: Runs on into the next routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3758B, $C37D1F)
MenuGroupsWindowSecond:
    ldy.w #ver($75B0,$7D44)
    jsr.w MenuWindowHere

; @routine C3:7591 MenuGroupsWindowFirst
; WHAT IT DOES: Draws the first group's window.
; HOW: Window description in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37591, $C37D25)
MenuGroupsWindowFirst:
    ldy.w #ver($75AC,$7D40)
    jsr.w MenuWindowHere
    rts

; @routine C3:75B8 MenuGroupsShowMember
; WHAT IT DOES: Shows portrait, name and vitals of whoever is under the hand; done every frame.
; HOW: Bits 1 and 2 of $47 are set again, the portrait is asked for with its colours, and the
; texts are written.
; WAITS: no.
; Entry: the hand's place. Exit: nothing.
    %at($C375B8, $C37D4C)
MenuGroupsShowMember:
    lda.b #$06
    tsb.b ending_names_end
    jsr.w MenuGroupAskPortrait
    jsr.w MenuGroupPortraitColours
    jmp.w MenuGroupsVitals

; @routine C3:75C5 MenuGroupsScrollTable
; WHAT IT DOES: Sets the table that spreads the lines of the vitals a little apart.
; HOW: HDMA channel 5 writes layer 1's vertical scroll from the table at C3:75E4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C375C5, $C37D59)
MenuGroupsScrollTable:
    lda.b #$02
    sta.w DMAP5
    lda.b #$0E
    sta.w BBAD5
    ldy.w #ver($75E4,$7D78)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:75F7 MenuGroupsNumber
; WHAT IT DOES: Writes the number of groups as one digit.
; HOW: Puts a text together at $F7: the place, the digit, the end.
; WAITS: no.
; Entry: X is the place in the tile map. Exit: carry clear.
    %at($C375F7, $C37D8B)
MenuGroupsNumber:
    tdc
    lda.w menu_operand
    and.b #$07
    clc
if !JP == 0
    adc.b #$B4
else
    adc.b #$53
endif
    sta.b menu_digits+2
    stz.b menu_digits+3
    stx.b menu_digits
    ldy.w #$00F7
    sty.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts

; @routine C3:793F MenuGroupsPortrait
; WHAT IT DOES: Starts the portrait on the group screen and sends its picture at once.
; HOW: Starts the task and puts it at line $2F. The send request it carries out first is the one
; left at $19 to $1F; then the portrait under the hand is asked for.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3793F, $C380D3)
MenuGroupsPortrait:
    stz.b menu_chosen_number
    jsr.w MenuGroupsPortraitStart
    lda.b #$2F
    sta.l menu_task_down,x
    jsr.w MenuSendVideoSecond
    jsr.w MenuGroupAskPortrait
    jmp.w MenuGroupPortraitColours

; @routine C3:7953 MenuGroupsVitals
; WHAT IT DOES: Writes name, level, hit and magic points, esper and states of the character
; under the hand. For a place with nobody in it the lines are only cleared.
; HOW: Notes the character at $C9 and his record at $67, which the text routines use; $48 is
; the state in which the state marks' tasks begin.
; WAITS: no.
; Entry: the hand's place. Exit: carry as the last routine leaves it.
    %at($C37953, $C380E7)
MenuGroupsVitals:
    jsr.w MenuGroupsClearVitals
    tdc
    lda.b menu_hand_number
    clc
    adc.b menu_list_first_row
    adc.b menu_list_page_rows
    tax
    lda.l menu_list_entries,x
    bmi .L1
    sta.b ending_ground_sine
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    sta.b menu_member_record
    sep #$20
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($79C9,$815D)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3A5B,$3A1B)
    ldx.w #$3048
    lda.b #$01
    sta.b menu_ailment_state
    jsr.w MenuAilmentsDraw
    ldy.w #ver($3ADB,$3A9B)
    jsr.w MenuNameDraw
    ldy.w #ver($3B5B,$3B1B)
    jsr.w MenuEsperNameDraw
    ldy.w #ver($79DE,$8172)
    jsr.w MenuTextHere
    ldy.w #ver($79E2,$8176)
    jsr.w MenuTextHere
    ldx.w #ver($79E6,$817A)
    jsr.w MenuVitals
.L1:
    rts

; @routine C3:79AC MenuGroupsClearVitals
; WHAT IT DOES: Clears the lines of layer 1's tile map where the vitals stand.
; HOW: $180 bytes from line 7 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C379AC, $C38140)
MenuGroupsClearVitals:
    ldx.w #$01C0
    rep #$20
    tdc
    lda.b zero_word
    ldy.w #$0060
.L1:
    sta.l menu_layer1_map,x
    inx
    inx
    sta.l menu_layer1_map,x
    inx
    inx
    dey
    bne .L1
    sep #$20
    rts

; @routine C3:7AE5 MenuGroupsPortraitStart
; WHAT IT DOES: Starts the task that draws the portrait on the group screen.
; HOW: The portrait task in group 3, 26 dots from the left edge. The task's slot is noted at $60
; as the first member's.
; WAITS: no.
; Entry: which picture list at $28. Exit: X is the task's slot.
    %at($C37AE5, $C3826C)
MenuGroupsPortraitStart:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$001A
    sta.w menu_task_across,x
    sep #$20
    tdc
    lda.b menu_chosen_number
    jsr.w MenuPortraitPictures
    tdc
    sta.w menu_task_down+1,x
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:7B0E MenuPortraitPictures
; WHAT IT DOES: Gives a portrait's task its list of pictures.
; HOW: The table at C3:0AE9 has one list for each of the four places in the party.
; WAITS: no.
; Entry: A is the place, X the task's slot. Exit: nothing.
    %at($C37B0E, $C38295)
MenuPortraitPictures:
    phx
    phx
    asl a
    tax
    rep #$20
    lda.l menu_portrait_pictures,x
    ply
    sta.w menu_task_animation,y
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,y
    plx
    rts

; The jump table of MenuGroupsWindows.
    %at($C3757D, $C37D11)
MenuGroupsWindowTable:
    dw lo16(MenuDoorOpen)
    dw lo16(MenuGroupsWindowFirst)
    dw lo16(MenuGroupsWindowSecond)
    dw lo16(MenuGroupsWindowThird)
