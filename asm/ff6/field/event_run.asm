; Running the event script: the waits that hold it up, fetching a command, and
; the first group of commands, which give an object a script of its own.

; @routine C0:989D EventReset
; WHAT IT DOES: Leaves no event running: the event pointer goes to the first
; byte of the event scripts, and nothing is waited for.
; HOW: The pointer $E5 and the return address under it at $0594 both become
; CA:0000, the call depth $E8 and the pause $E3 become 0, the object awaited is
; none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0989D, $C097D2)
EventReset:
    ldx.b zero_word
    stx.b event_pause
    stx.b event_stack_depth
    ldx.w #$0000
    stx.b event_pointer
    lda.b #$CA
    sta.b event_pointer+2
    ldx.w #$0000
    stx.w event_stack_return
    lda.b #$CA
    sta.w event_stack_return+2
    lda.b #$01
    sta.l bank0(event_stack_repeats)
    lda.b #$80
    sta.b event_wait_object
    stz.b event_wait_for
    rts

; @routine C0:9A5A EventFrame
; WHAT IT DOES: The event script's turn in a frame of the field.
; HOW: Counts the frame in $47. Every fourth frame, or every one while $58 is
; set, and never while a map change waits in $84, the list of objects to deal
; with is made anew. Then the script runs on.
; WAITS: no.
; Entry: A's high byte, zero in practice, goes on. Exit: A as the script left it.
    %at($C09A5A, $C0998F)
EventFrame:
    inc.b object_frame_count
    lda.b map_wanted
    bne EventRun
    lda.b field_same_map
    bne .L1
    lda.b object_frame_count
    and.b #$03
    bne EventRun
.L1:
    jsr.w ObjectBuildOrder

; @routine C0:9A6D EventRun
; WHAT IT DOES: Runs the event script's next command, unless something it waits
; for is still going on.
; HOW: Held up by, in turn: the pause $E3, which is counted down; $0798; a
; layer's map being drawn anew ($055A to $055C neither 0 nor 5); and what $E1
; names: an object's own script still running, the screen's fade, or the camera
; not yet within one tile of its goal. When the fade is over that wait is
; cleared, but the script goes on only a frame later; the other two go on at
; once, the camera being stopped. Then six bytes from the pointer $E5 go to $EA
; on. Commands below $31 are for an object, $31 to $34 for one of the party,
; and the rest go through the table at C0:98C4. Commands end by coming back here,
; so that many run in one frame.
; WAITS: no; it returns and is called again in the next frame.
; Entry: A, handed back if the pause holds; its high byte, zero in practice,
; goes on. Exit: A as the last command left it.
    %at($C09A6D, $C099A2)
EventRun:
    ldx.b event_pause
    beq .L1
    dex
    stx.b event_pause
    rts
.L1:
    lda.w object_list_stale
    beq .L3
.L2:
    rts
.L3:
    lda.w layer1_redraw_stage
    beq .L4
    cmp.b #$05
    bne .L2
.L4:
    lda.w layer2_redraw_stage
    beq .L5
    cmp.b #$05
    bne .L2
.L5:
    lda.w layer3_redraw_stage
    beq .L6
    cmp.b #$05
    bne .L2
.L6:
    jsr.w EventNoteLeaderAndButton
    lda.b event_wait_for
    bpl .L8
    lda.b event_wait_object
    sta.w WRMPYA
    lda.b #$29
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldy.w RDMPYL
    lda.w object_movement,y
    and.b #$0F
    beq .L7
    rts
.L7:
    lda.b event_wait_for
    and.b #$7F
    sta.b event_wait_for
    bra .L14
.L8:
    lda.b event_wait_for
    and.b #$40
    beq .L10
    lda.b field_fade_step
    beq .L9
    rts
.L9:
    lda.b event_wait_for
    and.b #$BF
    sta.b event_wait_for
    rts
.L10:
    lda.b event_wait_for
    and.b #$20
    beq .L14
    lda.w camera_tile_x
    cmp.w pan_target_x
    beq .L11
    inc a
    cmp.w pan_target_x
    beq .L11
    dec a
    dec a
    cmp.w pan_target_x
    bne .L12
.L11:
    lda.w camera_tile_y
    cmp.w pan_target_y
    beq .L13
    inc a
    cmp.w pan_target_y
    beq .L13
    dec a
    dec a
    cmp.w pan_target_y
    beq .L13
