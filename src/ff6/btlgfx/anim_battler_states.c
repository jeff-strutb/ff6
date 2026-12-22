/* Battle animations: what the script does to the battlers themselves. */
#include "ff6.h"

/*
 * A battler is 0 to 3 for the party and $84 on for the enemies. Party members have
 * records of 32 bytes: what the battle program tells at $2EAE, how they are drawn at
 * $61AE. Enemies have two bytes each in the lists at $8000.
 */
enum {
    ENEMY = 0x80,
    IN_FRONT = 0x30,      /* a sprite's priority bits */
    ENEMY_IN_FRONT = 0x31,
    BEHIND = 0x20,
    ENEMY_BEHIND = 0x21
};

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/*
 * @routine C1:CB71 BattleGfxAnimShowTargetEnemy
 * WHAT IT DOES: Script command: shows or hides the enemy the slot is aimed at.
 * HOW: Bit 0 of the parameter says which; it goes to the enemy's bit in $6191. For a
 * party member nothing is done and the parameter is not stepped over.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimShowTargetEnemy(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u8 bit;

    if ((target & ENEMY) == 0) {
        return;
    }
    target = (u8)((target & 0x0F) - 4);
    bit = rd8(number_bits + W(HI(acc), target));
    wr8(display_scratch_1, bit);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    if ((script_byte(0) & 1) != 0) {
        wr8(enemies_not_hidden, rd8(enemies_not_hidden) | bit);
    } else {
        bit ^= 0xFF;
        wr8(display_scratch_1, bit);
        wr8(enemies_not_hidden, rd8(enemies_not_hidden) & bit);
    }
}

/*
 * @routine C1:CBB3 BattleGfxAnimOwnerBehind
 * WHAT IT DOES: Script command: draws the slot's owner, and whoever comes after him in
 * the drawing order, behind the animation.
 * HOW: Everybody gets the usual priority first.
 * WAITS: no.
 * Entry: nothing. Exit: the owner; nobody uses the low byte.
 */
u16 BattleGfxAnimOwnerBehind(void)
{
    u16 left = BattleGfxFiguresOver();
    u16 slot = rd16(animation_slot);
    u16 owner = W(HI(left), rd8(slot_owner + slot));

    BattleGfxAnimSetBehind(owner);
    return owner;
}

/*
 * @routine C1:CBBE BattleGfxAnimTargetBehind
 * WHAT IT DOES: Script command: draws the slot's target, and whoever comes after it in
 * the drawing order, behind the animation.
 * HOW: Everybody gets the usual priority first.
 * WAITS: no.
 * Entry: nothing. Exit: the target; nobody uses the low byte.
 */
u16 BattleGfxAnimTargetBehind(void)
{
    u16 left = BattleGfxFiguresOver();
    u16 slot = rd16(animation_slot);
    u16 target = W(HI(left), rd8(slot_target + slot));

    BattleGfxAnimSetBehind(target);
    return target;
}

/*
 * @routine C1:CBC7 BattleGfxAnimSetBehind
 * WHAT IT DOES: Draws a battler, and whoever comes after it in the drawing order, behind
 * the animation.
 * HOW: Passes it on to C1:C3F7.
 * WAITS: no.
 * Entry: battler: high byte 0. Exit: nothing.
 */
void BattleGfxAnimSetBehind(u16 battler)
{
    BattleGfxFiguresFromUnder(battler);
}

/* Turns over those bits of a byte that are set in another. */
static void flip_bits(u32 place, u32 bits)
{
    u8 value = rd8(place);

    wr8(place, value ^ rd8(bits));
}

/*
 * @routine C1:CC3C BattleGfxAnimToggleOwnerStates
 * WHAT IT DOES: Script command: turns states of the slot's owner over and draws him anew
 * for them.
 * HOW: Four parameters are flipped into the four state bytes of his record. For an enemy
 * only the script is moved on.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as the drawing routine leaves it, or the enemy.
 */
