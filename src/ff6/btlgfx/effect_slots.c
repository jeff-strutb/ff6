/* The attacks' screen effects: how one is started, and how they multiply and change the
   animation slots of who is struck. Each of the ten figures has eight slots of 16 bytes,
   $80 bytes to a figure; five more at $500 belong to nobody and play on the layers. */
#include "ff6.h"

enum {
    SLOT = 0x10,                /* bytes of a slot */
    FIGURE = 0x80,              /* bytes of a figure's eight slots */
    ALL_FIGURES = 0x0500,       /* and of all ten figures' */
    LOOSE_3 = 0x0520            /* the third of the loose slots */
};

/* The struck figures' animation drawn `copies` times more, each `delay` frames after the
   one before. */
static void trail(u8 delay, u8 copies)
{
    wr8(display_scratch_12, delay);
    BattleGfxCopyTargetSlots(copies);
    BattleGfxSetEffectRecords((u8)(copies + 1));
}

/*
 * @routine C2:E8D0 BattleGfxRunScreenEffect
 * WHAT IT DOES: Does what an attack's screen effect needs before its animation runs.
 * HOW: The attack's record names one of 127 routines, listed at C2:E8D8. They choose the
 * colour arithmetic and the windows, multiply the animation slots, load pictures, or put
 * the figure that is struck on a layer.
 * WAITS: as the effect does.
 * Entry: the effect's number, bit 7 not looked at; the high byte is 0. Exit: nothing.
 */
void BattleGfxRunScreenEffect(u16 effect)
{
    u16 entry = W(HI(effect), (effect & 0x7F) << 1);

    BattleGfxScreenEffectTable(entry, entry);
}

/*
 * @routine C2:E9D6 BattleGfxEffectNone
 * WHAT IT DOES: Effect $0D: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectNone(void)
{
}

/*
 * @routine C2:E9D7 BattleGfxEffectFromMember13
 * WHAT IT DOES: Effect $7E: makes every animation start at the party member whose figure
 * is number 13, and fly to where it would have started.
 * HOW: Looks for the member with $0D at $2EC6. In the first slot of each figure the owner
 * and the start of the flight become its target and goal, and that member, with his
 * middle less 8 both ways, the new owner and start. Layer 1 is held back, and $E9EE keeps
 * the slots from being settled afterwards. Without such a member nothing else is done.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFromMember13(void)
{
    enum { FIGURE_13 = 0x0D, MEMBERS = 4, RECORD = 0x20 };
    u16 member = 0;

    inc8(layer1_animation_held);
    while (rd8(member_character + member * RECORD) != FIGURE_13) {
        member++;
        if (member == MEMBERS) {
            return;
        }
    }
    wr16(display_scratch_1, member);
    wr16(display_scratch_3, (u16)(rd16(member_middle_x + member * 2) - 8));
    wr16(display_scratch_4, (u16)(rd16(member_middle_y + member * 2) - 8));
    for (u16 slot = 0; slot != ALL_FIGURES; slot += FIGURE) {
        wr8(slot_target + slot, rd8(slot_owner + slot));
        wr8(slot_owner + slot, rd8(display_scratch_1));
        wr16(slot_end_x + slot, rd16(slot_start_x + slot));
        wr16(slot_end_y + slot, rd16(slot_start_y + slot));
        wr16(slot_start_x + slot, rd16(display_scratch_3));
        wr16(slot_start_y + slot, rd16(display_scratch_4));
    }
    inc8(effect_slots_settled);
}

/*
 * @routine C2:F098 BattleGfxStartAtTarget
 * WHAT IT DOES: Makes the animations on the four members start at who is struck.
 * HOW: In the first slot of each, the target and the goal of the flight are copied over
 * the owner and the start. Two effect records are drawn for each figure.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartAtTarget(void)
{
    enum { MEMBERS_END = 0x0200 };

    for (u16 slot = 0; slot != MEMBERS_END; slot += FIGURE) {
        wr8(slot_owner + slot, rd8(slot_target + slot));
        wr16(slot_start_x + slot, rd16(slot_end_x + slot));
        wr16(slot_start_y + slot, rd16(slot_end_y + slot));
    }
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F1CA BattleGfxCopyLooseSlot
 * WHAT IT DOES: Makes two copies of the third of the slots that belong to nobody.
 * HOW: Slots 83 and 84 get what 82 has, and the three are numbered 0, 1 and 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCopyLooseSlot(void)
{
    wr8(slot_82_copy_number, 0);
    for (u16 at = LOOSE_3; at != LOOSE_3 + SLOT; at++) {
        u8 value = rd8(slot_kind + at);

        wr8(slot_1_kind + at, value);
        wr8(slot_2_kind + at, value);
        value = rd8(slot_start_x + at);
        wr8(slot_1_start_x + at, value);
        wr8(slot_2_start_x + at, value);
        value = rd8(slot_offset_x + at);
        wr8(slot_1_offset_x + at, value);
        wr8(slot_2_offset_x + at, value);
    }
    inc8(slot_83_copy_number);
    wr8(slot_84_copy_number, 2);
}

/*
 * @routine C2:F4B3 BattleGfxActorSecondSlot
 * WHAT IT DOES: Finds the second animation slot of who acts.
 * HOW: The list at C2:CE8B has each figure's first slot; 16 more is the second. An enemy
 * who acts has bit 7 in his number, which would lead past the list's end.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: the slot's offset.
 */
