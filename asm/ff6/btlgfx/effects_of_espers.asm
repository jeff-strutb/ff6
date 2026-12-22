; The screen effects of the espers. An esper's picture is drawn like an enemy's, from the
; numbers $180 on, and goes to one of two places in video memory.

; @routine C2:EAA7 BattleGfxEffectChosenEsper
; WHAT IT DOES: Effect $79: shows the picture of one of five espers.
; HOW: The attack's record has the choice where others have their sound; the list at
; C2:EA9D has the picture's number.
; WAITS: for the frames the picture takes.
; Entry: only the high byte of `kept` counts, 0. Exit: nothing.
    %at($C2EAA7, $C2EA69)
BattleGfxEffectChosenEsper:
    lda.w animation_own_sound
    asl a
    tax
    rep #$20
    lda.l chosen_esper_pictures,x
    tax
    tdc
    sep #$20
    jsl BattleGfxShowPictureLowFar
    jmp.w BattleGfxPictureColoursLow

; @routine C2:EB4F BattleGfxEffectCrusader
; WHAT IT DOES: Effect $74, for Crusader: a picture in mode 7, and two others.
; HOW: Picture $18F goes to mode 7 folded, then to the upper place, then $19C there too.
; The third loose slot is copied twice, layer 3 is seen through the window, and one
; effect record is drawn for each figure.
; WAITS: for the frames the pictures take.
; Entry: nothing. Exit: nothing.
    %at($C2EB4F, $C2EB11)
BattleGfxEffectCrusader:
    jsr.w BattleGfxClearForPlane
    ldx.w #$018F
    phx
    jsl BattleGfxShowMode7EnemyFolded
    jsr.w BattleGfxPictureColoursLow
    jsl BattleGfxClearLayer1MapsFar
    plx
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    ldx.w #$019C
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxCopyLooseSlot
    jsr.w BattleGfxShutWindows
    stz.w effect_window_shape
    lda.b #$CC
    sta.l W34SEL
    lda.b #$01
    jmp.w BattleGfxSetEffectRecords

; @routine C2:EBE1 BattleGfxEffectPhantom
; WHAT IT DOES: Effect $6D, for Phantom: his picture, and layer 3 seen through a window of
; shape 1.
; HOW: The picture, then effect $03.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EBE1, $C2EBA3)
BattleGfxEffectPhantom:
    ldx.w #$0194
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jmp.w BattleGfxEffectSourMouth

; @routine C2:EBEE BattleGfxEffectTritoch
; WHAT IT DOES: Effect $6C, for Tritoch: the picture, layers 1 and 3 added to the rest.
; HOW: Upper place; two effect records for each figure.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EBEE, $C2EBB0)
BattleGfxEffectTritoch:
    ldx.w #$018A
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend13With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:EBFE BattleGfxEffectRaiden
; WHAT IT DOES: Effect $6B, for Raiden: the picture in mode 7, and once more in the upper
; place.
; HOW: Clears for mode 7 first. $62B0 has the first loose effect drawn behind everybody.
; WAITS: for the frames the pictures take.
; Entry: nothing. Exit: nothing.
    %at($C2EBFE, $C2EBC0)
BattleGfxEffectRaiden:
    jsr.w BattleGfxClearForPlane
    ldx.w #$018C
    phx
    jsl BattleGfxShowMode7Enemy
    jsr.w BattleGfxPictureColoursLow
    jsl BattleGfxClearLayer1MapsFar
    plx
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    inc.w loose_effect_behind
    rts

; @routine C2:EC1C BattleGfxEffectRagnarok
; WHAT IT DOES: Effect $6A, for Ragnarok: the picture.
; HOW: Lower place; two effect records for each figure.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2EC1C, $C2EBDE)
BattleGfxEffectRagnarok:
    ldx.w #$0190
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:EC29 BattleGfxEffectGolem
; WHAT IT DOES: Effect $69, for Golem: the picture, and the animation six times on each
; target.
; HOW: Lower place; five copies, eight frames apart.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2EC29, $C2EBEB)
BattleGfxEffectGolem:
    ldx.w #$0196
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jmp.w BattleGfxTrailFiveByEight

; @routine C2:EC36 BattleGfxEffectStray
; WHAT IT DOES: Effect $68, for Stray: the picture, and the animation four times at once
; on each target.
; HOW: Lower place, then effect $1C.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EC36, $C2EBF8)
BattleGfxEffectStray:
    ldx.w #$0188
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jmp.w BattleGfxEffectFire3

