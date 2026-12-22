/* weapon_effects.c: what a weapon's animation needs of the screen: colours added to one another, and echoes that trail
   behind it. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"

/*
 * @routine C1:C239 BattleGfxFillColourArithmetic
 * WHAT IT DOES: Gives all rows of the battle's picture one setting of what is added to what, and picks the layers that
 * are on the second screen. The rows' own colours stay.
 */
void BattleGfxFillColourArithmetic(const LineBlend *blend, u8 sub_layers)
{
    for (int line = 0; line < BATTLE_PICTURE_LINES; line++) {
        u16 fixed = line_blend[line].fixed;

        line_blend[line] = *blend;
        line_blend[line].fixed = fixed;
    }
    battle_sub_layers = sub_layers;
}

static void set_records(u8 records)
{
    effect_records_enemy = records;
    effect_records_member = records;
}

/* Two echoes of a slot in the next two: they start 2 and 4 frames after it. */
static void add_echoes(AnimSlot *slot)
{
    enum { ECHOES = 2, ECHO_DELAY = 2, RECORDS_WITH_ECHOES = 5 };

    for (int echo = 1; echo <= ECHOES; echo++) {
        slot[echo] = *slot;
        slot[echo].countdown = (u8)(slot->countdown + echo * ECHO_DELAY);
    }
    set_records(RECORDS_WITH_ECHOES);
}

/* Whether a thrown weapon's picture is to be turned about: a member throws it at a member. When the monsters stand
   between them, only if both are on the same side of them. */
static bool thrown_among_members(const AnimSlot *slot)
{
    if (slot->owner >= MEMBERS || slot->target >= MEMBERS) {
        return false;
    }
    return sides_stand != STAND_MONSTERS_BETWEEN || (slot->owner < 2) == (slot->target < 2);
}

/*
 * @routine C1:C266 BattleGfxSetUpWeaponEffect
 * @routine C1:C270 BattleGfxWeaponEffectTable
 * @routine C1:C27A BattleGfxWeaponPlain
 * @routine C1:C283 BattleGfxWeaponShineThrough
 * @routine C1:C296 BattleGfxWeaponHitEchoes
 * @routine C1:C30F BattleGfxWeaponSwingEchoes
 * @routine C1:C370 BattleGfxWeaponOverSprites
 * WHAT IT DOES: Sets the screen up for the kind of effect the weapon has.
 * HOW: The hit on layer 1 may shine through what is behind; the hit may have two echoes, for a thrown weapon that flies
 * from one figure to the other, or the swing may; layer 2 may shine on the sprites.
 */
void BattleGfxSetUpWeaponEffect(void)
{
    enum { SHINES_THROUGH, HIT_ECHOES, PLAIN, SWING_ECHOES, OVER_SPRITES };
    enum { RECORDS_PLAIN = 2 };
    static const LineBlend layer_1_shines = { .layers = SHOW_1, .with_sub = true };
    static const LineBlend layer_2_shines = { .layers = SHOW_2, .with_sub = true };

    switch (weapon_animation.effect) {
    case SHINES_THROUGH:
        BattleGfxFillColourArithmetic(&layer_1_shines, SHOW_2 | SHOW_SPRITES);
        set_records(RECORDS_PLAIN);
        break;
    case HIT_ECHOES:
        if (thrown_among_members(anim_slot)) {
            anim_slot->facing ^= FACING_MIRRORED;
        }
        add_echoes(anim_slot);
        break;
    case PLAIN:
        set_records(RECORDS_PLAIN);
        break;
    case SWING_ECHOES:
        add_echoes(anim_slots_of(BattleGfxWhoActs()));
        BattleGfxFillColourArithmetic(&layer_2_shines, SHOW_SPRITES);
        break;
    case OVER_SPRITES:
        BattleGfxFillColourArithmetic(&layer_2_shines, SHOW_SPRITES);
        set_records(RECORDS_PLAIN);
        break;
    }
}
