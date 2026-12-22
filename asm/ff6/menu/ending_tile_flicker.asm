; Tiles of the ending's ground that change every frame.

; @routine C3:D0A8 EndingFlickerPairTask
; WHAT IT DOES: The task that changes two tiles of the ground every frame in the receding scene.
; HOW: Two tile numbers for odd frames and two for even ones.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D0A8, $C3E02C)
EndingFlickerPairTask:
    lda.b menu_blank_count
    and.b #$01
    beq .L1
    lda.b #$51
    sta.l menu_list_scroll_table
    lda.b #$4F
    sta.l menu_list_scroll_table+1
    jsr.w EndingFlickerPairSend
    sec
    rts
.L1:
    lda.b #$59
    sta.l menu_list_scroll_table
    lda.b #$5A
    sta.l menu_list_scroll_table+1
    jsr.w EndingFlickerPairSend
    sec
    rts

; @routine C3:D0D0 EndingFlickerPairSend
; WHAT IT DOES: Asks for the two tile numbers to be sent in the vertical blank.
; HOW: The byte at $9849 goes to $0283 in video memory, the one at $984A to $0206.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D0D0, $C3E054)
EndingFlickerPairSend:
    ldy.w #$0283
    sty.b menu_send_first_to
    ldy.w #$9849
    sty.b menu_send_first_from
    ldy.w #$0206
    sty.b menu_send_second_to
    ldy.w #$984A
    sty.b menu_send_second_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    sta.b menu_send_second_from+2
    ldy.w #$0001
    sty.b menu_send_first_size
    sty.b menu_send_second_size
    rts

; @routine C3:D0F2 EndingFlickerTask
; WHAT IT DOES: The task that changes one tile of the ground every frame in the producer's scene.
; HOW: One tile number for odd frames and one for even ones.
; WAITS: no.
; Entry: nothing. Exit: true: the task goes on.
    %at($C3D0F2, $C3E076)
EndingFlickerTask:
    lda.b menu_blank_count
    and.b #$01
    beq .L1
    lda.b #$58
    sta.l menu_list_scroll_table
    jsr.w EndingFlickerSend
    sec
    rts
.L1:
    lda.b #$34
    sta.l menu_list_scroll_table
    jsr.w EndingFlickerSend
    sec
    rts

; @routine C3:D10E EndingFlickerSend
; WHAT IT DOES: Asks for the tile number to be sent in the vertical blank.
; HOW: The byte at $9849 goes to $0892 in video memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D10E, $C3E092)
EndingFlickerSend:
    ldy.w #$0892
    sty.b menu_send_first_to
    ldy.w #$9849
    sty.b menu_send_first_from
    lda.b #$7E
    sta.b menu_send_first_from+2
    ldy.w #$0001
    sty.b menu_send_first_size
    rts
