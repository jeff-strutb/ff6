/* What a weapon's animation needs of the screen: colour arithmetic, and echoes that trail
   behind it. */
#include "ff6.h"

enum {
    SLOT_SIZE = 0x10,
    PASSES_PLAIN = 2,     /* for $7B0E and $7B0F */
    PASSES_ECHOES = 5,
    ECHO_DELAY = 2        /* frames each echo is behind the one before */
};

/*
 * @routine C1:C239 BattleGfxFillColourArithmetic
 * WHAT IT DOES: Gives the lines of the battle picture one setting of the colour
 * arithmetic, and picks the layers on the second screen.
 * HOW: The HDMA table at $8993 has four bytes a line, the second and third being CGWSEL
 * and CGADSUB. Lines 0 to 150 get the word at $10 there, in six runs of 25 lines and one
 * line more. $898E is the TS value of the same lines.
 * WAITS: no.
 * Entry: the layers on the second screen; the two registers' values at $10. Exit: the
 * layers.
 */
u16 BattleGfxFillColourArithmetic(u8 second_screen)
{
    enum { RUN_END = 25 * 4 };
    u16 setting = rd16(display_scratch_1);
    u16 line;

    for (line = 0; line != RUN_END; line += 4) {
        wr16(colour_math_lines + line, setting);
        wr16(fixed_colour_lines + 98 + line, setting);
        wr16(fixed_colour_lines + 198 + line, setting);
        wr16(fixed_colour_lines + 298 + line, setting);
#if JP
        wr16(fixed_colour_lines + VER(350, 398) + line, setting);
#else
        wr16(fixed_colour_lines + VER(398, 446) + line, setting);
#endif
        wr16(fixed_colour_lines + 498 + line, setting);
    }
#if JP
    wr16(fixed_colour_lines + VER(550, 598), setting);
#else
    wr16(fixed_colour_lines + VER(598, 646), setting);
#endif
    wr8(battle_sub_layers, second_screen);
    return second_screen;
}

static void set_passes(u8 passes)
{
    wr8(effect_records_enemy, passes);
    wr8(effect_records_member, passes);
}

/* The two echoes of a slot start 2 and 4 frames after it. */
static void delay_echoes(u16 slot)
{
    u8 wait = rd8(slot_countdown + slot) + ECHO_DELAY;

    wr8(slot_1_countdown + slot, wait);
    wr8(slot_2_countdown + slot, wait + ECHO_DELAY);
}

/*
 * @routine C1:C266 BattleGfxSetUpWeaponEffect
 * WHAT IT DOES: Sets the screen up for the kind of effect the weapon has.
 * HOW: Bits 0 to 6 of $6270 are the kind, 0 to 4, for the jump table at C1:C270.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: nothing.
 */
void BattleGfxSetUpWeaponEffect(u16 a)
{
    u16 kind = W(HI(a), rd8(weapon_effect_kind) << 1);

    BattleGfxWeaponEffectTable(kind, kind);
}

