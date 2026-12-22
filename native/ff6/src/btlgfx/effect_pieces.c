/* effect_pieces.c: the sprites of weapons and effects that belong to somebody in the battle, before and behind him. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"

/* How many of a group's slots to go through: two in every other frame while the effect has them take turns. */
static u8 slots_wanted(u8 slots)
{
    enum { IN_TURNS = 2 };

    return effect_records_in_turns && (battle_frames & 1) != 0 && slots > IN_TURNS ? IN_TURNS : slots;
}

/*
 * @routine C1:26A7 BattleGfxDrawPiece
 * WHAT IT DOES: Puts one slot's picture among the frame's sprites.
 */
static void draw_piece(const AnimSlot *slot)
{
    const AnimFrame *frame = &anim_frames[slot->shown.mirrored][slot->shown.picture];
    Sprite *sprites = battle_sprites_take(frame->count);

    for (unsigned i = 0; i < frame->count; i++) {
        const SpritePart *part = &frame->parts[i];

        sprites[i] = (Sprite){
            .x = (s16)(slot->shown.x + part->x),
            .y = (s16)(slot->shown.y + part->y),
            .tile = slot->shown.tile + part->tile,
            .palette = slot->shown.palette,
            .priority = slot->shown.priority,
            .hflip = part->hflip,
            .vflip = part->vflip,
            .large = false,
            .shown = true
        };
    }
}

/*
 * @routine C1:2666 BattleGfxDrawGroupBefore
 * WHAT IT DOES: Draws those slots of a group that lie before the figure and not on a layer.
 */
void BattleGfxDrawGroupBefore(u8 first_slot, u8 slots)
{
    unsigned end = first_slot + slots_wanted(slots);

    for (unsigned at = first_slot; at < end; at++) {
        const AnimSlot *slot = &anim_slots[at];

        if (slot->shown.on && !slot->shown.behind && !slot->on_layer_1 && !slot->on_layer_3) {
            draw_piece(slot);
        }
    }
}

/*
 * @routine C1:2605 BattleGfxDrawGroupBehind
 * WHAT IT DOES: Draws those slots of a group that lie behind the figure.
 */
static void draw_group_behind(u8 first_slot, u8 slots)
{
    unsigned end = first_slot + slots_wanted(slots);

    for (unsigned at = first_slot; at < end; at++) {
        const AnimSlot *slot = &anim_slots[at];

        if (slot->shown.on && slot->shown.behind) {
            draw_piece(slot);
        }
    }
}

/*
 * @routine C1:263F BattleGfxDrawPiecesBefore
 * WHAT IT DOES: Draws the pieces of an effect that lie before a figure.
 * HOW: They are in the figure's own slots, but for a list of blows. One animation then plays on several targets, and
 * each group of slots belongs to the target of its place in the list.
 */
void BattleGfxDrawPiecesBefore(u8 figure, u8 slots)
{
    if (!blow_list_on) {
        BattleGfxDrawGroupBefore(figure * SLOTS_EACH, slots);
        return;
    }
    for (u8 place = 0; place < BATTLERS; place++) {
        if (blow_targets[place] == figure) {
            BattleGfxDrawGroupBefore(place * SLOTS_EACH, slots);
        }
    }
}

/*
 * @routine C1:25DE BattleGfxDrawPiecesBehind
 * WHAT IT DOES: Draws the pieces of an effect that lie behind a figure: as before it.
 */
void BattleGfxDrawPiecesBehind(u8 figure, u8 slots)
{
    if (!blow_list_on) {
        draw_group_behind(figure * SLOTS_EACH, slots);
        return;
    }
    for (u8 place = 0; place < BATTLERS; place++) {
        if (blow_targets[place] == figure) {
            draw_group_behind(place * SLOTS_EACH, slots);
        }
    }
}
