/* summon_pictures.c: the new espers and spells of the bonus content: their own tiles, backgrounds and colours, the
   script commands only they have, and how long they take. */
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
    PICTURES_LEVIATHAN = 0x28B, PICTURES_FLOOD = 0x28D, PICTURES_FLOOD_RAIN = 0x28F, PICTURES_NEEDLES = 0x291,
    PICTURES_MORE_NEEDLES = 0x293, PICTURES_EXCALIBUR = 0x295, PICTURES_ENKIDU = 0x299, PICTURES_VALOR = 0x29A,
    PICTURES_DIABOLOS = 0x29E, PICTURES_GRAVIJA = 0x29F, PICTURES_END
};
enum { SPRITE_TILES = 128, LAYER_TILES = 160, BACK_TILES = 192, LETTER_TILES = 128 };
enum { LAYER_3_COLOURS = 16, LAYER_3_COUNT = 4, SET_COLOURS = 16 };

static u8 time_over;                    /* parts of a frame, 256 to one, that the animation is still to be held */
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

/* The sprites' tiles of the loaded animation. */
Flow summon_send_sprites(void)
{
    static const u8 blocks[PICTURES_END - PICTURES_LEVIATHAN] = {
        [PICTURES_LEVIATHAN - PICTURES_LEVIATHAN] = 1 + SUMMON_LEVIATHAN_SPRITES,
        [PICTURES_FLOOD - PICTURES_LEVIATHAN] = 1 + SUMMON_FLOOD_SPRITES,
        [PICTURES_NEEDLES - PICTURES_LEVIATHAN] = 1 + SUMMON_NEEDLES_SPRITES,
        [PICTURES_MORE_NEEDLES - PICTURES_LEVIATHAN] = 1 + SUMMON_MORE_NEEDLES_SPRITES,
        [PICTURES_EXCALIBUR - PICTURES_LEVIATHAN] = 1 + SUMMON_GILGAMESH_SPRITES,
        [PICTURES_EXCALIBUR + 1 - PICTURES_LEVIATHAN] = 1 + SUMMON_GILGAMESH_SPRITES,
        [PICTURES_EXCALIBUR + 2 - PICTURES_LEVIATHAN] = 1 + SUMMON_GILGAMESH_SPRITES,
        [PICTURES_ENKIDU - PICTURES_LEVIATHAN] = 1 + SUMMON_GILGAMESH_SPRITES,
        [PICTURES_VALOR - PICTURES_LEVIATHAN] = 1 + SUMMON_LEVIATHAN_SPRITES,
        [PICTURES_DIABOLOS - PICTURES_LEVIATHAN] = 1 + SUMMON_DIABOLOS_SPRITES,
        [PICTURES_GRAVIJA - PICTURES_LEVIATHAN] = 1 + SUMMON_GRAVIJA_SPRITES,
    };
    u16 number = animation.sprites;
    u8 found = number >= PICTURES_LEVIATHAN && number < PICTURES_END ? blocks[number - PICTURES_LEVIATHAN] : 0;

    if (found == 0) {
        return BattleGfxSendSpriteTiles(&anim_pictures[number]);
    }
    return BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_ANIMATION, tiles_of((SummonTiles)(found - 1)), SPRITE_TILES);
}

/* Layer 1's. A summon with a background gets them with that. */
Flow summon_send_layer_1(void)
{
    switch (animation.sprites) {
    case PICTURES_FLOOD:
    case PICTURES_GRAVIJA:
        return BattleGfxSendTiles(TILES_ANIMATION, tiles_of(SUMMON_WAVE_TILES), LAYER_TILES);
    case PICTURES_VALOR:
        return BattleGfxSendTiles(TILES_ANIMATION, tiles_of(SUMMON_VALOR_TILES), LAYER_TILES);
    case PICTURES_LEVIATHAN:
    case PICTURES_NEEDLES:
    case PICTURES_MORE_NEEDLES:
    case PICTURES_DIABOLOS:
        return FLOW_DONE;
    default:
        return gilgamesh_plays() ? FLOW_DONE : BattleGfxSendLayer1Tiles(&anim_pictures[animation.layer_1]);
    }
}

