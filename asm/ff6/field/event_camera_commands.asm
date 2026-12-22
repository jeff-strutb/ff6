; Event commands that hold the camera and set the backgrounds scrolling by themselves.

; @routine C0:9D0E EventHoldCamera
; WHAT IT DOES: Event command $38: the camera no longer follows the leader.
; HOW: Sets $0559; the camera object then moves the picture instead.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09D0E, $C09C43)
EventHoldCamera:
    lda.b #$01
    sta.w camera_held
    jmp.w EventNextCommand

; @routine C0:9D16 EventReleaseCamera
; WHAT IT DOES: Event command $39: the camera follows the leader again.
; HOW: Clears $0559.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09D16, $C09C4B)
EventReleaseCamera:
    stz.w camera_held
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A838 EventScrollLayer1
; WHAT IT DOES: Event command $5D: sets background 1 scrolling at a steady speed.
; HOW: Two signed bytes, across and down, times 16. Negative speeds come out 15
; too high; command $70 is the same without that.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A838, $C0A76D)
EventScrollLayer1:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_1_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_1_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_1_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_1_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A881 EventScrollLayer1Exact
; WHAT IT DOES: Event command $70: sets background 1 scrolling at a steady speed.
; HOW: Two signed bytes, across and down, times 16, negative ones exact too.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A881, $C0A7B6)
EventScrollLayer1Exact:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_1_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_1_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_1_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_1_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A8CE EventScrollLayer2
; WHAT IT DOES: Event command $5E: sets background 2 scrolling at a steady speed.
; HOW: As command $5D for background 1.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A8CE, $C0A803)
EventScrollLayer2:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_2_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_2_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A917 EventScrollLayer2Exact
; WHAT IT DOES: Event command $71: sets background 2 scrolling at a steady speed.
; HOW: As command $70 for background 1.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A917, $C0A84C)
EventScrollLayer2Exact:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_2_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_2_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_2_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A964 EventScrollLayer3
; WHAT IT DOES: Event command $5F: sets background 3 scrolling at a steady speed.
; HOW: As command $5D for background 1.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A964, $C0A899)
EventScrollLayer3:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_3_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    sta.w pan_speed_3_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:A9AD EventScrollLayer3Exact
; WHAT IT DOES: Event command $72: sets background 3 scrolling at a steady speed.
; HOW: As command $70 for background 1.
; WAITS: no.
; Entry: the two speeds after the command. Exit: what the script's next commands leave.
    %at($C0A9AD, $C0A8E2)
EventScrollLayer3Exact:
    lda.b event_parameters
    bmi .L1
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_x
    tdc
    sep #$20
    bra .L2
.L1:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_3_x
    tdc
    sep #$20
.L2:
    lda.b event_parameters+1
    bmi .L3
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.w pan_speed_3_y
    tdc
    sep #$20
    bra .L4
.L3:
    eor.b all_ones_word
    inc a
    rep #$20
    asl a
    asl a
    asl a
    asl a
    eor.b all_ones_word
    inc a
    sta.w pan_speed_3_y
    tdc
    sep #$20
.L4:
    lda.b #$03
    jmp.w EventNextCommand
