/* The screen effects of the espers. An esper's picture is drawn like an enemy's, from the
   numbers $180 on, and goes to one of two places in video memory. */
#include "ff6.h"

enum {
    LAYERS_1_2_IN_WINDOW = 0x3C,    /* W12SEL: layer 1 only inside window 2, layer 2 inside 1 */
    LAYERS_3_4_IN_WINDOW = 0xCC,    /* W34SEL: layers 3 and 4 only inside window 2 */
    LAYER_3_FRONT = 0x08            /* in $896F, as BGMODE has it */
};

/* The picture at the start of video memory, with its colours. */
static void show_low(u16 picture)
{
    BattleGfxShowPictureLowFar(picture);
    BattleGfxPictureColoursLow();
}

/* The picture from $2400 of video memory on, with its colours. */
static void show_high(u16 picture)
{
    BattleGfxShowPictureHighFar(picture);
    BattleGfxPictureColoursHigh();
}

/* All windows shut, layer 1 seen only through the window, which gets a shape. */
static void layer1_in_window(u8 shape)
{
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(effect_window_shape, shape);
}

/* The same for layer 3. */
static void layer3_in_window(u8 shape)
{
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, shape);
}

/*
 * @routine C2:EAA7 BattleGfxEffectChosenEsper
 * WHAT IT DOES: Effect $79: shows the picture of one of five espers.
 * HOW: The attack's record has the choice where others have their sound; the list at
 * C2:EA9D has the picture's number.
 * WAITS: for the frames the picture takes.
 * Entry: only the high byte of `kept` counts, 0. Exit: nothing.
 */
void BattleGfxEffectChosenEsper(u16 kept)
{
    u16 entry = W(HI(kept), rd8(animation_own_sound) << 1);

    show_low(rd16(chosen_esper_pictures + entry));
}