u16 BattleGfxAnimToggleOwnerStates(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 left = W(HI(acc), rd8(slot_owner + slot));

    if ((left & ENEMY) == 0) {
        u16 member = left & 0xFF03;
        u16 record = W(HI(acc), member << 5);

        for (u16 i = 1; i != 5; i++) {
            wr8(battle_clock + 1 + i, script_byte(i));
        }
        flip_bits(member_roulette_barred + record, display_scratch_1);
        flip_bits(party_display_records + 16 + record, display_scratch_1 + 1);
        flip_bits(party_display_records + 17 + record, display_scratch_2);
        flip_bits(party_display_records + 18 + record, display_scratch_2 + 1);
        wr8(status_picture_turn, LO(member));
        left = BattleGfxShowStatusPicture(member);
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 4));
    return left;
}

/*
 * @routine C1:CDC1 BattleGfxAnimToggleRow
 * WHAT IT DOES: Script command: puts the party member the slot is aimed at into the other
 * row and has him stand.
 * HOW: Flips bit 0 of $2EC5 and zeroes $61C0. Enemies are left alone.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0, or the enemy.
 */
u16 BattleGfxAnimToggleRow(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u16 record;

    if ((target & ENEMY) != 0) {
        return W(HI(acc), target);
    }
    record = W(HI(acc), target << 5);
    wr8(member_row + record, rd8(member_row + record) ^ 1);
    wr8(member_asked_pose_row + record, 0);
    return 0;
}

/*
 * @routine C1:CDDC BattleGfxAnimWalkToRow
 * WHAT IT DOES: Script command: a step of the party member the slot is aimed at toward
 * the row he changes to.
 * HOW: The step, two pixels one way or the other, is in a table for each kind of
 * formation and member, C2:A86F while bit 0 of $2EC5 is clear and C2:A87F while it is
 * set. $61C0 at 4 has him walk. Enemies are left alone.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0, or the enemy.
 */
u16 BattleGfxAnimWalkToRow(u16 acc)
{
    enum { WALKING = 4 };
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u16 record;
    u16 entry;
    u8 step;

    if ((target & ENEMY) != 0) {
        return W(HI(acc), target);
    }
    target &= 3;
    wr8(display_scratch_1, target);
    record = W(HI(acc), target << 5);
    wr8(display_scratch_1 + 1, 0);
    entry = W(HI(acc), (rd8(battle_formation_kind) << 2) + target);
    if ((rd8(member_row + record) & 1) == 0) {
        step = rd8(row_steps_back + entry);
    } else {
        step = rd8(row_steps_front + entry);
    }
    wr8(display_scratch_1, step);
    if ((step & 0x80) != 0) {
        dec8(display_scratch_1 + 1);
    }
    wr8(member_asked_pose_row + record, WALKING);
    entry = rd16(member_ground_x + record);
    wr16(member_ground_x + record, (u16)(entry + rd16(display_scratch_1)));
    return 0;
}

/*
 * @routine C1:CE5F BattleGfxAnimMirrorBattlers
 * WHAT IT DOES: Script command: has the slot's owner and target drawn a second time below
 * themselves, or ends that.
 * HOW: The parameter 0 sets their bits in $619C and $619D, anything else clears both
 * bytes.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimMirrorBattlers(u16 acc, u16 arg)
{
    if (script_byte(arg) != 0) {
        wr8(members_reflected, 0);
        wr8(enemies_reflected, 0);
    } else {
        u16 slot = rd16(animation_slot);
        u8 battler = rd8(slot_owner + slot);

        BattleGfxAnimMirrorBattler(W(HI(acc), battler), (battler & ENEMY) != 0);
        slot = rd16(animation_slot);
        battler = rd8(slot_target + slot);
        BattleGfxAnimMirrorBattler(W(HI(acc), battler), (battler & ENEMY) != 0);
    }
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CE80 BattleGfxAnimMirrorBattler
 * WHAT IT DOES: Marks one battler to be drawn a second time.
 * HOW: Its bit alone goes to $619C for the party, to $619D for the enemies, so the second
 * of two on one side takes the first one's place.
 * WAITS: no.
 * Entry: battler: high byte 0; enemy: whether its top bit is set. Exit: nothing.
 */