.L12:
    rts
.L13:
    lda.b event_wait_for
    and.b #$DF
    sta.b event_wait_for
    ldx.b zero_word
    stx.w pan_speed_1_x
    stx.w pan_speed_1_y
    stx.w pan_speed_2_x
    stx.w pan_speed_2_y
    stx.w pan_speed_3_x
    stx.w pan_speed_3_y
.L14:
    ldy.w #$0005
    lda.b [event_pointer],y
    sta.b event_parameters+4
    dey
    lda.b [event_pointer],y
    sta.b event_parameters+3
    dey
    lda.b [event_pointer],y
    sta.b event_parameters+2
    dey
    lda.b [event_pointer],y
    sta.b event_parameters+1
    dey
    lda.b [event_pointer],y
    sta.b event_parameters
    dey
    lda.b [event_pointer],y
    sta.b event_command
    cmp.b #$31
    bcs .L15
    jmp.w EventObjectCommand
.L15:
    cmp.b #$35
    bcs .L16
    jmp.w EventStartPartyMemberScript
.L16:
    sec
    sbc.b #$35
    rep #$20
    asl a
    tax
    lda.l event_commands,x
    sta.b field_scratch_pointer
    tdc
    sep #$20
    jmp.w (field_scratch_pointer)

; @routine C0:9B5C EventNextCommand
; WHAT IT DOES: The end of most commands: passes the command's bytes and runs
; the next one in the same frame.
; HOW: Adds to the pointer $E5 and goes back to the runner.
; WAITS: no.
; Entry: A's low byte the command's length. Exit: as the runner's.
    %at($C09B5C, $C09A91)
EventNextCommand:
    clc
    adc.b event_pointer
    sta.b event_pointer
    lda.b event_pointer+1
    adc.b #$00
    sta.b event_pointer+1
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    jmp.w EventRun

; @routine C0:9B70 EventPassCommand
; WHAT IT DOES: The end of commands that let a frame go by: passes the
; command's bytes and leaves the next one for the next frame.
; HOW: Adds to the pointer $E5.
; WAITS: no.
; Entry: A the command's length. Exit: nothing.
    %at($C09B70, $C09AA5)
EventPassCommand:
    clc
    adc.b event_pointer
    sta.b event_pointer
    lda.b event_pointer+1
    adc.b #$00
    sta.b event_pointer+1
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    rts

; @routine C0:9B82 EventBeginLoop
; WHAT IT DOES: Passes the command that begins a loop, and notes where the
; loop's body starts.
; HOW: The moved pointer goes to $E5 and also on the stack of loop starts and
; return places at $05F4; the depth $E8, counted in bytes, goes up by 3.
; WAITS: no.
; Entry: A the command's length. Exit: the new depth (in X), at which the caller
; puts the loop's count.
    %at($C09B82, $C09AB7)
EventBeginLoop:
    ldx.b event_stack_depth
    clc
    adc.b event_pointer
    sta.b event_pointer
    sta.w event_stack_begin,x
    lda.b event_pointer+1
    adc.b #$00
    sta.b event_pointer+1
    sta.w event_stack_begin+1,x
    lda.b event_pointer+2
    adc.b #$00
    sta.b event_pointer+2
    sta.l bank0(event_stack_begin)+2,x
    inx
    inx
    inx
    stx.b event_stack_depth
    rts

; @routine C0:9BA5 EventObjectCommand
; WHAT IT DOES: The commands $00 to $30: gives the object of that number the
; script that follows.
; HOW: The number times 41 is the object's record; the rest is shared with the
; party's commands.
; WAITS: no.
; Entry: A the command. Exit: as the runner's.
    %at($C09BA5, $C09ADA)
EventObjectCommand:
    sta.w WRMPYA
    lda.b #$29
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldy.w RDMPYL

; @routine C0:9BB4 EventGiveObjectScript
; WHAT IT DOES: Sets an object going on the script inside the event, and passes
; that script in the event itself.
; HOW: The object's state at $087C gets 1 in its low four bits, its place in
; the script $0886 becomes 0 and its script pointer $0883 the event pointer plus
; 2. The command's second byte is the script's length, and its top bit says
; that the event is to wait for the object: then $E2 gets the object's number,
; for the party's commands found by dividing the place of its record by 41.
; WAITS: no.
; Entry: Y the object's record. Exit: as the runner's.
    %at($C09BB4, $C09AE9)