; @routine C2:F020 BattleGfxEffectFenrir
; WHAT IT DOES: Effect $46, for Fenrir: the picture.
; HOW: Lower place; two effect records for each figure.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F020, $C2EFE2)
BattleGfxEffectFenrir:
    ldx.w #$0198
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F070 BattleGfxEffectOdin
; WHAT IT DOES: Effect $45, for Odin: the picture in mode 7, and once more in the upper
; place.
; HOW: As Raiden's, with his own picture.
; WAITS: for the frames the pictures take.
; Entry: nothing. Exit: nothing.
    %at($C2F070, $C2F032)
BattleGfxEffectOdin:
    jsr.w BattleGfxClearForPlane
    ldx.w #$018B
    phx
    jsl BattleGfxShowMode7Enemy
    jsr.w BattleGfxPictureColoursLow
    jsl BattleGfxClearLayer1MapsFar
    plx
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    inc.w loose_effect_behind
    rts

; @routine C2:F08E BattleGfxEffectPalidor
; WHAT IT DOES: Effect $44, for Palidor: the picture, and animations on the members that
; start at themselves.
; HOW: Lower place, then C2:F098.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F08E, $C2F050)
BattleGfxEffectPalidor:
    ldx.w #$0189
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow

; @routine C2:F0C1 BattleGfxEffectMaduin
; WHAT IT DOES: Effect $43, for Maduin: the picture, layer 3 seen through the window.
; HOW: Upper place; layer 2 and the sprites added to layer 1.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F0C1, $C2F083)
BattleGfxEffectMaduin:
    ldx.w #$0186
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1With2Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F0DD BattleGfxEffectBahamut
; WHAT IT DOES: Effect $42, for Bahamut: the picture, layer 3 seen through the window, and
; the animation several times on each target.
; HOW: Copies by the number of targets, two frames apart; the picture in the lower place.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F0DD, $C2F09F)
BattleGfxEffectBahamut:
    lda.b #$02
    jsr.w BattleGfxTrailShare
    ldx.w #$018D
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    stz.w effect_window_shape
    rts

; @routine C2:F0F9 BattleGfxEffectStarlet
; WHAT IT DOES: Effect $41, for Starlet: the picture, layer 1 mixed with the rest.
; HOW: Upper place; layer 2 and the sprites added to layer 1.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F0F9, $C2F0BB)
BattleGfxEffectStarlet:
    ldx.w #$0199
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F109 BattleGfxEffectSeraphim
; WHAT IT DOES: Effect $40, for Sraphim: the picture, and the animation four times at once
; on each target.
; HOW: Lower place, effect $1C, then layers 1 and 2 and the sprites added to layer 3.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F109, $C2F0CB)
BattleGfxEffectSeraphim:
    ldx.w #$0195
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jsr.w BattleGfxEffectFire3
    jmp.w BattleGfxBlend3With12Sprites