void BattleGfxAnimMirrorBattler(u16 battler, bool enemy)
{
    if (enemy) {
        u8 number = (u8)((battler & 0x7F) - 4);

        wr8(enemies_reflected, BattleGfxBitOfNumber(W(HI(battler), number)).a);
    } else {
        wr8(members_reflected, BattleGfxBitOfNumber(battler & 0xFF03).a);
    }
}

/*
 * @routine C1:CF67 BattleGfxAnimClearPartyTurns
 * WHAT IT DOES: Script command: zeroes the party's four bytes at $61AE.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimClearPartyTurns(void)
{
    wr8(member_stepped_out, 0);
    wr8(member_stepped_out + 1, 0);
    wr8(member_stepped_out + 2, 0);
    wr8(member_stepped_out + 3, 0);
}

/*
 * @routine C1:CF8A BattleGfxAnimRemoveTargetEnemy
 * WHAT IT DOES: Script command: takes the enemy the slot is aimed at off the screen.
 * HOW: Clears its bit in $E9E6, one of the masks an enemy is drawn by. A party member is
 * left alone.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimRemoveTargetEnemy(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u8 keep;

    if ((target & ENEMY) == 0) {
        return;
    }
    target = (u8)((target & 0x7F) - 4);
    keep = BattleGfxBitOfNumber(W(HI(acc), target)).a ^ 0xFF;
    wr8(display_scratch_10, keep);
    wr8(enemies_not_vanished, rd8(enemies_not_vanished) & keep);
}

/*
 * @routine C1:D187 BattleGfxAnimRestoreTargetColours
 * WHAT IT DOES: Script command: gives the slot's target its own palette back.
 * HOW: Copies the sprite attributes kept at $616E when the animation began: four for the
 * party, then the enemies'.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimRestoreTargetColours(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & ENEMY) == 0) {
        u8 attributes = rd8(battler_palettes_kept + W(HI(acc), target));

        wr8(member_palette + W(HI(acc), target << 5), attributes);
    } else {
        u8 attributes;

        target &= 0x0F;
        attributes = rd8(battler_palettes_kept + W(HI(acc), target));
        wr8(enemy_sprite_flags + W(HI(acc), (target - 4) * 2), attributes);
    }
}

/*
 * @routine C1:D1AD BattleGfxAnimRecolourTarget
 * WHAT IT DOES: Script command: draws the slot's target in the fourth sprite palette, the
 * animation's.
 * HOW: Puts 3 into the palette bits of its sprite attributes.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimRecolourTarget(u16 acc)
{
    enum { NOT_PALETTE = 0xF1, PALETTE_3 = 3 << 1 };
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u32 attributes;

    if ((target & ENEMY) == 0) {
        attributes = member_palette + W(HI(acc), target << 5);
    } else {
        attributes = enemy_sprite_flags + W(HI(acc), ((target & 0x0F) - 4) * 2);
    }
    wr8(attributes, (rd8(attributes) & NOT_PALETTE) | PALETTE_3);
}

/*
 * @routine C1:D264 BattleGfxAnimEnemyColoursDown
 * WHAT IT DOES: Script command: draws the six enemies with palettes five lower.
 * HOW: Takes 5 from the palette bits of their sprite attributes.
 * WAITS: no.
 * Entry: nothing. Exit: the last enemy's attributes.
 */
u16 BattleGfxAnimEnemyColoursDown(void)
{
    u8 attributes = 0;

    for (u16 i = 0; i != 12; i += 2) {
        attributes = (u8)(rd8(enemy_sprite_flags + i) - (5 << 1));
        wr8(enemy_sprite_flags + i, attributes);
    }
    return attributes;
}

