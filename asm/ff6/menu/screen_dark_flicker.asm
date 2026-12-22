; Making the menu's picture dark, fading it and shaking it: the tasks for that and their starts.

; @routine C3:304F MenuFadeOutStart
; WHAT IT DOES: Starts the task that fades the menu's picture out.
; HOW: MenuFadeOutTask, in group 0: brightness from 15 down by 2 a frame, while $20 counts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3304F, $C330EA)
MenuFadeOutStart:
    tdc
    ldy.w #lo16(MenuFadeOutTask)
    jmp.w MenuTaskStart

; @routine C3:3056 MenuFadeInStart
; WHAT IT DOES: Starts the task that fades the menu's picture in.
; HOW: MenuFadeInTask, in group 0: brightness from 1 up by 2 a frame, while $20 counts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33056, $C330F1)
MenuFadeInStart:
    tdc
    ldy.w #lo16(MenuFadeInTask)
    jmp.w MenuTaskStart

; @routine C3:305D MenuFlickerStart
; WHAT IT DOES: Starts the short blur of the picture that goes with a wrong choice.
; HOW: MenuFlickerTask, in group 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3305D, $C330F8)
MenuFlickerStart:
    tdc
    ldy.w #lo16(MenuFlickerTask)
    jmp.w MenuTaskStart

; @routine C3:3064 MenuFlickerTask
; WHAT IT DOES: Task: the short blur of the picture that goes with a wrong choice.
; HOW: Jump table of two states. MenuFlickerStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C33064, $C330FF)
MenuFlickerTask:
    tax
    jmp.w (MenuFlickerStateTable,x)

; @routine C3:306C MenuFlickerBegin
; WHAT IT DOES: First state of the blur: eight frames are to come.
; HOW: Step 0 at $33CA, frames left at $3349, then the next state at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFlickerStep.
    %at($C3306C, $C33107)
MenuFlickerBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    stz.w menu_task_across,x
    lda.b #$08
    sta.w menu_task_counter,x

; @routine C3:3079 MenuFlickerStep
; WHAT IT DOES: Second state of the blur: one frame of it.
; HOW: The table at C3:3097 gives the mosaic size for each step, up and down again, for layers 1
; to 3; the interrupt sends it from $B5.
; WAITS: no.
; Entry: the task at $2D. Exit: true keeps the task, false ends it.
    %at($C33079, $C33114)
MenuFlickerStep:
    ldx.b menu_task_slot
    lda.w menu_task_counter,x
    beq .L1
    tdc
    lda.w menu_task_across,x
    tax
    lda.l flicker_mosaics,x
    sta.b menu_mosaic
    ldx.b menu_task_slot
    inc.w menu_task_across,x
    dec.w menu_task_counter,x
    sec
    rts
.L1:
    clc
    rts

; @routine C3:309F MenuFadeOutTask
; WHAT IT DOES: Task: fades the menu's picture out.
; HOW: Jump table of two states. MenuFadeOutStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C3309F, $C3313A)
MenuFadeOutTask:
    tax
    jmp.w (MenuFadeOutStateTable,x)

; @routine C3:30A7 MenuFadeOutBegin
; WHAT IT DOES: First state of the fade out: begins at full brightness.
; HOW: The brightness is kept at the task's $33CA; the next state runs at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFadeOutStep.
    %at($C330A7, $C33142)
MenuFadeOutBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$0F
    sta.w menu_task_across,x

; @routine C3:30B1 MenuFadeOutStep
; WHAT IT DOES: Second state of the fade out: one frame of it, two steps darker each time.
; HOW: The brightness goes to $44, which the wait for the vertical blank sends. The task ends when
; the count at $20 is 0, and leaves the lowest brightness that still shows something, 1. Nothing
; stops the brightness at 0: a count of more than eight frames would take it below.
; WAITS: no.
; Entry: the task at $2D, frames left at $20. Exit: true keeps the task, false ends it.
    %at($C330B1, $C3314C)
MenuFadeOutStep:
    ldy.b menu_wait_frames
    beq .L1
    ldx.b menu_task_slot
    lda.w menu_task_across,x
    sta.b menu_brightness
    dec.w menu_task_across,x
    dec.w menu_task_across,x
    sec
    rts