/*
 * @routine C2:EB4F BattleGfxEffectCrusader
 * WHAT IT DOES: Effect $74, for Crusader: a picture in mode 7, and two others.
 * HOW: Picture $18F goes to mode 7 folded, then to the upper place, then $19C there too.
 * The third loose slot is copied twice, layer 3 is seen through the window, and one
 * effect record is drawn for each figure.
 * WAITS: for the frames the pictures take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectCrusader(void)
{
    enum { PICTURE = 0x018F, SECOND_PICTURE = 0x019C };

    BattleGfxClearForPlane();
    BattleGfxShowMode7EnemyFolded(PICTURE);
    BattleGfxPictureColoursLow();
    BattleGfxClearLayer1MapsFar();
    show_high(PICTURE);
    show_high(SECOND_PICTURE);
    BattleGfxCopyLooseSlot();
    (void)BattleGfxShutWindows();
    wr8(effect_window_shape, 0);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    BattleGfxSetEffectRecords(1);
}

/*
 * @routine C2:EBE1 BattleGfxEffectPhantom
 * WHAT IT DOES: Effect $6D, for Phantom: his picture, and layer 3 seen through a window of
 * shape 1.
 * HOW: The picture, then effect $03.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectPhantom(void)
{
    show_low(0x0194);
    BattleGfxEffectSourMouth();
}

/*
 * @routine C2:EBEE BattleGfxEffectTritoch
 * WHAT IT DOES: Effect $6C, for Tritoch: the picture, layers 1 and 3 added to the rest.
 * HOW: Upper place; two effect records for each figure.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTritoch(void)
{
    show_high(0x018A);
    BattleGfxBlend13With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EBFE BattleGfxEffectRaiden
 * WHAT IT DOES: Effect $6B, for Raiden: the picture in mode 7, and once more in the upper
 * place.
 * HOW: Clears for mode 7 first. $62B0 has the first loose effect drawn behind everybody.
 * WAITS: for the frames the pictures take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRaiden(void)
{
    enum { PICTURE = 0x018C };

    BattleGfxClearForPlane();
    BattleGfxShowMode7Enemy(PICTURE);
    BattleGfxPictureColoursLow();
    BattleGfxClearLayer1MapsFar();
    show_high(PICTURE);
    inc8(loose_effect_behind);
}

/*
 * @routine C2:EC1C BattleGfxEffectRagnarok
 * WHAT IT DOES: Effect $6A, for Ragnarok: the picture.
 * HOW: Lower place; two effect records for each figure.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRagnarok(void)
{
    show_low(0x0190);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EC29 BattleGfxEffectGolem
 * WHAT IT DOES: Effect $69, for Golem: the picture, and the animation six times on each
 * target.
 * HOW: Lower place; five copies, eight frames apart.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectGolem(void)
{
    show_low(0x0196);
    BattleGfxTrailFiveByEight();
}

/*
 * @routine C2:EC36 BattleGfxEffectStray
 * WHAT IT DOES: Effect $68, for Stray: the picture, and the animation four times at once
 * on each target.
 * HOW: Lower place, then effect $1C.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectStray(void)
{
    show_low(0x0188);
    BattleGfxEffectFire3();
}

/*
 * @routine C2:F020 BattleGfxEffectFenrir
 * WHAT IT DOES: Effect $46, for Fenrir: the picture.
 * HOW: Lower place; two effect records for each figure.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFenrir(void)
{
    show_low(0x0198);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F070 BattleGfxEffectOdin
 * WHAT IT DOES: Effect $45, for Odin: the picture in mode 7, and once more in the upper
 * place.
 * HOW: As Raiden's, with his own picture.
 * WAITS: for the frames the pictures take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectOdin(void)
{
    enum { PICTURE = 0x018B };

    BattleGfxClearForPlane();
    BattleGfxShowMode7Enemy(PICTURE);
    BattleGfxPictureColoursLow();
    BattleGfxClearLayer1MapsFar();
    show_high(PICTURE);
    inc8(loose_effect_behind);
}

/*
 * @routine C2:F08E BattleGfxEffectPalidor
 * WHAT IT DOES: Effect $44, for Palidor: the picture, and animations on the members that
 * start at themselves.
 * HOW: Lower place, then C2:F098.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectPalidor(void)
{
    show_low(0x0189);
    BattleGfxStartAtTarget();
}

/*
 * @routine C2:F0C1 BattleGfxEffectMaduin
 * WHAT IT DOES: Effect $43, for Maduin: the picture, layer 3 seen through the window.
 * HOW: Upper place; layer 2 and the sprites added to layer 1.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMaduin(void)
{
    show_high(0x0186);
    BattleGfxBlend1With2Sprites();
    layer3_in_window(0);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F0DD BattleGfxEffectBahamut
 * WHAT IT DOES: Effect $42, for Bahamut: the picture, layer 3 seen through the window, and
 * the animation several times on each target.
 * HOW: Copies by the number of targets, two frames apart; the picture in the lower place.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBahamut(void)
{
    BattleGfxTrailShare(2);
    show_low(0x018D);
    layer3_in_window(0);
}

/*
 * @routine C2:F0F9 BattleGfxEffectStarlet
 * WHAT IT DOES: Effect $41, for Starlet: the picture, layer 1 mixed with the rest.
 * HOW: Upper place; layer 2 and the sprites added to layer 1.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectStarlet(void)
{
    show_high(0x0199);
    BattleGfxBlend1With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F109 BattleGfxEffectSeraphim
 * WHAT IT DOES: Effect $40, for Sraphim: the picture, and the animation four times at once
 * on each target.
 * HOW: Lower place, effect $1C, then layers 1 and 2 and the sprites added to layer 3.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSeraphim(void)
{
    show_low(0x0195);
    BattleGfxEffectFire3();
    BattleGfxBlend3With12Sprites();
}

/*
 * @routine C2:F119 BattleGfxEffectPhoenix
 * WHAT IT DOES: Effect $3F, for Phoenix: the picture, layer 3 mixed with the rest.
 * HOW: Upper place; layer 2 and the sprites added to layer 3.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectPhoenix(void)
{
    show_high(0x019A);
    BattleGfxBlend3With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F129 BattleGfxEffectUnicorn
 * WHAT IT DOES: Effect $3E, for Unicorn: the picture, layer 1 seen through the window.
 * HOW: Upper place; layer 3 and the sprites added to layer 1, layer 3 not in front.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectUnicorn(void)
{
    show_high(0x0197);
    BattleGfxBlend1With3Sprites();
    layer1_in_window(0);
    clear8(battle_mode_top, LAYER_3_FRONT);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F14D BattleGfxEffectKirin
 * WHAT IT DOES: Effect $3D, for Kirin: the picture, layer 1 seen through a window of shape
 * 4.
 * HOW: Upper place; the sprites added to layer 1.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectKirin(void)
{
    show_high(0x0191);
    BattleGfxBlend1WithSprites();
    layer1_in_window(4);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F16B BattleGfxEffectCarbunkl
 * WHAT IT DOES: Effect $3C, for Carbunkl: the picture.
 * HOW: Upper place; two effect records for each figure.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectCarbunkl(void)
{
    show_high(0x0193);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F195 BattleGfxEffectAlexander
 * WHAT IT DOES: Effect $3B, for Alexandr: the picture, layer 1 three times and seen
 * through a window that is open on the first 128 lines.
 * HOW: Lower place; layer 3 added to layer 1 and not in front. The figures whose feet are
 * above line 129 go behind the animation. The third loose slot is copied twice.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectAlexander(void)
{
    show_low(0x018E);
    (void)BattleGfxBlend1With3();
    (void)BattleGfxFiguresOverFar();
    BattleGfxFiguresAboveUnderFar(0x0081);
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    BattleGfxOpenWindowLines(128 * 4);
    BattleGfxCopyLooseSlot();
    clear8(battle_mode_top, LAYER_3_FRONT);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F1FA BattleGfxEffectSiren
 * WHAT IT DOES: Effect $3A, for Siren: the picture, waves of colour, and the animation
 * several times on each target.
 * HOW: The wave starts at 0; copies by the number of targets, eight frames apart; lower
 * place; layer 1 and the sprites added to layer 3.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSiren(void)
{
    wr8(colour_wave_at, 0);
    wr8(colour_wave_darkness, 0);
    BattleGfxTrailShareByEight();
    show_low(0x0183);
    BattleGfxBlend3With1Sprites();
}

/*
 * @routine C2:F211 BattleGfxEffectShiva
 * WHAT IT DOES: Effect $39, for Shiva: the picture, layers 1 and 3 mixed with the rest.
 * HOW: Upper place; layer 2 and the sprites added to both.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectShiva(void)
{
    show_high(0x0182);
    BattleGfxBlend13With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F221 BattleGfxEffectRamuh
 * WHAT IT DOES: Effect $38, for Ramuh: the picture, the sprites added to layer 2.
 * HOW: Upper place.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRamuh(void)
{
    show_high(0x0180);
    (void)BattleGfxBlend2WithSprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F231 BattleGfxEffectZoneSeek
 * WHAT IT DOES: Effect $37, for ZoneSeek: the picture, the sprites added to layer 2.
 * HOW: Lower place.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectZoneSeek(void)
{
    show_low(0x0192);
    (void)BattleGfxBlend2WithSprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F241 BattleGfxEffectBismark
 * WHAT IT DOES: Effect $36, for Bismark: the picture, layer 3 seen through the window.
 * HOW: Upper place; layer 2 and the sprites added to layer 1.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBismark(void)
{
    wr8(effect_window_shape, 0);
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    show_high(0x0187);
    BattleGfxBlend1With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F25D BattleGfxEffectTerrato
 * WHAT IT DOES: Effect $35, for Terrato: the picture, layer 1 seen through a window of
 * shape 6.
 * HOW: Upper place; layer 2 and the sprites added to layer 3.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTerrato(void)
{
    wr8(effect_window_shape, 6);
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    show_high(0x0184);
    BattleGfxBlend3With2Sprites();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F27B BattleGfxEffectShoat
 * WHAT IT DOES: Effect $34, for Shoat: the picture, drawn behind everybody.
 * HOW: Upper place; $62B0 puts the first loose effect behind.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectShoat(void)
{
    show_high(0x0185);
    inc8(loose_effect_behind);
}

/*
 * @routine C2:F289 BattleGfxEffectIfrit
 * WHAT IT DOES: Effect $33, for Ifrit: the picture, the sprites added to layer 1.
 * HOW: Upper place.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectIfrit(void)
{
    show_high(0x0181);
    BattleGfxBlend1WithSprites();
    BattleGfxTwoEffectRecords();
}