/* Layer 3's. */
Flow summon_send_layer_3(void)
{
    if (animation.layer_3 == PICTURES_FLOOD_RAIN) {
        return BattleGfxSendLetters(LETTERS_ANIMATION, tiles_of(SUMMON_FLOOD_LAYER_3), LETTER_TILES);
    }
    return BattleGfxSendLayer3Tiles(&anim_pictures[animation.layer_3]);
}

/* The frames of the needles that fly: one sprite each, of the tiles behind Cactuar's own. */
void summon_list_frames(void)
{
    enum { FIRST = 1, NEEDLES = 3, FIRST_TILE = 8, UP = 32 };

    if (animation.sprites != PICTURES_NEEDLES) {
        return;
    }
    for (u8 way = 0; way < 2; way++) {
        for (u8 n = 0; n < NEEDLES; n++) {
            AnimFrame *frame = &anim_frames[way][FIRST + n];

            frame->count = 1;
            frame->parts[0] = (SpritePart){ .x = -8, .y = -UP, .tile = (u8)(FIRST_TILE + 2 * n) };
        }
    }
}

/* Flood's rain: the picture's tiles are there three times, moved on, so that the drops fall. */
void summon_make_layer_3(void)
{
    enum { ACROSS = 8, DOWN = 0x40 };

    if (animation.layer_3 != PICTURES_FLOOD_RAIN) {
        return;
    }
    for (u8 row = 0; row < 16; row++) {
        for (u8 column = 0; column < 16; column++) {
            Cell cell = layer_3_frame_maps[0].cells[row][column];
            bool drawn = cell.tile != EMPTY_LETTER;

            cell.tile = (u16)(cell.tile + (drawn ? ACROSS : 0));
            layer_3_frame_maps[1].cells[row][column] = cell;
            cell.tile = (u16)(cell.tile + (drawn ? DOWN - ACROSS : 0));
            layer_3_frame_maps[2].cells[row][column] = cell;
        }
    }
}

void summon_layer_3_colours(void)
{
    if (animation.layer_3 == PICTURES_FLOOD_RAIN) {
        load_colours(LAYER_3_COLOURS, SUMMON_FLOOD_LAYER_3_COLOURS, LAYER_3_COUNT);
    }
}

/* ==== before it runs ==== */

