/* Who acts in a scene: stepping back to his place, turning to his target, flashing. */
#include "ff6.h"

enum {
    PARTY = 4,
    RECORD_SIZE = 0x20,     /* one party member's display record */
    FIRST_ENEMY = 4,        /* battlers 0 to 3 are the party */
    ENEMY = 0x80,           /* bit of an actor's or target's number: an enemy */
    MIRRORED = 0x40         /* of a member's sprite flags */
};

static void turn_sprites(u32 flags)
{
    wr8(flags, rd8(flags) ^ MIRRORED);
}

/*
 * @routine C1:99C0 BattleGfxStepBack
 * WHAT IT DOES: Walks the party members who had stepped forward back to their places.
 * HOW: Those with a mark in $61AE are out. If one still looks the way he stepped, he is
 * turned about first. Then 8 frames of 3 dots, or 24 frames of 1 dot when $64BA is 1 (the
 * number comes from C1:99BE), away from the way he had looked when stepping out ($61B2).
 * At the end he is turned forward again and the marks, step and pose bytes are cleared
 * for all four.
 * WAITS: yes, for each frame of the walk.
 * Entry: nothing. Exit: $80, the last record's end.
 */
u16 BattleGfxStepBack(void)
{
    enum { POSE_WALKING = 4 };
    u8 frames;

    wr16(enemy_has_flashed, 0);
    wr16(enemy_has_flashed + 2, 0);
    wr16(enemy_has_flashed + 4, 0);
    for (u8 i = 0; i != PARTY; i++) {
        if (rd8(member_stepped_out + i) != 0) {
            u8 facing = rd8(member_facing_right + i);
            if (facing == rd8(member_step_facing + i)) {
                turn_sprites(member_flips + i * RECORD_SIZE);
            }
        }
    }

    frames = rd8(step_back_frames + rd8(party_in_armour));
    wr8(step_back_frames_left, frames);
    do {
        (void)BattleGfxFrameStep(frames);
        frames = 0;
        for (u8 i = 0; i != PARTY; i++) {
            u8 record = i * RECORD_SIZE;
            u16 step;

            if (rd8(member_stepped_out + i) == 0) {
                continue;
            }
            if (rd8(party_in_armour) == 0) {
                step = 3;
            } else {
                wr8(armour_walk + i, 1);
                step = 1;
            }
            if (rd8(member_step_facing + i) != 0) {
                step = -step;
            }
            wr16(display_scratch_1, step);
            wr8(member_forced_pose + record, 0);
            wr8(member_asked_pose_row + record, POSE_WALKING);
            wr16(member_shift_x_b + record, rd16(member_shift_x_b + record) + step);
        }
    } while (dec8(step_back_frames_left) != 0);

    for (u8 i = 0; i != PARTY; i++) {
        u8 record = i * RECORD_SIZE;

        if (rd8(member_stepped_out + i) != 0) {
            u8 facing;
            wr8(armour_walk + i, 0);
            facing = rd8(member_facing_right + i);
            if (facing == rd8(member_step_facing + i)) {
                turn_sprites(member_flips + record);
            }
            wr8(member_stepped_out + i, 0);
            wr8(member_asked_pose_row + record, 0);
            wr8(member_step_facing + i, 0xFF);
        }
        wr8(member_float_held + record, 0);
        wr8(member_has_acted + i, 0);
    }
    return PARTY * RECORD_SIZE;
}

/*
 * @routine C1:9A8C BattleGfxTurnMember
 * WHAT IT DOES: Turns a party member's sprites the other way round.
 * HOW: Changes the mirror bit in his display record.
 * WAITS: no.
 * Entry: the member in the low byte; the high byte is 0. Exit: nothing.
 */
void BattleGfxTurnMember(u16 member)
{
    turn_sprites(member_flips + W(HI(member), LO(member) * RECORD_SIZE));
}

/*
 * @routine C1:9A9B BattleGfxFindActorFar
 * WHAT IT DOES: Finds who acts, for callers in the other bank.
 * HOW: A far door to the routine of this bank.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, it is handed on. Exit: the actor, bit 7 set for an enemy.
 */
u16 BattleGfxFindActorFar(u16 kept)
{
    return BattleGfxWhoActs(kept);
}

static bool any_target(void)
{
    u8 party = rd8(aimed_members);
    return (party | rd8(aimed_enemies)) != 0;
}

/* Puts the acting member in the lead and turns him to the enemy he aims at. */
static u16 ready_member(u16 high, u8 who)
{
    u16 member = high | (who & 3);
    u16 record = high | LO((who & 3) * RECORD_SIZE);
    u8 out;

    if (any_target() && rd8(action_not_counted) == 0) {
        u8 target;

        wr8(member_has_acted + member, 1);
        wr8(member_float_held + record, 1);
        target = rd8(display_scratch_2);
        if (target & ENEMY) {
            u16 enemy = high | LO(((target & 0x7F) - FIRST_ENEMY) * 2);
            u16 place = high | LO(rd8(display_scratch_1) * 2);

            wr16(display_scratch_11, rd16(member_middle_x + place) & 0x01FF);
            wr16(display_scratch_10, rd16(enemy_middle_x + enemy) & 0x01FF);
            high = 0;
            member = rd8(display_scratch_1);
            if (rd8(member_facing_right + member) != 0) {
                u16 mine = rd16(display_scratch_11);
                if (mine >= rd16(display_scratch_10)) {
                    wr8(member_facing_right + member, 0);
                    BattleGfxTurnMember(rd8(display_scratch_1));
                }
            } else {
                u16 theirs = rd16(display_scratch_10);
                if (theirs >= rd16(display_scratch_11)) {
                    wr8(member_facing_right + member, 1);
                    BattleGfxTurnMember(rd8(display_scratch_1));
                }
            }
        }
    }

    out = rd8(member_stepped_out + member);
    if (out != 0) {
        return high | out;
    }
    out = rd8(member_facing_right + member);
    wr8(member_step_facing + member, out);
    return high | out;
}

