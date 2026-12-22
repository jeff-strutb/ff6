; The routines that move the world map's pictures: who is run, and the one that takes all away.

; @routine EE:43BD WorldPictureRoutinesRun
; WHAT IT DOES: Runs the routines that choose and place the world map's pictures for this frame.
; HOW: $CA has four words, each the number of a routine or 0 for none. The number is doubled into
; the table at EE:43DB. A routine may put another number into $CA to hand over to it.
; WAITS: no.
; Entry: the numbers in $CA to $D1. Exit: nothing.
    %at($EE43BD, $EE43B7)
WorldPictureRoutinesRun:
    php
    phb
    rep #$20
    rep #$10
    ldx.w #$0000
.L1:
    lda.b world_picture_routines,x
    beq .L2
    phx
    asl a
    tax
    jsr.w (WorldPictureRoutineTable,x)
    plx
.L2:
    inx
    inx
    cpx.w #$0008
    bne .L1
    plb
    plp
    rts

; @routine EE:4F16 WorldPictureNone
; WHAT IT DOES: Keeps the first two pictures off the screen.
; HOW: Sets their numbers to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE4F16, $EE4F10)
WorldPictureNone:
    php
    rep #$20
    lda.w #$0000
    sta.l world_picture_list
    sta.l world_picture_list+8
    plp
    rts

; The jump table of WorldPictureRoutinesRun.
    %at($EE43DB, $EE43D5)
WorldPictureRoutineTable:
    skip 2
    dw lo16(WorldPictureAirship)
    dw lo16(WorldPictureChocobo)
    dw lo16(WorldPictureOnFoot)
    dw lo16(WorldPictureArrows)
    dw lo16(WorldPictureOnFootTwoStep)
    dw lo16(WorldPictureAirshipRise)
    dw lo16(WorldPictureAirshipDropIn)
    dw lo16(WorldPictureAirshipLiftOut)
    dw lo16(WorldPictureAirshipLand)
    dw lo16(WorldPictureLeap)
    dw lo16(WorldPictureNone)
    dw lo16(WorldPictureFlierStart)
    dw lo16(WorldPictureFlier)
    dw lo16(WorldPictureSprayStart)
    dw lo16(WorldPictureSpray)
    dw lo16(WorldBreakupStart)
    dw lo16(WorldBreakupStep)
    dw lo16(WorldLoneFlyerStart)
    dw lo16(WorldLoneFlyerStep)
    dw lo16(WorldPictureFlyAway)
    dw lo16(WorldBeamPuffsStart)
    dw lo16(WorldBeamPuffsStep)
    dw lo16(WorldAirshipAwayStart)
    dw lo16(WorldAirshipAwayStep)
    dw lo16(WorldSpritePicturesLoad)