EventGiveObjectScript:
    lda.w object_movement,y
    and.b #$F0
    ora.b #$01
    sta.w object_movement,y
    tdc
    sta.w object_steps_left,y
    lda.b event_pointer
    clc
    adc.b #$02
    sta.w object_script,y
    lda.b event_pointer+1
    adc.b #$00
    sta.w object_script+1,y
    lda.b event_pointer+2
    adc.b #$00
    sta.w object_script+2,y
    lda.b event_parameters
    bpl .L2
    lda.b event_command
    cmp.b #$31
    bcc .L1
    sec
    sbc.b #$31
    asl a
    tay
    ldx.w leader_object,y
    stx.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
.L1:
    sta.b event_wait_object
    lda.b #$80
    sta.b event_wait_for
.L2:
    lda.b event_parameters
    and.b #$7F
    inc a
    inc a
    jmp.w EventNextCommand

; The jump table of EventRun.
    %at($C098C4, $C097F9)
EventCommandTable:
    dw lo16(EventWaitForObject)
    dw lo16(EventObjectSolid)
    dw lo16(EventObjectSetSprite)
    dw lo16(EventHoldCamera)
    dw lo16(EventReleaseCamera)
    dw lo16(EventGivePlayerControl)
    dw lo16(EventTakePlayerControl)
    dw lo16(EventSetPartyPlaces)
    dw lo16(EventObjectCreate)
    dw lo16(EventObjectDelete)
    dw lo16(EventAssignToParty)
    dw lo16(EventSetUpCharacter)
    dw lo16(EventObjectShow)
    dw lo16(EventObjectHide)
    dw lo16(EventObjectSetPalette)
    dw lo16(EventObjectSetVehicle)
    dw lo16(EventRefreshPartyObjects)
    dw lo16(EventSetActiveParty)
    dw lo16(EventPartyFrontMemberLeads)
    dw lo16(EventShowText)
    dw lo16(EventHoldForTextEnd)
    dw lo16(EventHoldForTextKey)
    dw lo16(EventShowTextAndHold)
    dw lo16(EventBattleReturnToCameraGoal)
    dw lo16(EventBattle)
    dw lo16(EventBattleAsSet)
    dw lo16(EventReloadSavedGame)
    dw lo16(EventTintBackgrounds)
    dw lo16(EventTintBackgroundRange)
    dw lo16(EventTintSprites)
    dw lo16(EventTintSpriteRange)
    dw lo16(EventStopColourMath)
    dw lo16(EventFlashScreen)
    dw lo16(EventAddColour)
    dw lo16(EventSubtractColour)
    dw lo16(EventShakeScreen)
    dw lo16(EventFadeInAtSpeed)
    dw lo16(EventFadeOutAtSpeed)
    dw lo16(EventStopFade)
    dw lo16(EventHoldForFade)
    dw lo16(EventScrollLayer1)
    dw lo16(EventScrollLayer2)
    dw lo16(EventScrollLayer3)
    dw lo16(EventLoadPalette)
    dw lo16(EventColoursToOneShade)
    dw lo16(EventMosaic)
    dw lo16(EventSpotlight)
    dw lo16(EventMovingTilesFrame)
    dw lo16(EventMovingTilesSpeed)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventChangeMapWithFade)
    dw lo16(EventChangeMap)
    dw lo16(EventSetParentMap)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventScrollLayer1Exact)
    dw lo16(EventScrollLayer2Exact)
    dw lo16(EventScrollLayer3Exact)
    dw lo16(EventChangeTilesNow)
    dw lo16(EventChangeTiles)
    dw lo16(EventShowTileChanges)
    dw lo16(EventStay)
    dw lo16(EventRaiseToAverageLevel)
    dw lo16(EventObjectPassThrough)
    dw lo16(EventSetPartyMap)
    dw lo16(EventObjectSetScript)
    dw lo16(EventRestoreParty)
    dw lo16(EventObjectTouchOn)
    dw lo16(EventObjectTouchOff)
    dw lo16(EventPlaceParty)
    dw lo16(EventSetCharacterName)
    dw lo16(EventGiveItem)
    dw lo16(EventTakeItem)
    dw lo16(EventRestorePartyOne)
    dw lo16(EventStay)
    dw lo16(EventGiveMoney)
    dw lo16(EventTakeMoney)
    dw lo16(EventGiveEsper)
    dw lo16(EventTakeEsper)
    dw lo16(EventClearStatus)
    dw lo16(EventSetStatus)
    dw lo16(EventToggleStatus)
    dw lo16(EventChangeHitPoints)
    dw lo16(EventChangeMagicPoints)
    dw lo16(EventTakeOffEquipment)
    dw lo16(EventTreasureBattle)
    dw lo16(EventTeachAllSwordSkills)
    dw lo16(EventTeachLastBlitz)
    dw lo16(EventWait15)
    dw lo16(EventWait30)
    dw lo16(EventWait45)
    dw lo16(EventWait60)
    dw lo16(EventWait120)
    dw lo16(EventFadeIn)
    dw lo16(EventFadeOut)
    dw lo16(EventNameCharacter)
    dw lo16(EventChooseParties)
    dw lo16(EventColosseumMenu)
    dw lo16(EventOpenShop)
    dw lo16(EventEquipCharacter)
    dw lo16(EventLastBattleOrder)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStartTimer)
    dw lo16(EventStopTimer)
    dw lo16(EventHideSpareSprites)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventLightOff)
    dw lo16(EventLightOn)
    dw lo16(EventCutsceneThird)
    dw lo16(EventCutsceneFirst)
    dw lo16(EventCutsceneSecond)
    dw lo16(EventLoadMenu)
    dw lo16(EventStartLoadedGame)
    dw lo16(EventCutsceneFourth)
    dw lo16(EventWorldSceneFirst)
    dw lo16(EventColosseumBattle)
    dw lo16(EventLoopBegin)
    dw lo16(EventLoopEnd)
    dw lo16(EventCall)
    dw lo16(EventCallTimes)
    dw lo16(EventWaitFrames)
    dw lo16(EventWaitQuarters)
    dw lo16(EventJumpByAnswer)
    dw lo16(EventJumpIfBattleFlagClear)
    dw lo16(EventBattleFlagSet)
    dw lo16(EventBattleFlagClear)
    dw lo16(EventEndingScene)
    dw lo16(EventTheEnd)
    dw lo16(EventLoopEndIfFlag)
    dw lo16(EventJumpByChance)
    dw lo16(EventCallByCase)
    dw lo16(EventWorldSceneSecond)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAny)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventJumpIfAll)
    dw lo16(EventFlagSet0xx)
    dw lo16(EventFlagClear0xx)
    dw lo16(EventFlagSet1xx)
    dw lo16(EventFlagClear1xx)
    dw lo16(EventFlagSet2xx)
    dw lo16(EventFlagClear2xx)
    dw lo16(EventFlagSet3xx)
    dw lo16(EventFlagClear3xx)
    dw lo16(EventFlagSet4xx)
    dw lo16(EventFlagClear4xx)
    dw lo16(EventFlagSet5xx)
    dw lo16(EventFlagClear5xx)
    dw lo16(EventFlagSet6xx)
    dw lo16(EventFlagClear6xx)
    dw lo16(EventAskWhoIsHere)
    dw lo16(EventAskWhoExists)
    dw lo16(EventAskFirstRoster)
    dw lo16(EventAskSecondRoster)
    dw lo16(EventAskWhoLeads)
    dw lo16(EventAskWhoIsInParties)
    dw lo16(EventAskWhichParty)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventChoosePicture)
    dw lo16(EventNumberSet)
    dw lo16(EventNumberAdd)
    dw lo16(EventNumberSubtract)
    dw lo16(EventNumberCompare)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventStay)
    dw lo16(EventPlaySongAtVolume)
    dw lo16(EventPlaySong)
    dw lo16(EventFadeInSong)
    dw lo16(EventFadeOutSong)
    dw lo16(EventFadeInLastSong)
    dw lo16(EventPlaySound)
    dw lo16(EventPlaySoundMoving)
    dw lo16(EventSoundRequest)
    dw lo16(EventSongNextPart)
    dw lo16(EventWaitForSoundEnd)
    dw lo16(EventWaitForSongPlace)
    dw lo16(EventWaitForSongEnd)
    dw lo16(EventRestFrame)
    dw lo16(EventStay)
    dw lo16(EventRestFrame)
    dw lo16(EventReturn)
    dw lo16(EventStay)