.L1:
    lda.b #$01
    sta.b menu_brightness
    clc
    rts

; @routine C3:30CA MenuFadeInTask
; WHAT IT DOES: Task: fades the menu's picture in.
; HOW: Jump table of two states. MenuFadeInStart starts it.
; WAITS: no.
; Entry: A is twice the state. Exit: true keeps the task, false ends it.
    %at($C330CA, $C33165)
MenuFadeInTask:
    tax
    jmp.w (MenuFadeInStateTable,x)

; @routine C3:30D2 MenuFadeInBegin
; WHAT IT DOES: First state of the fade in: begins at the lowest brightness.
; HOW: The brightness is kept at the task's $344A; the next state runs at once.
; WAITS: no.
; Entry: the task at $2D. Exit: as MenuFadeInStep.
    %at($C330D2, $C3316D)
MenuFadeInBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.b #$01
    sta.w menu_task_down,x

; @routine C3:30DC MenuFadeInStep
; WHAT IT DOES: Second state of the fade in: one frame of it, two steps brighter each time.
; HOW: The brightness goes to $44, which the wait for the vertical blank sends. The task ends when
; the count at $20 is 0, and leaves full brightness. Nothing stops the brightness at 15: a count of
; more than eight frames would take it above.
; WAITS: no.
; Entry: the task at $2D, frames left at $20. Exit: true keeps the task, false ends it.
    %at($C330DC, $C33177)
MenuFadeInStep:
    ldy.b menu_wait_frames
    beq .L1
    ldx.b menu_task_slot
    lda.w menu_task_down,x
    sta.b menu_brightness
    inc.w menu_task_down,x
    inc.w menu_task_down,x
    sec
    rts
.L1:
    lda.b #$0F
    sta.b menu_brightness
    clc
    rts

; @routine C3:352F MenuScreenOff
; WHAT IT DOES: Puts the screen out, so that everything can be sent to it, and ends all tasks.
; HOW: Forced blank, then no vertical blank interrupt, transfers or line effects.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3352F, $C335F7)
MenuScreenOff:
    lda.b #$80
    sta.w INIDISP
    jsr.w MenuTasksClear
    stz.w NMITIMEN
    stz.w MDMAEN
    stz.w HDMAEN
    rts

; @routine C3:3541 MenuScreenOn
; WHAT IT DOES: Puts the screen on again at its lowest brightness, for a fade in.
; HOW: Brightness 1 at $44, which the wait for the vertical blank sends.
; WAITS: one vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C33541, $C33609)
MenuScreenOn:
    lda.b #$01
    sta.b menu_brightness
    jmp.w MenuWaitVblank

; @routine C3:354E MenuMainWindowEffect
; WHAT IT DOES: Sets line effect 6 up for the main menu: which layers are shown can differ from
; line to line.
; HOW: 223 bytes of $17 in the table at $9A09; the effect reads its table by pointers from the
; list at C3:357B and goes to register $212C, the layers on the main screen. $17 is all but
; layer 4.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C3354E, $C33616)
MenuMainWindowEffect:
    ldx.b zero_word
    lda.b #$17
.L1:
    sta.l menu_layer_line_table,x
    inx
    cpx.w #$00DF
    bne .L1
    lda.b #$40
    sta.w DMAP6
    lda.b #$2C
    sta.w BBAD6
    ldy.w #ver($357B,$3643)
    sty.w A1T6L
    lda.b #$C3
    sta.w A1B6
    lda.b #$7E
    sta.w DASB6
    lda.b #$40
    tsb.b menu_table_channels
    rts

; The jump table of MenuFlickerTask.
    %at($C33068, $C33103)
MenuFlickerStateTable:
    dw lo16(MenuFlickerBegin)
    dw lo16(MenuFlickerStep)

; The jump table of MenuFadeOutTask.
    %at($C330A3, $C3313E)
MenuFadeOutStateTable:
    dw lo16(MenuFadeOutBegin)
    dw lo16(MenuFadeOutStep)

; The jump table of MenuFadeInTask.
    %at($C330CE, $C33169)
MenuFadeInStateTable:
    dw lo16(MenuFadeInBegin)
    dw lo16(MenuFadeInStep)