u16 BattleGfxActorSecondSlot(u16 kept)
{
    u16 actor = BattleGfxFindActorFar(kept);

    actor = W(HI(actor), rd8(display_scratch_1));
    return (u16)(rd16(battler_slots + (u16)(actor << 1)) + SLOT);
}

/*
 * @routine C2:F4CA BattleGfxEffectThreeAroundActor
 * WHAT IT DOES: Effect $12: spaces three pictures at who acts evenly round a circle.
 * HOW: His second to fourth slot start together, their angles a third of a turn apart.
 * The sprites are added to layers 1 and 2, and four effect records are drawn for a member.
 * WAITS: for line 160.
 * Entry: only the high byte of `kept` counts, 0. Exit: nothing.
 */
void BattleGfxEffectThreeAroundActor(u16 kept)
{
    u16 slot = BattleGfxActorSecondSlot(kept);

    wr8(slot_countdown + slot, 1);
    wr8(slot_1_countdown + slot, 1);
    wr8(slot_2_countdown + slot, 1);
    wr8(slot_orbit_angle + slot, 0x00);
    wr8(slot_1_orbit_angle + slot, 0x55);
    wr8(slot_2_orbit_angle + slot, 0xAA);
    wr16(display_scratch_1, 0x0302);
    (void)BattleGfxSetColourMathFar(0x10);
    wr8(effect_records_member, 4);
}

/* Shifts a byte down one place, the carry coming in at the top. Hands back the bit that
   fell out. */
static bool bits_down(u32 place, bool carry)
{
    u8 bits = rd8(place);

    wr8(place, (u8)(bits >> 1 | (carry ? 0x80 : 0)));
    return (bits & 1) != 0;
}

/* Copies a figure's first slot into the ones after it, as many as $22 says. Hands back
   the carry of the last sum of delays. */
static bool copy_first_slot(void)
{
    u16 at;
    bool carry;

    wr8(display_scratch_3, rd8(display_scratch_10));
    at = rd16(display_scratch_11);
    wr8(display_scratch_6, 1);
    do {
        u16 slot;
        u8 delay;

        wr16(display_scratch_8, at);
        wr8(display_scratch_1, SLOT);
        do {
            wr8(slot_1_kind + at, rd8(slot_kind + at));
            wr8(slot_1_start_x + at, rd8(slot_start_x + at));
            wr8(slot_1_offset_x + at, rd8(slot_offset_x + at));
            at++;
        } while (dec8(display_scratch_1) != 0);
        slot = rd16(display_scratch_8);
        wr8(slot_1_copy_number + slot, rd8(display_scratch_6));
        inc8(display_scratch_6);
        carry = false;
        delay = rd8(slot_countdown + slot);
        delay = add8(delay, rd8(display_scratch_12), &carry);
        wr8(slot_1_countdown + slot, delay);
    } while (dec8(display_scratch_3) != 0);
    return carry;
}

/*
 * @routine C2:F4F8 BattleGfxCopyTargetSlots
 * WHAT IT DOES: Gives each figure that is struck more copies of its animation, each
 * starting some frames after the one before.
 * HOW: The first slot of the figure is copied into the ones after it, numbered from 1 on
 * at $6A36, and the wait at $6A35 grows by $26 with each. Members are bits 0 to 3 of
 * $613D and enemies bits 8 on; pushed together they make ten bits, looked at one by one
 * while they are shifted out. A figure that has an animation of its own ($6080, whose
 * lowest four bits are dropped first) gets no copies; that set is used up.
 * WAITS: no.
 * Entry: the number of copies, 1 to 7; $26 the frames between them. Exit: nothing.
 */