; @routine C2:F119 BattleGfxEffectPhoenix
; WHAT IT DOES: Effect $3F, for Phoenix: the picture, layer 3 mixed with the rest.
; HOW: Upper place; layer 2 and the sprites added to layer 3.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F119, $C2F0DB)
BattleGfxEffectPhoenix:
    ldx.w #$019A
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend3With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F129 BattleGfxEffectUnicorn
; WHAT IT DOES: Effect $3E, for Unicorn: the picture, layer 1 seen through the window.
; HOW: Upper place; layer 3 and the sprites added to layer 1, layer 3 not in front.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F129, $C2F0EB)
BattleGfxEffectUnicorn:
    ldx.w #$0197
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1With3Sprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    stz.w effect_window_shape
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F14D BattleGfxEffectKirin
; WHAT IT DOES: Effect $3D, for Kirin: the picture, layer 1 seen through a window of shape
; 4.
; HOW: Upper place; the sprites added to layer 1.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F14D, $C2F10F)
BattleGfxEffectKirin:
    ldx.w #$0191
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1WithSprites
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    lda.b #$04
    sta.w effect_window_shape
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F16B BattleGfxEffectCarbunkl
; WHAT IT DOES: Effect $3C, for Carbunkl: the picture.
; HOW: Upper place; two effect records for each figure.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F16B, $C2F12D)
BattleGfxEffectCarbunkl:
    ldx.w #$0193
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F195 BattleGfxEffectAlexander
; WHAT IT DOES: Effect $3B, for Alexandr: the picture, layer 1 three times and seen
; through a window that is open on the first 128 lines.
; HOW: Lower place; layer 3 added to layer 1 and not in front. The figures whose feet are
; above line 129 go behind the animation. The third loose slot is copied twice.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F195, $C2F157)
BattleGfxEffectAlexander:
    ldx.w #$018E
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jsr.w BattleGfxBlend1With3
    jsl BattleGfxFiguresOverFar
    ldx.w #$0081
    jsl BattleGfxFiguresAboveUnderFar
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    ldx.w #$0200
    jsr.w BattleGfxOpenWindowLines
    jsr.w BattleGfxCopyLooseSlot
    lda.w battle_mode_top
    and.b #$F7
    sta.w battle_mode_top
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F1FA BattleGfxEffectSiren
; WHAT IT DOES: Effect $3A, for Siren: the picture, waves of colour, and the animation
; several times on each target.
; HOW: The wave starts at 0; copies by the number of targets, eight frames apart; lower
; place; layer 1 and the sprites added to layer 3.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F1FA, $C2F1BC)
BattleGfxEffectSiren:
    stz.w colour_wave_at
    stz.w colour_wave_darkness
    jsr.w BattleGfxTrailShareByEight
    ldx.w #$0183
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jsr.w BattleGfxBlend3With1Sprites
    rts

; @routine C2:F211 BattleGfxEffectShiva
; WHAT IT DOES: Effect $39, for Shiva: the picture, layers 1 and 3 mixed with the rest.
; HOW: Upper place; layer 2 and the sprites added to both.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F211, $C2F1D3)
BattleGfxEffectShiva:
    ldx.w #$0182
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend13With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F221 BattleGfxEffectRamuh
; WHAT IT DOES: Effect $38, for Ramuh: the picture, the sprites added to layer 2.
; HOW: Upper place.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F221, $C2F1E3)
BattleGfxEffectRamuh:
    ldx.w #$0180
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend2WithSprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F231 BattleGfxEffectZoneSeek
; WHAT IT DOES: Effect $37, for ZoneSeek: the picture, the sprites added to layer 2.
; HOW: Lower place.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F231, $C2F1F3)
BattleGfxEffectZoneSeek:
    ldx.w #$0192
    jsl BattleGfxShowPictureLowFar
    jsr.w BattleGfxPictureColoursLow
    jsr.w BattleGfxBlend2WithSprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F241 BattleGfxEffectBismark
; WHAT IT DOES: Effect $36, for Bismark: the picture, layer 3 seen through the window.
; HOW: Upper place; layer 2 and the sprites added to layer 1.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F241, $C2F203)
BattleGfxEffectBismark:
    stz.w effect_window_shape
    jsr.w BattleGfxShutWindows
    lda.b #$CC
    sta.l W34SEL
    ldx.w #$0187
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F25D BattleGfxEffectTerrato
; WHAT IT DOES: Effect $35, for Terrato: the picture, layer 1 seen through a window of
; shape 6.
; HOW: Upper place; layer 2 and the sprites added to layer 3.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F25D, $C2F21F)
BattleGfxEffectTerrato:
    lda.b #$06
    sta.w effect_window_shape
    jsr.w BattleGfxShutWindows
    lda.b #$3C
    sta.l W12SEL
    ldx.w #$0184
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend3With2Sprites
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:F27B BattleGfxEffectShoat
; WHAT IT DOES: Effect $34, for Shoat: the picture, drawn behind everybody.
; HOW: Upper place; $62B0 puts the first loose effect behind.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2F27B, $C2F23D)
BattleGfxEffectShoat:
    ldx.w #$0185
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    inc.w loose_effect_behind
    rts

; @routine C2:F289 BattleGfxEffectIfrit
; WHAT IT DOES: Effect $33, for Ifrit: the picture, the sprites added to layer 1.
; HOW: Upper place.
; WAITS: for the frames the picture takes, and for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2F289, $C2F24B)
BattleGfxEffectIfrit:
    ldx.w #$0181
    jsl BattleGfxShowPictureHighFar
    jsr.w BattleGfxPictureColoursHigh
    jsr.w BattleGfxBlend1WithSprites
    jmp.w BattleGfxTwoEffectRecords