/*
 * @routine C1:D277 BattleGfxAnimEnemyColoursUp
 * WHAT IT DOES: Script command: draws the six enemies with palettes five higher.
 * HOW: Adds 5 to the palette bits of their sprite attributes.
 * WAITS: no.
 * Entry: nothing. Exit: the last enemy's attributes.
 */
u16 BattleGfxAnimEnemyColoursUp(void)
{
    u8 attributes = 0;

    for (u16 i = 0; i != 12; i += 2) {
        attributes = (u8)(rd8(enemy_sprite_flags + i) + (5 << 1));
        wr8(enemy_sprite_flags + i, attributes);
    }
    return attributes;
}

/* Puts other priority bits into a party member's sprite attributes. */
static void set_priority(u32 attributes, u8 priority)
{
    wr8(attributes, (rd8(attributes) & 0xCF) | priority);
}

/*
 * @routine C1:D459 BattleGfxAnimSetPartyPriority
 * WHAT IT DOES: Script command: sets how far in front the party's four figures are drawn.
 * HOW: The parameter takes the place of the two priority bits; it holds them where the
 * attributes have them.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetPartyPriority(u16 arg)
{
    u8 priority = script_byte(arg);

    wr8(display_scratch_1, priority);
    set_priority(member_priority, priority);
    set_priority(member_1_priority, priority);
    set_priority(member_2_priority, priority);
    set_priority(member_3_priority, priority);
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D6BA BattleGfxAnimSetTargetVanished
 * WHAT IT DOES: Script command: sets bit 4 of the first state byte of the party member
 * the slot is aimed at, and draws him anew.
 * HOW: The drawing routine shows the figure's other form for that bit. Enemies are left
 * alone.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as the drawing routine leaves it, or the enemy.
 */
u16 BattleGfxAnimSetTargetVanished(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u16 record;

    if ((target & ENEMY) != 0) {
        return W(HI(acc), target);
    }
    target &= 3;
    wr8(display_scratch_1, target);
    record = W(HI(acc), target << 5);
    wr8(member_roulette_barred + record, rd8(member_roulette_barred + record) | 0x10);
    wr8(status_picture_turn, target);
    return BattleGfxShowStatusPicture(W(HI(acc), target));
}

/*
 * @routine C1:D6E2 BattleGfxAnimToggleImp
 * WHAT IT DOES: Script command: turns the slot's target into an imp, or back.
 * HOW: Party: bit 5 of the first state byte is flipped and the figure drawn anew.
 * Enemies: the flag at $62C2 is flipped, all enemies' pictures are built again and sent
 * to video memory.
 * WAITS: as long as the pictures take to send.
 * Entry: acc: high byte 0. Exit: A as the drawing or sending routine leaves it.
 */
u16 BattleGfxAnimToggleImp(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & ENEMY) == 0) {
        u16 record;

        target &= 3;
        wr8(display_scratch_1, target);
        record = W(HI(acc), target << 5);
        wr8(member_roulette_barred + record, rd8(member_roulette_barred + record) ^ 0x20);
        wr8(status_picture_turn, target);
        return BattleGfxShowStatusPicture(W(HI(acc), target));
    } else {
        u16 enemy = W(HI(acc), (target & 0x7F) - 4);

        wr8(enemy_changed + enemy, rd8(enemy_changed + enemy) ^ 1);
        return BattleGfxSendFormation(BattleGfxDrawFormation());
    }
}

