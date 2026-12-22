; Battle animations: how a slot's pictures are shown, and the pose a member is held in.

; @routine C1:F268 BattleGfxAnimSetPriority
; WHAT IT DOES: Script command: sets the priority of the slot's sprites.
; HOW: Clears bits 4 and 5 of $6F86 and sets the parameter's bits.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F268, $C1F203)
BattleGfxAnimSetPriority:
    ldx.w animation_slot
    lda.w slot_layers,x
    and.b #$CF
    ora.b [anim_script_at]
    sta.w slot_layers,x
    rts

; @routine C1:F28D BattleGfxAnimSetBehindByHand
; WHAT IT DOES: Script command: puts the slot's pictures behind its owner or in front of
; him, by the side he stands on and the hand he strikes with.
; HOW: $64E7 not 0 means behind. The parameter's low bit is for side 0 and hand 0; it is
; exchanged when just one of the two is 1. Bit 6 says in front in any case, bit 7 behind.
; Nothing happens for an enemy.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the value set, or the enemy's number; the slot.
    %at($C1F28D, $C1F228)
BattleGfxAnimSetBehindByHand:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L3
    tay
    lda.b [anim_script_at]
    and.b #$01
    sta.b display_scratch_1
    lda.b [anim_script_at]
    bmi .L2
    and.b #$40
    beq .L1
    tdc
    bra .L2
.L1:
    lda.w member_facing_right,y
    eor.w slot_hand,x
    and.b #$01
    eor.b display_scratch_1
.L2:
    sta.w slot_behind,x
.L3:
    rts

; @routine C1:F2C9 BattleGfxAnimTurnByTargetSide
; WHAT IT DOES: Script command: mirrors the slot's pictures by the side the target stands on.
; HOW: Two parameters, for side 0 and side 1; the bits set in it are turned over in
; $6F87. Nothing happens for an enemy.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1F2C9, $C1F264)
BattleGfxAnimTurnByTargetSide:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L3
    tay
    lda.w member_facing_right,y
    and.b #$01
    bne .L1
    lda.b [anim_script_at]
    sta.b display_scratch_1
    bra .L2
.L1:
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b display_scratch_1
.L2:
    lda.w slot_facing,x
    eor.b display_scratch_1
    sta.w slot_facing,x
.L3:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C1:F2F4 BattleGfxAnimTurnPictures
; WHAT IT DOES: Script command: mirrors the slot's pictures.
; HOW: The bits set in the parameter are turned over in $6F87.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F2F4, $C1F28F)
BattleGfxAnimTurnPictures:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.b display_scratch_1
    lda.w slot_facing,x
    eor.b display_scratch_1
    sta.w slot_facing,x
    rts

; @routine C1:F304 BattleGfxAnimPictureByTargetSide
; WHAT IT DOES: Script command: shows one of two pictures, by the side the target stands on.
; HOW: Two parameters, for side 0 and side 1. The one chosen is left at $9B, where the
; script's reader takes it as the picture in place of the byte it has reached, which is
; the second parameter. For an enemy $9B stays 0, and the reader goes on with the second
; parameter as a picture or a command.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1F304, $C1F29F)
BattleGfxAnimPictureByTargetSide:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L2
    tay
    lda.w member_facing_right,y
    and.b #$01
    bne .L1
    lda.b [anim_script_at]
    sta.b script_picture_forced
    bra .L2
.L1:
    ldy.w #$0001
    lda.b [anim_script_at],y
    sta.b script_picture_forced
.L2:
    rts

; @routine C1:F322 BattleGfxAnimSetPicturesBehind
; WHAT IT DOES: Script command: puts the slot's pictures behind the figure or in front.
; HOW: The parameter's low bit goes to $64E7; 1 is behind.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F322, $C1F2BD)
BattleGfxAnimSetPicturesBehind:
    ldx.w animation_slot
    lda.b [anim_script_at]
    and.b #$01
    sta.w slot_behind,x
    rts

