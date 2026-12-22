; One frame of the battle display outside the interrupt.

; @routine C1:01FB BattleGfxFrameStepFull
; WHAT IT DOES: Request 1, and the display's main step: lets one frame pass, with the
; party's figures brought up to date from what the battle program says of them.
; HOW: Waits for the interrupt, then takes over the party's state, moves the menu on,
; picks the figures' poses, opens a waiting menu, animates the menu's parts and the
; palettes, handles changes among the enemies, gathers the state flags for the battle
; program and lets it run unless $E9EF holds it.
; WAITS: for the next frame interrupt.
; Entry: nothing. Exit: A as the last step left it. X and Y are kept.
    %at($C101FB, $C101FB)
BattleGfxFrameStepFull:
    phx
    phy
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxTakePartyState
    jsr.w BattleGfxWindowCommandStep
    jsr.w BattleGfxShowStatusPicture
    jsr.w BattleGfxOpenNextMenu
    jsr.w BattleGfxPartyWindowStep
    jsl BattleGfxShowCountdown
    jsr.w BattleGfxEnemiesFall
    jsl BattleGfxReportFacing
    lda.w battle_held
    bne .L1
    jsl BattleDoorTimePasses
.L1:
    ply
    plx
    rtl

; @routine C1:0226 BattleGfxFrameStepFar
; WHAT IT DOES: The short frame step for callers in other banks.
; HOW: Calls it.
; WAITS: for the next frame interrupt.
; Entry: A is passed on. Exit: as C1:022A.
    %at($C10226, $C10226)
BattleGfxFrameStepFar:
    jsr.w BattleGfxFrameStep
    rtl

; @routine C1:022A BattleGfxFrameStep
; WHAT IT DOES: Lets one frame pass while an animation or a script has the display.
; Menus go on working and the battle program may run.
; HOW: The full step without taking over the party's state, the figures' poses and the
; changes among the enemies.
; WAITS: for the next frame interrupt.
; Entry: A is passed on. Exit: A as the last step left it. X and Y are kept.
    %at($C1022A, $C1022A)
BattleGfxFrameStep:
    phx
    phy
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxWindowCommandStep
    jsr.w BattleGfxOpenNextMenu
    jsr.w BattleGfxPartyWindowStep
    jsl BattleGfxShowCountdown
    jsl BattleGfxReportFacing
    lda.w battle_held
    bne .L1
    jsl BattleDoorTimePasses
.L1:
    ply
    plx
    rts