/*
 * @routine C1:D876 BattleGfxAnimSortByLine
 * WHAT IT DOES: Script command: draws the battlers that stand above the slot's picture
 * behind it, the others in front.
 * HOW: Everybody is put in front; then whoever has his feet no lower than 70 lines below
 * the slot's picture is put behind. $24 holds that line.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimSortByLine(void)
{
    u16 slot;
    u16 line;

    wr8(member_priority, IN_FRONT);
    wr8(member_1_priority, IN_FRONT);
    wr8(member_2_priority, IN_FRONT);
    wr8(member_3_priority, IN_FRONT);
    wr8(enemy_layer, ENEMY_IN_FRONT);
    wr8(enemy_sprite_flags + 3, ENEMY_IN_FRONT);
    wr8(enemy_sprite_flags + 5, ENEMY_IN_FRONT);
    wr8(enemy_sprite_flags + 7, ENEMY_IN_FRONT);
    wr8(enemy_sprite_flags + 9, ENEMY_IN_FRONT);
    wr8(enemy_sprite_flags + 11, ENEMY_IN_FRONT);
    slot = rd16(animation_slot);
    line = rd16(slot_y + slot);
    line = (u16)(line + rd16(slot_offset_y + slot) + 0x46);
    wr16(display_scratch_11, line);
    for (u16 member = 0; member != 4; member++) {
        if (line >= rd16(member_feet_y + member * 2)) {
            wr8(member_priority + member * 32, BEHIND);
        }
    }
    for (u16 enemy = 0; enemy != 6; enemy++) {
        if (line >= rd16(enemy_feet_y + enemy * 2)) {
            wr8(enemy_layer + enemy * 2, ENEMY_BEHIND);
        }
    }
    return 0;
}

/*
 * @routine C1:D79A BattleGfxAnimKeepEnemyPlace
 * WHAT IT DOES: Script command: begins the leap of an enemy that owns the slot, by keeping
 * the place it starts from.
 * HOW: Its left and upper edge go to the slot's $64E8 and $64EA, and its leap at $80AB and
 * $80B7 is zeroed. For a party member nothing is done.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0, or the party member.
 */
u16 BattleGfxAnimKeepEnemyPlace(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u16 enemy;

    if ((owner & ENEMY) == 0) {
        return W(HI(acc), owner);
    }
    enemy = W(HI(acc), ((owner & 0x7F) - 4) * 2);
    wr16(slot_wave_angle + slot, rd16(enemy_left_x + enemy));
    wr16(slot_leap_start_y + slot, rd16(enemy_top_y + enemy));
    wr16(enemy_leap_down + enemy, 0);
    wr16(enemy_leap_across + enemy, 0);
    return 0;
}

/*
 * @routine C1:D97E BattleGfxAnimKeepOwnerFacing
 * WHAT IT DOES: Script command: keeps the way the slot's owner stands, for C1:D992 to put
 * back.
 * HOW: His $61BE goes to $60B2 and his $7B10 to $60B1. For slots of party members.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimKeepOwnerFacing(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 owner;

    wr8(kept_owner_facing, rd8(member_flips + at.y));
    owner = W(HI(acc), rd8(slot_owner + at.x));
    wr8(kept_owner_mirrored, rd8(member_facing_right + owner));
}

/*
 * @routine C1:D992 BattleGfxAnimRestoreOwnerFacing
 * WHAT IT DOES: Script command: has the slot's owner stand as he did when C1:D97E was
 * done.
 * HOW: $60B2 goes to his $61BE and $60B1 to his $7B10.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimRestoreOwnerFacing(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 owner;

    wr8(member_flips + at.y, rd8(kept_owner_facing));
    owner = W(HI(acc), rd8(slot_owner + at.x));
    wr8(member_facing_right + owner, rd8(kept_owner_mirrored));
}

/*
 * @routine C1:DAF6 BattleGfxAnimSetGlow
 * WHAT IT DOES: Script command: chooses the row of pictures that plays around a party
 * member.
 * HOW: The first parameter goes to his byte at $64CC. The third says who: from $80 on it
 * is himself, by its low two bits; else the second says the slot's owner for 0 and the
 * target for anything else, and enemies are left out.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimSetGlow(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 who = script_byte(2);
    bool given = (who & 0x80) != 0;

    if (!given) {
        who = script_byte(1) == 0 ? rd8(slot_owner + slot) : rd8(slot_target + slot);
    }
    if (given || (who & ENEMY) == 0) {
        wr8(armour_walk + W(HI(acc), who & 3), script_byte(0));
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 2));
    return slot;
}
