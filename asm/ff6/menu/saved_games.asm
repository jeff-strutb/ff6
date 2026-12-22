; Saved games: writing, reading and checking the three places in the cartridge's own RAM.

; @routine C3:14FE MenuReloadLastSave
; WHAT IT DOES: Brings back the game that was last saved or loaded, for going on after a defeat.
; HOW: $021F is its number, 0 for none. The game counts only if its sum is right; then the event
; timers are set from it. $0205 is 0 when a game is there and $FF when not. A game that
; fails the test has by then been copied over the present one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C314FE, $C31569)
MenuReloadLastSave:
    lda.w last_saved_place
    beq .L1
    jsr.w MenuReadGame
    jsr.w MenuSumGame
    jsr.w MenuCheckGameSum
    beq .L1
    jsr.w MenuTimersFromSave
    tdc
    bra .L2
.L1:
    sep #$20
    lda.b #$FF
.L2:
    sta.w menu_answer
    tdc
    rtl

if !JP == 0
; @routine C3:151D MenuSaveGameMasked
; WHAT IT DOES: Saves the game, after making sure that the place's number is no more than 3.
; HOW: Drops the upper bits and runs on into the saving.
; WAITS: no.
; Entry: the number of the place. Exit: nothing.
    %at($C3151D, $C3151D)
MenuSaveGameMasked:
    and.b #$03
endif

; @routine C3:151F MenuSaveGame
; WHAT IT DOES: Saves the game in one of the three places.
; HOW: Notes the place in cartridge RAM and at $0224, so that the cursor stands there next time.
; The play time and the event timers are put into the saved part first, then its sum, then
; all of it is copied to where the table says. Last the mark that says that the cartridge
; RAM holds something is written.
; WAITS: no.
; Entry: the number of the place, 1 to 3. Exit: nothing.
    %at($C3151F, $C31588)
MenuSaveGame:
    sta.l saved_last_place
    sta.w save_cursor_place
    pha
    ldy.w play_time_hours
    sty.w saved_play_time
    lda.w play_time_seconds
    sta.w saved_play_seconds
    jsr.w MenuTimersToSave
    jsr.w MenuSumGame
    ldy.b menu_scratch_address_1
    sty.w saved_game_sum
    tdc
    pla
    asl a
    tax
    rep #$20
    lda.l saved_game_offsets,x
    tax
    sep #$20
    ldy.b zero_word
.L1:
    lda.w character_number,y
    sta.l saved_games,x
    inx
    iny
    cpy.w #$0A00
    bne .L1
    jmp.w MenuMarkSaveMemory

; @routine C3:1566 MenuReadGame
; WHAT IT DOES: Copies one saved game over the present one, unchecked.
; HOW: The place's number finds its start in the table; numbers 0 and 1 are the same place.
; WAITS: no.
; Entry: the number of the place. Exit: nothing.
    %at($C31566, $C315CF)
MenuReadGame:
    xba
    lda.b zero_word
    xba
    asl a
    tax
    rep #$20
    lda.l saved_game_offsets,x
    tax
    sep #$20
    ldy.b zero_word
.L1:
    lda.l saved_games,x
    sta.w character_number,y
    inx
    iny
    cpy.w #$0A00
    bne .L1
    rts

; @routine C3:1586 MenuTimersToSave
; WHAT IT DOES: Puts the event timers into the part of memory that is saved.
; HOW: Copies 24 bytes, four timers of six.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31586, $C315EF)
MenuTimersToSave:
    tdc
    tax
.L1:
    lda.w timer_1_flags,x
    sta.w saved_event_timers,x
    inx
    cpx.w #$0018
    bne .L1
    rts

; @routine C3:1595 MenuTimersFromSave
; WHAT IT DOES: Sets the event timers as they were when the game was saved.
; HOW: Copies the 24 bytes back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31595, $C315FE)
MenuTimersFromSave:
    tdc
    tax
.L1:
    lda.w saved_event_timers,x
    sta.w timer_1_flags,x
    inx
    cpx.w #$0018
    bne .L1
    rts

; @routine C3:18AC MenuSetGameAside
; WHAT IT DOES: Puts the present game aside while the saved ones are looked at.
; HOW: Copies it to $7E:AC8D through the work RAM port, whose bank stays as it was set before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C318AC, $C31915)
MenuSetGameAside:
    ldy.w #$AC8D
    sty.w WMADDL
    ldx.b zero_word
.L1:
    lda.w character_number,x
    sta.w WMDATA
    inx
    cpx.w #$0A00
    bne .L1
    rts

; @routine C3:18C1 MenuTakeGameBack
; WHAT IT DOES: Puts the game that was set aside back in its place.
; HOW: Copies it from $7E:AC8D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C318C1, $C3192A)
MenuTakeGameBack:
    ldx.b zero_word
.L1:
    lda.l menu_work_area,x
    sta.w character_number,x
    inx
    cpx.w #$0A00
    bne .L1
    rts

; @routine C3:19D1 MenuSumGame
; WHAT IT DOES: Adds up the game's bytes, for the sum that tells a good saved game from a bad one.
; HOW: A 16-bit sum at $E7 of all bytes but the last two. The loop's compare leaves the carry
; clear each time round, so none comes in from the sum before.
; WAITS: no.
; Entry: nothing. Exit: nothing; the sum is at $E7.
    %at($C319D1, $C31A3A)
MenuSumGame:
    stz.b menu_scratch_address_1
    stz.b menu_scratch_address_1+1
    ldx.b zero_word
    clc
.L1:
    lda.w character_number,x
    adc.b menu_scratch_address_1
    sta.b menu_scratch_address_1
    tdc
    adc.b menu_scratch_address_1+1
    sta.b menu_scratch_address_1+1
    inx
    cpx.w #$09FE
    bne .L1
    rts

; @routine C3:19EB MenuCheckGameSum
; WHAT IT DOES: Tells whether the game just read is a good one.
; HOW: Compares the sum at $E7 with the one saved at the game's end.
; WAITS: no.
; Entry: nothing. Exit: the sum, or 0 if they differ; z is set for 0, so a sum of 0 counts as bad.
    %at($C319EB, $C31A54)
MenuCheckGameSum:
    rep #$20
    lda.b menu_scratch_address_1
    cmp.w saved_game_sum
    bne .L1
    bra .L2
.L1:
    tdc
.L2:
    tay
    sep #$20
    rts