/* Turns the acting enemy to the member he aims at and flashes him the first time. */
static u16 ready_enemy(u16 high)
{
    u16 enemy = high | LO(((rd8(display_scratch_1) & 0x7F) - FIRST_ENEMY) * 2);
    u16 number, result;
    u8 seen;

    if (any_target()) {
        u8 target = rd8(display_scratch_2);
        if (!(target & ENEMY)) {
            u16 member = high | ((target & 3) * 2);
            bool turn;

            wr16(display_scratch_11, rd16(member_middle_x + member));
            wr16(display_scratch_10, rd16(enemy_middle_x + enemy));
            high = 0;
            if (rd8(enemy_facing + enemy) & 1) {
                u16 theirs = rd16(display_scratch_11);
                turn = theirs >= rd16(display_scratch_10);
            } else {
                u16 mine = rd16(display_scratch_10);
                turn = mine >= rd16(display_scratch_11);
            }
            if (turn) {
                wr8(enemy_facing + enemy, rd8(enemy_facing + enemy) ^ 1);
            }
        }
    }

    number = high | (LO(enemy) >> 1);
    seen = rd8(enemy_has_flashed + number);
    if (seen != 0) {
        return high | seen;
    }
    inc8(enemy_has_flashed + number);
    (void)BattleGfxMakeFlashColours();
    enemy = LO(((rd8(AT(0x7E, rd16(display_action_pointer)) + 1) & 0x7F) - FIRST_ENEMY) * 2);
    wr8(flashing_enemy_palette, rd8(enemy_sprite_flags + enemy));
    result = BattleGfxShowEnemyPalette(6, enemy);
    result = BattleGfxShowEnemyPalette(W(HI(result), rd8(flashing_enemy_palette)), enemy);
    result = BattleGfxShowEnemyPalette(W(HI(result), 6), enemy);
    return BattleGfxShowEnemyPalette(W(HI(result), rd8(flashing_enemy_palette)), enemy);
}

/*
 * @routine C1:9A9F BattleGfxReadyActor
 * WHAT IT DOES: Gets the battler who is about to act ready: he turns to his target, and
 * an enemy flashes twice before his first action in a scene.
 * HOW: Actor in $0010, first target in $0012, bit 7 of either for an enemy. The middles
 * of the two on the screen say which way to look; it is looked at only when one belongs to
 * the party and the other does not. Member: $7B10 is 1 when he looks right, and his
 * sprites are mirrored with it; unless he is out of his place already it is also kept in
 * $61B2. Enemy: bit 0 of $80F3. $618B remembers which enemies have flashed; the flash is
 * sprite palette 3, made black with one white colour, for 4 frames twice.
 * WAITS: yes, 16 frames when an enemy flashes, else no.
 * Entry: only the high byte of `kept` counts, 0. Exit: the last byte looked at.
 */
u16 BattleGfxReadyActor(u16 kept)
{
    u16 high;
    u8 actor;

    BattleGfxResetAnimationState();
    high = BattleGfxWhoActs(BattleGfxWhoIsAimedAt(kept)) & 0xFF00;
    actor = rd8(display_scratch_1);
    if (actor & ENEMY) {
        return ready_enemy(high);
    }
    return ready_member(high, actor);
}

/*
 * @routine C1:9B9E BattleGfxShowEnemyPalette
 * WHAT IT DOES: Gives an enemy another sprite palette and leaves it so for 4 frames.
 * HOW: Changes the palette bits of the enemy's flags in $80DB.
 * WAITS: yes, 4 frames.
 * Entry: palette bits (twice the palette's number) in the low byte, twice the enemy's
 * number. Exit: 0 in the low byte.
 */
u16 BattleGfxShowEnemyPalette(u16 palette, u16 enemy)
{
    u8 flags;

    wr8(display_scratch_1, LO(palette));
    flags = rd8(enemy_sprite_flags + enemy) & 0xF1;
    wr8(enemy_sprite_flags + enemy, flags | rd8(display_scratch_1));
    return BattleGfxWaitFrames(W(HI(palette), 4));
}

/*
 * @routine C1:9BAF BattleGfxWaitFramesFar
 * WHAT IT DOES: Waits a number of frames, for callers in the other bank.
 * HOW: A far door to the routine of this bank.
 * WAITS: yes, that many frames.
 * Entry: the number in the low byte. Exit: 0 in the low byte.
 */
u16 BattleGfxWaitFramesFar(u16 frames)
{
    return BattleGfxWaitFrames(frames);
}

/*
 * @routine C1:9BB3 BattleGfxWaitFrames
 * WHAT IT DOES: Waits a number of frames while the display goes on.
 * HOW: Runs the frame step that many times; 0 returns at once.
 * WAITS: yes, that many frames.
 * Entry: the number in the low byte. Exit: 0 in the low byte, the frame step's high byte.
 */
u16 BattleGfxWaitFrames(u16 frames)
{
    while (LO(frames) != 0) {
        u16 after = BattleGfxFrameStep(frames);
        frames = W(HI(after), LO(frames) - 1);
    }
    return frames;
}

/*
 * @routine C1:9BC2 BattleGfxMakeFlashColours
 * WHAT IT DOES: Makes sprite palette 3 the one an enemy flashes with.
 * HOW: All 16 colours black, then colour 1 white.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxMakeFlashColours(void)
{
    for (u8 i = 0; i != 0x20; i++) {
        wr8(animation_palette_half_a + i, 0);
    }
    wr16(animation_palette_half_a + 2, 0xFFFF);
    return 0;
}