; @routine C1:F32D BattleGfxAnimSetBehindByTargetSide
; WHAT IT DOES: Script command: puts the slot's pictures behind the target or in front of
; him, by the side he stands on.
; HOW: As the command that goes by the owner's side, but the hand does not count. Nothing
; happens for an enemy.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the value set, or the enemy's number; the slot.
    %at($C1F32D, $C1F2C8)
BattleGfxAnimSetBehindByTargetSide:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L3
    tay
    lda.b [anim_script_at]
    and.b #$01
    sta.b display_scratch_1
    lda.b [anim_script_at]
    bmi .L2
    and.b #$40
    beq .L1
    tdc
    bra .L2
.L1:
    lda.w member_facing_right,y
    and.b #$01
    eor.b display_scratch_1
.L2:
    sta.w slot_behind,x
.L3:
    rts

; @routine C1:F352 BattleGfxAnimPoseTarget
; WHAT IT DOES: Script command: holds the target in a pose.
; HOW: Picks the target and goes on as the command for the owner does.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1F352, $C1F2ED)
BattleGfxAnimPoseTarget:
    ldx.w animation_slot
    lda.w slot_target,x
    bra BattleGfxAnimPoseMember

; @routine C1:F35A BattleGfxAnimPoseOwner
; WHAT IT DOES: Script command: holds the slot's owner in a pose.
; HOW: Picks the owner and runs on.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1F35A, $C1F2F5)
BattleGfxAnimPoseOwner:
    ldx.w animation_slot
    lda.w slot_owner,x

; @routine C1:F360 BattleGfxAnimPoseMember
; WHAT IT DOES: Holds a party member in a pose, by the side he stands on and the hand he
; strikes with, and has his figure drawn anew.
; HOW: Two parameters: the first when side and hand are alike, the second when they are
; not. The pose goes to $61C1 of his record, the quarter of the tiles that must be sent to
; $7BAD. Nothing happens for an enemy.
; WAITS: no.
; Entry: figure: his number, high byte 0; slot: the slot; enemy: whether the number has
; its top bit set. Exit: nothing; X still holds the slot.
    %at($C1F360, $C1F2FB)
BattleGfxAnimPoseMember:
    bmi .L1
    sta.b display_scratch_1
    tay
    lda.w member_facing_right,y
    eor.w slot_hand,x
    and.b #$01
    tay
    lda.b [anim_script_at],y
    sta.b display_scratch_2
    lda.b display_scratch_1
    and.b #$03
    sta.w tile_quarter_asked
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b display_scratch_2
    sta.w member_forced_pose,y
.L1:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts

; @routine C1:F7C6 BattleGfxAnimSetPictureTime
; WHAT IT DOES: Script command: sets how many frames each of the slot's pictures stays.
; HOW: The parameter goes to $6A34.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1F7C6, $C1F761)
BattleGfxAnimSetPictureTime:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.w slot_speed,x
    rts

; @routine C1:FC4A BattleGfxAnimSetPictureBits
; WHAT IT DOES: Script command: sets the bits that go with the priority into the
; attributes of the slot's pictures.
; HOW: The parameter goes to $74D5.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1FC4A, $C1FBE5)
BattleGfxAnimSetPictureBits:
    ldx.w animation_slot
    lda.b [anim_script_at]
    sta.w slot_picture_attributes,x
    rts

; @routine C1:FC53 BattleGfxAnimFaceAsTarget
; WHAT IT DOES: Script command: mirrors the slot's pictures, or not, by the way the target
; looks.
; HOW: Bit 6 of $6F87 is set when the target's side is 1; for an enemy that is his facing,
; turned if he is mirrored, counted the other way round. The other bits are cleared. No
; parameter, so the pointer goes back one.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1FC53, $C1FBEE)
BattleGfxAnimFaceAsTarget:
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L1
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.w enemy_mirror_now,y
    eor.b #$01
    bra .L2
.L1:
    tay
    lda.w member_facing_right,y
.L2:
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    and.b #$40
    sta.w slot_facing,x
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts
