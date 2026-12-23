/* summon_pictures.c: the new espers and spells of the bonus content: their own tiles, backgrounds and colours, the
   script commands only they have. */
#include <string.h>

#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "data/bonus_tables.h"
#include "system/state.h"

/* The animations of anim_pictures that are told apart here. */
enum {
    PICTURES_LEVIATHAN = 651, PICTURES_NEEDLES = 654, PICTURES_MORE_NEEDLES = 656, PICTURES_DIABOLOS = 660,
    PICTURES_EXCALIBUR = 662, PICTURES_ENKIDU = 666, PICTURES_FLOOD = 670
};
enum { SPRITE_TILES = 128, BACK_TILES = 192, LETTER_TILES = 128 };
enum { LAYER_3_COLOURS = 16, LAYER_3_COUNT = 4, SET_COLOURS = 16 };

static bool ball_shown;

/* Gilgamesh, whichever sword he draws. */
static bool gilgamesh_plays(void)
{
    return animation.sprites >= PICTURES_EXCALIBUR && animation.sprites <= PICTURES_ENKIDU;
}

bool diabolos_plays(void)
{
    return animation.sprites == PICTURES_DIABOLOS;
}

/* ==== tiles and colours ==== */

static const Tile *tiles_of(SummonTiles number)
{
    return (const Tile *)block(&summon_tiles, number).at;
}

/* Colours of a set, also into the copy they are brought back from; in the battle's one tint if it is shown so. */
static void load_colours(u16 first, SummonColours set, u16 count)
{
    memcpy(&battle_colours[first], summon_colours[set], count * sizeof *battle_colours);
    if (battle_one_tint) {
        BattleGfxColoursToOneTint(first, count);
    }
    memcpy(&battle_colours_kept[first], &battle_colours[first], count * sizeof *battle_colours);
}

/* The sprites' tiles of the loaded animation. Some of the summons have theirs whole. */
Flow summon_send_sprites(void)
{
    u16 number = animation.sprites;
    SummonTiles whole = number == PICTURES_MORE_NEEDLES ? SUMMON_MORE_NEEDLES_SPRITES
        : diabolos_plays() ? SUMMON_DIABOLOS_SPRITES : SUMMON_GILGAMESH_SPRITES;

    if (number != PICTURES_MORE_NEEDLES && !diabolos_plays() && !gilgamesh_plays()) {
        return BattleGfxSendSpriteTiles(&anim_pictures[number]);
    }
    return BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_ANIMATION, tiles_of(whole), SPRITE_TILES);
}

/* What effect $0D does for each of the summons. */
typedef struct SummonBack { SummonTiles tiles; SummonColours colours; u8 delay, copies; } SummonBack;

static const SummonBack *back_of_summon(void)
{
    static const SummonBack leviathan = { SUMMON_LEVIATHAN_BACK, SUMMON_LEVIATHAN_COLOURS, 3, 7 },
        needles = { SUMMON_NEEDLES_BACK, SUMMON_NEEDLES_COLOURS, 6, 6 },
        more_needles = { SUMMON_MORE_NEEDLES_BACK, SUMMON_MORE_NEEDLES_COLOURS, 3, 7 },
        gilgamesh = { SUMMON_GILGAMESH_BACK, SUMMON_GILGAMESH_COLOURS, 8, 5 },
        diabolos = { SUMMON_DIABOLOS_BACK, SUMMON_DIABOLOS_COLOURS, 8, 5 };

    switch (animation.sprites) {
    case PICTURES_LEVIATHAN: return &leviathan;
    case PICTURES_NEEDLES: return &needles;
    case PICTURES_MORE_NEEDLES: return &more_needles;
    case PICTURES_DIABOLOS: return &diabolos;
    default: return gilgamesh_plays() ? &gilgamesh : NULL;
    }
}

/* Layer 1's. A summon with a background gets them with that. */
Flow summon_send_layer_1(void)
{
    return back_of_summon() != NULL ? FLOW_DONE : BattleGfxSendLayer1Tiles(&anim_pictures[animation.layer_1]);
}

/* ==== before it runs ==== */

/*
 * @routine C2:E9D6 BattleGfxEffectNone
 * WHAT IT DOES: Effect $0D: nothing, but for the new summons: copies of their figure, their background on layer 1 and
 * the colours that go with it. Leviathan has a picture on layer 3 too, and Diabolos shows layer 3 through a window.
 */