void BattleGfxCopyTargetSlots(u8 copies)
{
    u16 struck, apart, figure;
    bool carry;

    wr8(display_scratch_10, copies);
    wr8(display_scratch_13, rd8(display_scratch_12));
    struck = rd16(aimed_members);
    wr16(display_scratch_2, struck);
    wr8(display_scratch_2, (u8)(struck << 4));
    wr16(display_scratch_2, rd16(display_scratch_2) >> 4);
    apart = rd16(targets_apart);
    carry = (apart & 0x0008) != 0;
    wr16(targets_apart, apart >> 4);
    wr16(display_scratch_11, 0);
    do {
        if ((rd8(targets_apart) & 1) == 0 && (rd8(display_scratch_2) & 1) != 0) {
            carry = copy_first_slot();
        }
        carry = bits_down(display_scratch_2 + 1, carry);
        carry = bits_down(display_scratch_2, carry);
        carry = bits_down(targets_apart + 1, carry);
        (void)bits_down(targets_apart, carry);
        figure = (u16)(rd16(display_scratch_11) + FIGURE);
        wr16(display_scratch_11, figure);
        carry = false;
    } while (figure != ALL_FIGURES);
}

/*
 * @routine C2:F6ED BattleGfxSetEffectRecords
 * WHAT IT DOES: Sets how many effect records are drawn for each figure.
 * HOW: The same number for members and enemies.
 * WAITS: no.
 * Entry: the number. Exit: nothing.
 */
void BattleGfxSetEffectRecords(u8 records)
{
    wr8(effect_records_member, records);
    wr8(effect_records_enemy, records);
}

/*
 * @routine C2:F810 BattleGfxTwoEffectRecords
 * WHAT IT DOES: Effects $0B and $10, the plainest of all and used by most of the attacks:
 * two effect records are drawn for each figure.
 * HOW: Two stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTwoEffectRecords(void)
{
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F6E1 BattleGfxTrailOne
 * WHAT IT DOES: Shows the animation twice on each figure that is struck.
 * HOW: One copy.
 * WAITS: no.
 * Entry: the frames between the two. Exit: nothing.
 */
void BattleGfxTrailOne(u8 delay)
{
    trail(delay, 1);
}

/*
 * @routine C2:EF5B BattleGfxTrailTwo
 * WHAT IT DOES: Shows the animation three times on each figure that is struck.
 * HOW: Two copies.
 * WAITS: no.
 * Entry: the frames between them. Exit: nothing.
 */
void BattleGfxTrailTwo(u8 delay)
{
    trail(delay, 2);
}

/*
 * @routine C2:EEFE BattleGfxTrailFive
 * WHAT IT DOES: Shows the animation six times on each figure that is struck.
 * HOW: Five copies.
 * WAITS: no.
 * Entry: the frames between them. Exit: nothing.
 */
void BattleGfxTrailFive(u8 delay)
{
    trail(delay, 5);
}

/*
 * @routine C2:F590 BattleGfxTrailFiveByEight
 * WHAT IT DOES: Shows the animation six times on each figure that is struck, eight frames
 * apart.
 * HOW: Five copies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTrailFiveByEight(void)
{
    trail(8, 5);
}

/*
 * @routine C2:F011 BattleGfxTrailThreeBlend2
 * WHAT IT DOES: Shows the animation four times on each figure that is struck, the sprites
 * added to layer 2.
 * HOW: Three copies, then the colour arithmetic.
 * WAITS: for line 160.
 * Entry: the frames between them. Exit: nothing.
 */
void BattleGfxTrailThreeBlend2(u8 delay)
{
    trail(delay, 3);
    (void)BattleGfxBlend2WithSprites();
}

/*
 * @routine C2:F674 BattleGfxTrailShareByEight
 * WHAT IT DOES: As C2:F676, eight frames apart.
 * HOW: Runs on into it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTrailShareByEight(void)
{
    BattleGfxTrailShare(8);
}

/*
 * @routine C2:F676 BattleGfxTrailShare
 * WHAT IT DOES: Shows the animation more often the fewer figures are struck, so that the
 * sprites are enough for all.
 * HOW: Counts the bits of $613D, at most 6, and takes the number of copies from C2:F654
 * (5 for one figure, 2, 1, 1, and none from five on) and that of the effect records
 * from C2:F65B. The window gets shape 6.
 * WAITS: no.
 * Entry: the frames between the copies. Exit: nothing.
 */
void BattleGfxTrailShare(u8 delay)
{
    u16 struck;
    u16 count = 0;
    u8 copies;

    wr8(display_scratch_12, delay);
    struck = rd16(aimed_members);
    for (u8 bit = 0; bit != 16; bit++) {
        count += struck >> bit & 1;
    }
    if (count >= 6) {
        count = 6;
    }
    wr8(effect_window_shape, 6);
    copies = rd8(trail_copies + count);
    if (copies != 0) {
        BattleGfxCopyTargetSlots(copies);
    }
    BattleGfxSetEffectRecords(rd8(trail_records + count));
}
