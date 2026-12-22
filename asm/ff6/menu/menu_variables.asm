; The menu's variables before anything is on the screen.

; @routine D4:CA00 MenuPartyListClear
; WHAT IT DOES: Empties the menu's list of the party, before it is filled again.
; HOW: The four place bytes at $75 become 0, the four addresses of members' records at $6D take the zero word
; at $00, and the four character numbers at $69 become $FF, which means nobody.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CA00, $D4CA00)
MenuPartyListClear:
    stz.b menu_party_flags
    stz.b menu_party_flags+1
    stz.b menu_party_flags+2
    stz.b menu_party_flags+3
    ldy.b zero_word
    sty.b menu_member_records
    sty.b menu_member_records+2
    sty.b menu_member_records+4
    sty.b menu_member_records+6
    lda.b #$FF
    sta.b menu_party_members
    sta.b menu_party_members+1
    sta.b menu_party_members+2
    sta.b menu_party_members+3
    rtl

; @routine D4:CDF3 MenuVariablesClear
; WHAT IT DOES: Gives the menu's variables the values they start with.
; HOW: Nearly all become 0: the mode 7 matrix at $BB to $C1 and its centre at $B7, the buttons, the line by
; line channels at $43, the step of the menu loop, the portraits' slots. The hands beside the four party
; members go to line $FF, below the picture. Of the two maps sent at each vertical blank, the first is the
; $1000 bytes at $7E:7849 for layer 3's map at $4000 in video memory; the second has $1000 bytes for $0000,
; and only the bank of its source is set here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CDF3, $D4CDF3)
MenuVariablesClear:
    tdc
    tay
    sty.b ground_matrix_a
    sty.b ground_matrix_b
    sty.b ground_matrix_c
    sty.b ground_matrix_d
    sty.b ending_ground_centre_x
    sty.b ending_ground_centre_y
    sty.b menu_buttons_held
    sty.b menu_buttons_new
    sty.b menu_buttons_before
    sty.b menu_buttons_repeating
    sty.b menu_page_slide_moved
    sty.b menu_task_routine
    sta.b menu_table_channels
    sta.b menu_step
    sta.b menu_main_choice
    sta.b menu_shared_flag_2
    sta.b menu_mosaic
    sta.b menu_chosen_number
    sta.b menu_text_attribute
    sta.b menu_portrait_slots
    sta.b menu_portrait_slots+1
    sta.b menu_portrait_slots+2
    sta.b menu_portrait_slots+3
    sta.b menu_hands_shown
    sta.b menu_saved_place
    sta.b menu_sound_this_frame
    lda.b #$FF
    sta.b menu_all_hands_places+1
    sta.b menu_all_hands_places+3
    sta.b menu_all_hands_places+5
    sta.b menu_all_hands_places+7
    lda.b #$05
    sta.b menu_mode_flags
    sty.b menu_send_second_to
    ldy.w #$4000
    sty.b menu_send_first_to
    ldy.w #$7849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    sta.b menu_send_second_from+2
    ldy.w #$1000
    sty.b menu_send_first_size
    sty.b menu_send_second_size
    lda.b #$0C
    sta.b menu_letter_width
    rtl