Flow BattleGfxEffectNone(void)
{
    enum { START, BACK, LETTERS };
    const SummonBack *back = back_of_summon();
    FlowStep *step;

    if (back == NULL) {
        return FLOW_DONE;
    }
    step = FLOW_ENTER_PLAIN();
    switch (step->at) {
    case START:
        effect_trail(back->delay, back->copies);
        step->at = BACK;
        // fall through
    case BACK:
        if (BattleGfxSendTiles(TILES_ANIMATION, tiles_of(back->tiles), BACK_TILES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        load_colours(COLOURS_LAYER, back->colours, SET_COLOURS);
        step->at = LETTERS;
        // fall through
    case LETTERS:
        if (animation.sprites == PICTURES_LEVIATHAN
            && BattleGfxSendLetters(LETTERS_ANIMATION, tiles_of(SUMMON_LEVIATHAN_LAYER_3), LETTER_TILES)
               == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    if (animation.sprites == PICTURES_LEVIATHAN) {
        load_colours(LAYER_3_COLOURS, SUMMON_LEVIATHAN_LAYER_3_COLOURS, LAYER_3_COUNT);
    } else if (animation.sprites == PICTURES_MORE_NEEDLES) {
        load_colours(COLOURS_ANIMATION, SUMMON_MORE_NEEDLES_SPRITE_COLOURS, SET_COLOURS);
    } else if (gilgamesh_plays()) {
        load_colours(COLOURS_ANIMATION, SUMMON_GILGAMESH_SPRITE_COLOURS, SET_COLOURS);
    } else if (diabolos_plays()) {
        load_colours(COLOURS_ANIMATION, SUMMON_DIABOLOS_SPRITE_COLOURS, SET_COLOURS);
        layers_in_window(SHOW_3, WINDOW_WAVES_LARGE);
        battle_look.layer_3_front = false;
    }
    return flow_done();
}

/* ==== script commands ==== */

/* Script command: begins an orbit of no width at a random angle; the parameter says which angles there are. */
void BattleGfxAnimRandomAngle(void)
{
    anim_slot->orbit_angle = BattleGfxRandom() & anim_script[1];
    anim_slot->distance_gone = 0;
    anim_slot->radius = 0;
    anim_script++;
}

/* Script command: goes over the byte behind it, and does nothing else. */
void BattleGfxAnimSkipByte(void)
{
    anim_script++;
}

/* Script command: brings the second half of the pictures: the sword Gilgamesh draws, or the layer 3 of the record. */
Flow BattleGfxAnimNextTiles(void)
{
    if (gilgamesh_plays()) {
        if (BattleGfxSendSpriteTiles(&anim_pictures[animation.sprites]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxLoadSpriteAnimationColours(animation.sprite_colours);
    } else {
        if (animation.layer_3 != ANIMATION_NONE
            && BattleGfxSendLayer3Tiles(&anim_pictures[animation.layer_3]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        load_colours(LAYER_3_COLOURS, SUMMON_WAVE_LAYER_3_COLOURS, LAYER_3_COUNT);
    }
    anim_script++;
    return FLOW_DONE;
}

/* Script command: shuts the effect's window. Flood's wave is not cut by it from then on. */
void BattleGfxAnimShutWindow(void)
{
    BattleGfxShutWindows();
    if (animation.sprites == PICTURES_FLOOD) {
        windowed_layers &= (u8)~(SHOW_1 | SHOW_2);
    }
}

/* Script command: jumps by how often the animation has run in this attack: the first time to the first place behind it,
   then to one further each time, but to none past the last, whose number is in the command. */
void BattleGfxAnimJumpByBlowTo(void)
{
    u8 last = anim_script[0] & 0x0F;
    u8 entry = animation_tiles_kept < last ? animation_tiles_kept : last;

    animation_tiles_kept++;
    anim_script_jump(anim_script + 1 + 2 * entry);
}

/* Script command: Gilgamesh's second background. */
Flow BattleGfxAnimSecondBack(void)
{
    if (BattleGfxSendTiles(TILES_ANIMATION, tiles_of(SUMMON_GILGAMESH_BACK_2), BACK_TILES) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    load_colours(COLOURS_LAYER, SUMMON_GILGAMESH_COLOURS_2, SET_COLOURS);
    return FLOW_DONE;
}

/*
 * Script command: Diabolos's ball of darkness. It is drawn with sprites from now on, in 16 colours, so that layer 3's
 * picture of it goes.
 */
void BattleGfxAnimBallOfDarkness(void)
{
    windowed_layers = 0;
    load_colours(LAYER_3_COLOURS, SUMMON_DIABOLOS_SPRITE_COLOURS, LAYER_3_COUNT);
    load_colours(COLOURS_BALL, SUMMON_DIABOLOS_SPRITE_COLOURS, SET_COLOURS);
    for (u8 row = 0; row < 16; row++) {
        for (u8 column = 0; column < 16; column++) {
            layer_3_frame_maps[1].cells[row][column] = (Cell){ .tile = EMPTY_LETTER };
        }
    }
}

/* Script command: jumps to one of four places, by the frame that is shown. */
void BattleGfxAnimJumpByFrame(void)
{
    anim_script_jump(anim_script + 1 + 2 * (battle_frames & 3));
}

/* Script command: measures the slot's flight from its start to the place the two parameters say. */
void BattleGfxAnimMeasureToPlace(void)
{
    const AnimSlot *slot = anim_slot;

    BattleGfxAnimKeepFlight(seen_place(slot->start_x), seen_place(slot->start_y), anim_script[0], anim_script[1]);
    anim_script++;
}

/* ==== while it runs ==== */

/* Diabolos's ball: four large sprites in front of everybody, where layer 3's second picture is. */
void summon_draw_ball(void)
{
    enum { HALF = 32, FIRST_TILE = SPRITE_TILES_ANIMATION, ACROSS = 4, DOWN = 0x40, IN_FRONT = 3 };
    s16 x = (s16)(layer_3_picture.at_x - layer_3_picture.middle_x);
    s16 y = (s16)(layer_3_picture.at_y - layer_3_picture.middle_y - 1);
    Sprite *quarter;

    ball_shown = diabolos_plays() && layer_3_picture.map == &layer_3_frame_maps[1].cells[0][0];
    if (!ball_shown) {
        return;
    }
    quarter = battle_sprites_take(4);
    for (u8 n = 0; n < 4; n++) {
        quarter[n] = (Sprite){
            .x = (s16)(x + n % 2 * HALF), .y = (s16)(y + n / 2 * HALF),
            .tile = (u16)(FIRST_TILE + n % 2 * ACROSS + n / 2 * DOWN),
            .palette = PALETTE_ANIMATION, .priority = IN_FRONT, .large = true, .shown = true
        };
    }
}

/* The ball has a palette of its own; the animation's sprites are not seen with it. */
void summon_show_colours(u16 *shown)
{
    if (ball_shown) {
        memcpy(&shown[COLOURS_ANIMATION], &battle_colours[COLOURS_BALL], SET_COLOURS * sizeof *shown);
    }
}

void summon_pictures_start(void)
{
    ball_shown = false;
}
