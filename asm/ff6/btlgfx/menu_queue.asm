; The queue of party members whose turn has come and who wait for the command menu.

; @routine C1:024C BattleGfxRequestDropMenu
; WHAT IT DOES: Request 3: takes a party member out of the menu queue. A menu open for
; that member closes because of it.
; HOW: Writes $FF at the member's own place.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index; $0010 the member.
; Exit: nothing.
    %at($C1024C, $C1024C)
BattleGfxRequestDropMenu:
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.b #$FF
    sta.w menu_queue_place,x
    rtl

; @routine C1:0257 BattleGfxRequestQueueMenu
; WHAT IT DOES: Request 2: a party member's turn has come; puts the member last in the
; queue for the command menu.
; HOW: Each member has a byte at $4001 with his place in the queue, 0 for the first and
; $FF for not in it. The places are closed up, then the member gets the last, 3. Bit 7
; of the number asks for the other kind of menu and is kept at $62CC. Nothing is done
; while $628B is set, or for a member already in the queue.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index; $0010 the member.
; Exit: the last value looked at, or 3.
    %at($C10257, $C10257)
BattleGfxRequestQueueMenu:
    lda.w menus_forbidden
    bne .L1
    lda.b display_scratch_1
    asl a
    rol a
    and.b #$01
    sta.b display_scratch_2
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.b display_scratch_2
    sta.w menu_kind,x
    lda.w menu_queue_place,x
    cmp.b #$FF
    bne .L1
    txa
    sta.w menu_queue_member
    jsr.w BattleGfxPackMenuQueue
    lda.w menu_queue_member
    tax
    lda.b #$03
    sta.w menu_queue_place,x
.L1:
    rtl

; @routine C1:0286 BattleGfxPackMenuQueue
; WHAT IT DOES: Closes the gaps in the menu queue, so that its places run from 0 up.
; HOW: Goes through the places 0 to 4 in $0010; whoever holds one gets the next free
; place in $0012. A second pass marks the places past the last as empty.
; WAITS: no.
; Entry: nothing. Exit: 5.
    %at($C10286, $C10286)
BattleGfxPackMenuQueue:
    tdc
    tax
    stz.b display_scratch_1
    stz.b display_scratch_2
.L1:
    jsr.w BattleGfxRenumberQueuePlace
    bcc .L2
    inc.b display_scratch_2
.L2:
    inc.b display_scratch_1
    lda.b display_scratch_1
    cmp.b #$05
    bne .L1
    lda.b display_scratch_2
    sta.b display_scratch_1
.L3:
    lda.b display_scratch_1
    cmp.b #$05
    beq .L4
    lda.b #$FF
    sta.b display_scratch_2
    jsr.w BattleGfxRenumberQueuePlace
    inc.b display_scratch_1
    jmp.w .L3
.L4:
    rts

; @routine C1:02B2 BattleGfxRenumberQueuePlace
; WHAT IT DOES: Finds the party member who holds one place in the menu queue and gives
; him another.
; HOW: Looks through the four bytes at $4001 for $0010 and writes $0012 over the first
; that matches.
; WAITS: no.
; Entry: $0010 the place looked for, $0012 the new one.
; Exit: carry set if somebody held it; the last value looked at or written.
    %at($C102B2, $C102B2)
BattleGfxRenumberQueuePlace:
    tdc
    tax
.L1:
    lda.w menu_queue_place,x
    cmp.b display_scratch_1
    beq .L2
    inx
    cpx.w #$0004
    bne .L1
    clc
    rts
.L2:
    lda.b display_scratch_2
    sta.w menu_queue_place,x
    sec
    rts

; @routine C1:02CA BattleGfxOpenNextMenu
; WHAT IT DOES: Opens the command menu for the first party member in the queue, if the
; display is free for it.
; HOW: Closes up the queue and looks for place 0. Any of six flags (menus forbidden, a
; menu moving or open, a window on its way to video memory) puts it off to a later
; frame.
; WAITS: no.
; Entry: nothing. Exit: the last value looked at, or what opening the menu hands back.
    %at($C102CA, $C102CA)
BattleGfxOpenNextMenu:
    jsr.w BattleGfxPackMenuQueue
    tdc
    tax
.L1:
    lda.w menu_queue_place,x
    beq .L2
    inx
    cpx.w #$0004
    bne .L1
    bra .L3
.L2:
    lda.w menu_open_forbidden
    ora.w menu_jobs
    ora.w menus_forbidden
    ora.w menu_open
    ora.w window_send_asked
    ora.w menu_left_how
    bne .L3
    stz.w menu_close_asked
    stx.w menu_member
    jsr.w BattleGfxOpenCommandMenu
.L3:
    rts
