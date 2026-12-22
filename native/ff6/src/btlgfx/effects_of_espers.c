/* effects_of_espers.c: the screen effects of the espers. An esper's picture is drawn like an enemy's, from the numbers
   0x180 on. It is shown on layer 1 or as sprites, or turned and scaled on the plane. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "data/btlgfx_effects_tables.h"

enum {
    PICTURE_RAMUH = 0x180, PICTURE_IFRIT = 0x181, PICTURE_SHIVA = 0x182, PICTURE_SIREN = 0x183, PICTURE_TERRATO = 0x184,
    PICTURE_SHOAT = 0x185, PICTURE_MADUIN = 0x186, PICTURE_BISMARK = 0x187, PICTURE_STRAY = 0x188,
    PICTURE_PALIDOR = 0x189, PICTURE_TRITOCH = 0x18A, PICTURE_ODIN = 0x18B, PICTURE_RAIDEN = 0x18C,
    PICTURE_BAHAMUT = 0x18D, PICTURE_ALEXANDER = 0x18E, PICTURE_CRUSADER = 0x18F, PICTURE_RAGNAROK = 0x190,
    PICTURE_KIRIN = 0x191, PICTURE_ZONESEEK = 0x192, PICTURE_CARBUNKL = 0x193, PICTURE_PHANTOM = 0x194,
    PICTURE_SERAPHIM = 0x195, PICTURE_GOLEM = 0x196, PICTURE_UNICORN = 0x197, PICTURE_FENRIR = 0x198,
    PICTURE_STARLET = 0x199, PICTURE_PHOENIX = 0x19A, PICTURE_CRUSADER_2 = 0x19C
};

/* The picture on layer 1, with its colours. */
static Flow show_on_layer(u16 picture)
{
    if (BattleGfxShowPictureLow(picture) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    picture_colours_to_layer();
    return FLOW_DONE;
}

/* The picture as sprites, with its colours. */
static Flow show_as_sprites(u16 picture)
{
    if (BattleGfxShowPictureHigh(picture) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    picture_colours_to_sprites();
    return FLOW_DONE;
}

/* The picture on the plane, with its colours; layer 1's animation has no pictures of its own. */
static Flow show_on_plane(u16 picture, bool folded)
{
    enum { CLEARS, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CLEARS:
        BattleGfxClearForPlane();
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if ((folded ? BattleGfxShowMode7EnemyFolded(picture) : BattleGfxShowMode7Enemy(picture)) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        picture_colours_to_layer();
        BattleGfxClearLayer1Maps();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EAA7 BattleGfxEffectChosenEsper
 * WHAT IT DOES: Effect $79: shows the picture of one of five espers. The attack's record has the choice where others
 * have their sound.
 */
Flow BattleGfxEffectChosenEsper(void)
{
    return show_on_layer(chosen_esper_pictures[animation_own_sound]);
}

/*
 * @routine C2:EB4F BattleGfxEffectCrusader
 * WHAT IT DOES: Effect $74, for Crusader: a picture on the plane, folded, then two as sprites. The whole screen's extra
 * animation runs three times; layer 3 is seen through the window.
 */
Flow BattleGfxEffectCrusader(void)
{
    enum { ON_PLANE, FIRST, SECOND };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ON_PLANE:
        if (show_on_plane(PICTURE_CRUSADER, true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FIRST;
        /* fall through */
    case FIRST:
        if (show_as_sprites(PICTURE_CRUSADER) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SECOND;
        /* fall through */
    case SECOND:
        if (show_as_sprites(PICTURE_CRUSADER_2) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxCopyLooseSlot();
        layers_in_window(SHOW_3, WINDOW_CIRCLE);
        set_effect_records(1);
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EBE1 BattleGfxEffectPhantom
 * WHAT IT DOES: Effect $6D, for Phantom: his picture, and layer 3 seen through a swaying window.
 */
Flow BattleGfxEffectPhantom(void)
{
    if (show_on_layer(PICTURE_PHANTOM) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxEffectSourMouth();
    return FLOW_DONE;
}

/*
 * @routine C2:EBEE BattleGfxEffectTritoch
 * WHAT IT DOES: Effect $6C, for Tritoch: the picture, layer 2 and the sprites added to layers 1 and 3.
 */
Flow BattleGfxEffectTritoch(void)
{
    if (show_as_sprites(PICTURE_TRITOCH) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/* The picture on the plane, and once more as sprites, behind everybody. */
static Flow rider_on_plane(u16 picture)
{
    enum { ON_PLANE, AS_SPRITES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ON_PLANE:
        if (show_on_plane(picture, false) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = AS_SPRITES;
        /* fall through */
    case AS_SPRITES:
        if (show_as_sprites(picture) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        loose_effect_behind = true;
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EBFE BattleGfxEffectRaiden
 * WHAT IT DOES: Effect $6B, for Raiden: the picture on the plane, and once more as sprites, drawn behind everybody.
 */
Flow BattleGfxEffectRaiden(void)
{
    return rider_on_plane(PICTURE_RAIDEN);
}

/*
 * @routine C2:EC1C BattleGfxEffectRagnarok
 * WHAT IT DOES: Effect $6A, for Ragnarok: the picture.
 */
Flow BattleGfxEffectRagnarok(void)
{
    if (show_on_layer(PICTURE_RAGNAROK) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:EC29 BattleGfxEffectGolem
 * WHAT IT DOES: Effect $69, for Golem: the picture, and the animation six times on each target, eight frames apart.
 */
Flow BattleGfxEffectGolem(void)
{
    if (show_on_layer(PICTURE_GOLEM) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_trail(8, 5);
    return FLOW_DONE;
}

/*
 * @routine C2:EC36 BattleGfxEffectStray
 * WHAT IT DOES: Effect $68, for Stray: the picture, and the animation four times at once on each target.
 */
Flow BattleGfxEffectStray(void)
{
    if (show_on_layer(PICTURE_STRAY) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxEffectFire3();
    return FLOW_DONE;
}

/*
 * @routine C2:F020 BattleGfxEffectFenrir
 * WHAT IT DOES: Effect $46, for Fenrir: the picture.
 */
Flow BattleGfxEffectFenrir(void)
{
    if (show_on_layer(PICTURE_FENRIR) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F070 BattleGfxEffectOdin
 * WHAT IT DOES: Effect $45, for Odin: as Raiden's, with his own picture.
 */
Flow BattleGfxEffectOdin(void)
{
    return rider_on_plane(PICTURE_ODIN);
}

/*
 * @routine C2:F08E BattleGfxEffectPalidor
 * WHAT IT DOES: Effect $44, for Palidor: the picture, and animations on the members that start at themselves.
 */
Flow BattleGfxEffectPalidor(void)
{
    if (show_on_layer(PICTURE_PALIDOR) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxStartAtTarget();
    return FLOW_DONE;
}

/*
 * @routine C2:F0C1 BattleGfxEffectMaduin
 * WHAT IT DOES: Effect $43, for Maduin: the picture, layer 3 seen through the window, layer 2 and the sprites added to
 * layer 1.
 */
Flow BattleGfxEffectMaduin(void)
{
    if (show_as_sprites(PICTURE_MADUIN) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F0DD BattleGfxEffectBahamut
 * WHAT IT DOES: Effect $42, for Bahamut: the picture, layer 3 seen through the window, and the animation several times
 * on each target, by how many they are, two frames apart.
 */
Flow BattleGfxEffectBahamut(void)
{
    enum { COPIES, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case COPIES:
        BattleGfxTrailShare(2);
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (show_on_layer(PICTURE_BAHAMUT) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        layers_in_window(SHOW_3, WINDOW_CIRCLE);
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F0F9 BattleGfxEffectStarlet
 * WHAT IT DOES: Effect $41, for Starlet: the picture, layer 2 and the sprites added to layer 1.
 */
Flow BattleGfxEffectStarlet(void)
{
    if (show_as_sprites(PICTURE_STARLET) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F109 BattleGfxEffectSeraphim
 * WHAT IT DOES: Effect $40, for Sraphim: the picture, and the animation four times at once on each target, layers 1 and
 * 2 and the sprites added to layer 3.
 */
Flow BattleGfxEffectSeraphim(void)
{
    if (show_on_layer(PICTURE_SERAPHIM) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxEffectFire3();
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    return FLOW_DONE;
}

/*
 * @routine C2:F119 BattleGfxEffectPhoenix
 * WHAT IT DOES: Effect $3F, for Phoenix: the picture, layer 2 and the sprites added to layer 3.
 */
Flow BattleGfxEffectPhoenix(void)
{
    if (show_as_sprites(PICTURE_PHOENIX) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_3, SHOW_2 | SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F129 BattleGfxEffectUnicorn
 * WHAT IT DOES: Effect $3E, for Unicorn: the picture, layer 1 seen through the window, layer 3 and the sprites added to
 * it. Layer 3 is not in front.
 */
Flow BattleGfxEffectUnicorn(void)
{
    if (show_as_sprites(PICTURE_UNICORN) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_3 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    battle_look.layer_3_front = false;
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F14D BattleGfxEffectKirin
 * WHAT IT DOES: Effect $3D, for Kirin: the picture, layer 1 seen through a tall window, the sprites added to it.
 */
Flow BattleGfxEffectKirin(void)
{
    if (show_as_sprites(PICTURE_KIRIN) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_TALL);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F16B BattleGfxEffectCarbunkl
 * WHAT IT DOES: Effect $3C, for Carbunkl: the picture.
 */
Flow BattleGfxEffectCarbunkl(void)
{
    if (show_as_sprites(PICTURE_CARBUNKL) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F195 BattleGfxEffectAlexander
 * WHAT IT DOES: Effect $3B, for Alexandr: the picture, and the whole screen's extra animation three times. Layer 1 is
 * seen on the first 128 lines only, layer 3 added to it and not in front; whoever has his feet above line 129 stands
 * behind it.
 */
Flow BattleGfxEffectAlexander(void)
{
    if (show_on_layer(PICTURE_ALEXANDER) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_3);
    BattleGfxFiguresOver();
    BattleGfxFiguresAboveUnder(129);
    layers_in_window(SHOW_1, effect_window_shape);
    BattleGfxOpenWindowLines(128);
    BattleGfxCopyLooseSlot();
    battle_look.layer_3_front = false;
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F1FA BattleGfxEffectSiren
 * WHAT IT DOES: Effect $3A, for Siren: the picture, waves of colour from their beginning, and the animation several
 * times on each target, by how many they are, eight frames apart. Layer 1 and the sprites are added to layer 3.
 */
Flow BattleGfxEffectSiren(void)
{
    enum { COPIES, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case COPIES:
        colour_wave_at = 0;
        colour_wave_darkness = 0;
        BattleGfxTrailShare(8);
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (show_on_layer(PICTURE_SIREN) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        effect_blend(SHOW_3, SHOW_1 | SHOW_SPRITES);
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F211 BattleGfxEffectShiva
 * WHAT IT DOES: Effect $39, for Shiva: the picture, layer 2 and the sprites added to layers 1 and 3.
 */
Flow BattleGfxEffectShiva(void)
{
    if (show_as_sprites(PICTURE_SHIVA) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F221 BattleGfxEffectRamuh
 * WHAT IT DOES: Effect $38, for Ramuh: the picture, the sprites added to layer 2.
 */
Flow BattleGfxEffectRamuh(void)
{
    if (show_as_sprites(PICTURE_RAMUH) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_2, SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F231 BattleGfxEffectZoneSeek
 * WHAT IT DOES: Effect $37, for ZoneSeek: the picture on layer 1, the sprites added to layer 2.
 */
Flow BattleGfxEffectZoneSeek(void)
{
    if (show_on_layer(PICTURE_ZONESEEK) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_2, SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F241 BattleGfxEffectBismark
 * WHAT IT DOES: Effect $36, for Bismark: the picture, layer 3 seen through the window, layer 2 and the sprites added to
 * layer 1.
 */
Flow BattleGfxEffectBismark(void)
{
    enum { WINDOW, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WINDOW:
        layers_in_window(SHOW_3, WINDOW_CIRCLE);
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (show_as_sprites(PICTURE_BISMARK) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
        BattleGfxTwoEffectRecords();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F25D BattleGfxEffectTerrato
 * WHAT IT DOES: Effect $35, for Terrato: the picture, layer 1 seen through a flat window, layer 2 and the sprites added
 * to layer 3.
 */
Flow BattleGfxEffectTerrato(void)
{
    enum { WINDOW, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WINDOW:
        layers_in_window(SHOW_1, WINDOW_FLAT);
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (show_as_sprites(PICTURE_TERRATO) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        effect_blend(SHOW_3, SHOW_2 | SHOW_SPRITES);
        BattleGfxTwoEffectRecords();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F27B BattleGfxEffectShoat
 * WHAT IT DOES: Effect $34, for Shoat: the picture, drawn behind everybody.
 */
Flow BattleGfxEffectShoat(void)
{
    if (show_as_sprites(PICTURE_SHOAT) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    loose_effect_behind = true;
    return FLOW_DONE;
}

/*
 * @routine C2:F289 BattleGfxEffectIfrit
 * WHAT IT DOES: Effect $33, for Ifrit: the picture, the sprites added to layer 1.
 */
Flow BattleGfxEffectIfrit(void)
{
    if (show_as_sprites(PICTURE_IFRIT) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_blend(SHOW_1, SHOW_SPRITES);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}