/* A new animation begins: nothing of its time is over yet, and how many frames its screen effect waits first. */
u8 summon_frames_before(void)
{
    static const u8 frames[PICTURES_END - PICTURES_LEVIATHAN] = {
        [PICTURES_LEVIATHAN - PICTURES_LEVIATHAN] = 5, [PICTURES_FLOOD - PICTURES_LEVIATHAN] = 23,
        [PICTURES_NEEDLES - PICTURES_LEVIATHAN] = 10, [PICTURES_MORE_NEEDLES - PICTURES_LEVIATHAN] = 11,
        [PICTURES_EXCALIBUR - PICTURES_LEVIATHAN] = 12, [PICTURES_EXCALIBUR + 1 - PICTURES_LEVIATHAN] = 12,
        [PICTURES_EXCALIBUR + 2 - PICTURES_LEVIATHAN] = 12, [PICTURES_ENKIDU - PICTURES_LEVIATHAN] = 11,
        [PICTURES_VALOR - PICTURES_LEVIATHAN] = 2, [PICTURES_DIABOLOS - PICTURES_LEVIATHAN] = 7,
    };
    u16 number = animation.sprites;

    time_over = 0;
    return animation.sprites_start && number >= PICTURES_LEVIATHAN && number < PICTURES_END
        ? frames[number - PICTURES_LEVIATHAN] : 0;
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
        SummonTiles sword = animation.sprites == PICTURES_ENKIDU ? SUMMON_ENKIDU_SPRITES : SUMMON_SWORD_SPRITES;

        if (BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_ANIMATION, tiles_of(sword), SPRITE_TILES) == FLOW_WAITS) {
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

/* The place behind the command that belongs to this blow of the attack: the first time the first one, then one further
   each time, but none past entry `last`. */
static void jump_by_blow(u8 last)
{
    u8 entry = animation_tiles_kept < last ? animation_tiles_kept : last;

    animation_tiles_kept++;
    anim_script_jump(anim_script + 1 + 2 * entry);
}

/* Script commands: jump by how often the animation has run in this attack. */
void BattleGfxAnimJumpByBlowOf8(void)
{
    jump_by_blow(7);
}

void BattleGfxAnimJumpByBlowOf7(void)
{
    jump_by_blow(animation.sprites == PICTURES_MORE_NEEDLES ? 8 : 6);
}

void BattleGfxAnimJumpByBlowOf5(void)
{
    jump_by_blow(animation.sprites == PICTURES_ENKIDU || diabolos_plays() ? 6 : 4);
}

/* Script command: lets the pictures of the rain take turns, two times each; with a parameter it is the first again. */
void BattleGfxAnimRainPicture(void)
{
    enum { ROUND = 6, TIMES_EACH = 2 };

    if (anim_script[1] != 0) {
        anim_slot->picture_added = 0;
    } else {
        anim_slot->rain_turn = (u8)((anim_slot->rain_turn + 1) % ROUND);
        anim_slot->picture_added = anim_slot->rain_turn / TIMES_EACH;
    }
    anim_script++;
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

    BattleGfxAnimKeepFlight(seen_place(slot->start_x), seen_place(slot->start_y), anim_script[1], anim_script[2]);
    anim_script += 2;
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

/* Whether a layer's script is between two of its places, counted from its beginning. */
static bool script_between(u8 slot, u16 pictures, u16 from, u16 to)
{
    const u8 *script = anim_script_of(pictures), *at = anim_slots[slot].script;

    return at != NULL && at >= script + from && at < script + to;
}

/* How much longer than a frame each frame of the summon lasts, in 256ths. The slow parts are known by their sound. */
static u16 frame_share_over(void)
{
    enum { WHOLE = 256 };
    enum { LEVIATHAN_WAVE = 0x28C, VALOR_LAYER = 0x29B, GRAVIJA_LAYER = 0x2A0, GRAVIJA_LAYER_LENGTH = 0xCD };
    u8 sound = BattleGfxLastSound();

    switch (animation.sprites) {
    case PICTURES_LEVIATHAN:
        return sound == 0x3F ? 40 : sound == 0xFF ? 96
            : sound != 0x27 ? 0 : script_between(SLOT_LAYER_3, LEVIATHAN_WAVE, 0, 0x2A) ? 198 : 130;
    case PICTURES_FLOOD:
        return sound == 0x5F ? 27 : 0;
    case PICTURES_NEEDLES:
        return sound == 0x46 ? 125 : 0;
    case PICTURES_MORE_NEEDLES:
        return sound == 0x46 ? 155 : sound == 0x2B ? 129 : 0;
    case PICTURES_VALOR:
        return script_between(SLOT_LAYER_1, VALOR_LAYER, 8, 20) ? WHOLE : 0;
    case PICTURES_DIABOLOS:
        return sound == 0x46 ? 125 : sound == 0x32 ? 40 : sound == 0x42 ? 30 : sound == 0x23 ? 20 : 0;
    case PICTURES_GRAVIJA:
        return script_between(SLOT_LAYER_1, GRAVIJA_LAYER, 0x69, GRAVIJA_LAYER_LENGTH) ? 135 : 0;
    default:
        return !gilgamesh_plays() ? 0 : sound == 0x46 ? 54 : sound == 0xCB ? 14 : 0;
    }
}

/* After each frame of an animation: whether one more passes before it goes on. */
bool summon_frame_over(void)
{
    u16 share = (u16)(time_over + frame_share_over());

    time_over = (u8)share;
    return share > 0xFF;
}

void summon_pictures_start(void)
{
    time_over = 0;
    ball_shown = false;
}