/*
 * @routine C1:C27A BattleGfxWeaponPlain
 * WHAT IT DOES: Weapon effect 2: nothing special.
 * HOW: Two passes, and the colour arithmetic as it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWeaponPlain(void)
{
    set_passes(PASSES_PLAIN);
}

/*
 * @routine C1:C283 BattleGfxWeaponShineThrough
 * WHAT IT DOES: Weapon effect 0: the first layer, with the hit on it, is added to what is
 * behind.
 * HOW: Colour arithmetic on layer 1 with the second screen, on which are the background
 * and the sprites.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWeaponShineThrough(void)
{
    wr16(display_scratch_1, 0x0102);
    (void)BattleGfxFillColourArithmetic(0x12);
    set_passes(PASSES_PLAIN);
}

/*
 * @routine C1:C296 BattleGfxWeaponHitEchoes
 * WHAT IT DOES: Weapon effect 1: two echoes trail behind the hit, for a thrown weapon that
 * flies from one figure to the other.
 * HOW: The hit's slot, named by $7AF6, is copied into the next two, which start 2 and 4
 * frames later. When a member strikes a member the picture is mirrored first. In a battle
 * with the party on both sides ($201F is 3), members 0 and 1 on one and 2 and 3 on the
 * other, it is mirrored only when both stand on the same side.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWeaponHitEchoes(void)
{
    enum { ENEMY_FIGURE = 0x80, PARTY_ON_BOTH_SIDES = 3, MIRRORED = 0x40 };
    u16 slot = rd16(animation_slot);
    bool turn = false;
    u8 striker;
    u8 struck;
    u8 value;
    u16 i;

    if ((rd8(slot_owner + slot) & ENEMY_FIGURE) == 0 && (rd8(slot_target + slot) & ENEMY_FIGURE) == 0) {
        turn = true;
        if (rd8(battle_formation_kind) == PARTY_ON_BOTH_SIDES) {
            striker = rd8(slot_owner + slot);
            struck = rd8(slot_target + slot);
            turn = (striker < 2) == (struck < 2);
        }
    }
    if (turn) {
        wr8(slot_facing + slot, rd8(slot_facing + slot) ^ MIRRORED);
    }
    for (i = slot; i != (u16)(slot + SLOT_SIZE); i++) {
        value = rd8(slot_picture_shown + i);
        wr8(slot_1_picture_shown + i, value);
        wr8(slot_2_picture_shown + i, value);
        value = rd8(slot_kind + i);
        wr8(slot_1_kind + i, value);
        wr8(slot_2_kind + i, value);
        value = rd8(slot_start_x + i);
        wr8(slot_1_start_x + i, value);
        wr8(slot_2_start_x + i, value);
        value = rd8(slot_offset_x + i);
        wr8(slot_1_offset_x + i, value);
        wr8(slot_2_offset_x + i, value);
    }
    delay_echoes(rd16(animation_slot));
    set_passes(PASSES_ECHOES);
}

/*
 * @routine C1:C30F BattleGfxWeaponSwingEchoes
 * WHAT IT DOES: Weapon effect 3: two echoes trail behind the swing, and the second layer
 * is added to the sprites behind it.
 * HOW: The first slot of the figure that strikes is copied into the next two, which start
 * 2 and 4 frames later. Colour arithmetic on layer 2, with the sprites on the second
 * screen.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: nothing.
 */
void BattleGfxWeaponSwingEchoes(u16 a)
{
    u16 slot;
    u16 value;
    u16 i;

    a = BattleGfxWhoActs(a);
    slot = rd16(battler_slots + W(HI(a), rd8(display_scratch_1) << 1));
    for (i = slot; i != (u16)(slot + SLOT_SIZE); i += 2) {
        value = rd16(slot_picture_shown + i);
        wr16(slot_1_picture_shown + i, value);
        wr16(slot_2_picture_shown + i, value);
        value = rd16(slot_kind + i);
        wr16(slot_1_kind + i, value);
        wr16(slot_2_kind + i, value);
        value = rd16(slot_start_x + i);
        wr16(slot_1_start_x + i, value);
        wr16(slot_2_start_x + i, value);
        value = rd16(slot_offset_x + i);
        wr16(slot_1_offset_x + i, value);
        wr16(slot_2_offset_x + i, value);
    }
    delay_echoes(slot);
    wr16(display_scratch_1, 0x0202);
    (void)BattleGfxFillColourArithmetic(0x10);
    set_passes(PASSES_ECHOES);
}

/*
 * @routine C1:C370 BattleGfxWeaponOverSprites
 * WHAT IT DOES: Weapon effect 4: the second layer is added to the sprites behind it.
 * HOW: Colour arithmetic on layer 2, with the sprites on the second screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWeaponOverSprites(void)
{
    wr16(display_scratch_1, 0x0202);
    (void)BattleGfxFillColourArithmetic(0x10);
    set_passes(PASSES_PLAIN);
}
