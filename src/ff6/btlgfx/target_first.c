/* Choosing a target in battle: the first one, before the cursor is moved. */
#include "ff6.h"

/* What a command or a spell may be aimed at ($7A84). */
enum {
    TARGET_ONE_SIDE_ONLY = 0x02,
    TARGET_BOTH_SIDES = 0x04,
    TARGET_WHOLE_GROUP = 0x08,
    TARGET_REACH = TARGET_BOTH_SIDES | TARGET_WHOLE_GROUP,
    TARGET_NO_PICKING = 0x10,
    TARGET_ENEMIES = 0x40,
    TARGET_ROULETTE = 0x80
};

/* The groups of figures from left to right ($7ACE). */
enum { ENEMIES_LEFT, PARTY_LEFT, ENEMIES_RIGHT, PARTY_RIGHT };

enum {
    MENU_PICK_TARGET = 0x38,
    MENU_BLITZ_INPUT = 0x3D
};

/* The members who are there and may be chosen, a bit for each. */
static u8 members_there(void)
{
    u8 members = rd8(members_in_battle);

    members &= rd8(members_targetable_a);
    members &= rd8(members_targetable_b);
    members &= rd8(members_targetable_c);
    return members;
}

/* Whether the member whose menu is open stands in the left party group. */
static bool chooser_stands_left(void)
{
    u8 chooser = rd8(menu_member);

    for (u16 place = 0; place != 4; place++) {
        if (chooser == rd8(column_2_party + place)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:7768 BattleGfxOpenBlitzInput
 * WHAT IT DOES: The Blitz command was chosen: gets the button input ready.
 * HOW: Empties the 32 places of the input and what goes with it, sets the targeting to the
 * one who acts, and goes on to the input's menu state instead of the target cursor's.
 * WAITS: no.
 * Entry: nothing. Exit: A the menu state gone to, with the carry set.
 */
struct r_a16_c BattleGfxOpenBlitzInput(void)
{
    wr16(blitz_press_before, rd16(battle_pad_bare));
    wr8(blitz_press_time, 0xFF);
    wr8(blitz_pad_let_go, 0);
    for (u16 i = 0; i != 0x20; i++) {
        wr8(blitz_presses + i, 0);
    }
    wr8(blitz_press_count, 0);
    wr8(blitz_entered, 0);
    wr8(targeting_flags, TARGET_ONE_SIDE_ONLY);
    return BattleGfxChooseFirstTarget(MENU_BLITZ_INPUT, true);
}

/*
 * @routine C1:778F BattleGfxOpenFightTargets
 * WHAT IT DOES: The Fight command was chosen: goes on to its target.
 * HOW: Clears $2F41, which the other commands leave set, and runs on.
 * WAITS: no.
 * Entry: the high byte of A and the carry are passed through. Exit: A and the carry as C1:7794.
 */
struct r_a16_c BattleGfxOpenFightTargets(u16 a, bool c)
{
    wr8(battle_menu_open, 0);
    return BattleGfxOpenTargets(a, c);
}

/*
 * @routine C1:7792 BattleGfxOpenTargets
 * WHAT IT DOES: Goes from a menu to the target cursor.
 * HOW: Runs on into C1:7794 with the target cursor's menu state.
 * WAITS: no.
 * Entry: the carry and the high byte of A are passed through; $7A84 the targeting flags.
 * Exit: as C1:7794.
 */
struct r_a16_c BattleGfxOpenTargets(u16 a, bool c)
{
    return BattleGfxChooseFirstTarget(W(HI(a), MENU_PICK_TARGET), c);
}

/*
 * @routine C1:7794 BattleGfxChooseFirstTarget
 * WHAT IT DOES: Sets the targets the cursor starts on, by the targeting flags of what was
 * chosen, and moves on to the menu state that lets the player change them.
 * HOW: Roulette, and flags of $02 alone, start on the one who acts. Both sides at once, a whole
 * side, one group, or one figure follow from bits 2, 3 and 6. A single enemy is looked for in
 * the left group first, then in the right one, whose answer is taken even if it found nobody.
 * $7A83 keeps the state to come back to. With bit 4 the player gets no say, and $7B7F is 0 again.
 * WAITS: no.
 * Entry: low byte of A the menu state to go to; the carry and the high byte are passed through.
 * Exit: low byte of A the same state; the carry as the searches leave it.
 */
struct r_a16_c BattleGfxChooseFirstTarget(u16 a, bool c)
{
    u8 next_state = LO(a);
    u8 high = HI(a);
    u8 flags;

    inc8(targets_first_set);
    wr8(step_after_targets, rd8(menu_steps));
    wr8(target_members, 0);
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
    wr8(target_group, ENEMIES_LEFT);
    wr8(target_place, 0);
    wr8(roulette_slowing, 0);
    wr8(roulette_count, 0);
    wr8(roulette_resting, 0);
    flags = rd8(targeting_flags);
    if (flags & TARGET_ROULETTE) {
        wr8(target_members, rd8(figure_bits + rd16(menu_member)));
    } else {
        u8 reach;

        wr8(battle_nmi_scratch_6, flags);
        if (flags == TARGET_ONE_SIDE_ONLY) {
            c = true;
            wr8(target_members, rd8(figure_bits + rd16(menu_member)));
        } else if ((reach = rd8(battle_nmi_scratch_6) & TARGET_REACH) == TARGET_REACH) {
            /* everybody on one side */
            c = true;
            if (rd8(battle_nmi_scratch_6) & TARGET_ENEMIES) {
                wr8(target_enemies, rd8(enemies_seen));
            } else {
                wr8(target_members, members_there());
            }
            inc8(several_targets_chosen);
        } else if (reach == TARGET_BOTH_SIDES) {
            c = true;
            wr8(target_members, members_there());
            wr8(target_enemies, rd8(enemies_seen));
            inc8(several_targets_chosen);
        } else if ((rd8(battle_nmi_scratch_6) & TARGET_REACH) == TARGET_WHOLE_GROUP) {
            c = true;
            if ((rd8(battle_nmi_scratch_6) & TARGET_ENEMIES) == 0) {
                bool left = chooser_stands_left();
                u8 members = members_there();

                members &= rd8(left ? (column_masks + 1) : (column_masks + 3));
                high = 0;
                wr8(target_members, members);
                inc8(several_targets_chosen);
                wr8(target_group, left ? PARTY_LEFT : PARTY_RIGHT);
            } else {
                u8 enemies = rd8(enemies_seen);

                enemies &= rd8(column_masks);
                if (enemies != 0) {
                    wr8(target_enemies, enemies);
                    inc8(several_targets_chosen);
                    wr8(target_group, ENEMIES_LEFT);
                } else {
                    enemies = rd8(enemies_seen);
                    enemies &= rd8(column_masks + 2);
                    wr8(target_enemies, enemies);
                    inc8(several_targets_chosen);
                    wr8(target_group, ENEMIES_RIGHT);
                }
            }
        } else if ((rd8(battle_nmi_scratch_6) & TARGET_ENEMIES) == 0) {
            bool left = chooser_stands_left();
            u16 chooser = rd16(menu_member);

            c = true;
            high = 0;
            wr8(target_members, rd8(figure_bits + chooser));
            wr8(target_group, left ? PARTY_LEFT : PARTY_RIGHT);
            wr8(target_place, LO(chooser));
        } else {
            struct r_a16_x8_c enemy = BattleGfxFindRightmostOfLeftEnemies();
            u8 group = ENEMIES_LEFT;

            if (!enemy.c) {
                enemy = BattleGfxFindLeftmostOfRightEnemies();
                group = ENEMIES_RIGHT;
            }
            wr8(target_enemies, LO(enemy.a));
            wr8(target_group, group);
            wr8(target_place, enemy.x);
            high = HI(enemy.a);
            c = enemy.c;
        }
    }
    if (rd8(targeting_flags) & TARGET_NO_PICKING) {
        wr8(several_targets_chosen, 0);
    }
    wr8(menu_steps, next_state);
    return (struct r_a16_c){W(high, next_state), c};
}
