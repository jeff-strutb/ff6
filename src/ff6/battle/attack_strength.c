/* Raised damage, contests of level, an esper by chance, and the attacks of a controlled enemy. */
#include "ff6.h"

/*
 * @routine C2:370B BattleRaiseDamage
 * WHAT IT DOES: Makes damage half as much again for each point counted at $BC.
 * HOW: Half of the damage as given is added $BC times, never above 65535, and the count is used up.
 * Left alone when bit 5 of $11A2 (defence does not count) and bit 4 of $B3 are both set.
 * WAITS: no.
 * Entry: a the damage. Exit: the raised damage.
 */
u16 BattleRaiseDamage(u16 a)
{
    u8 times = rd8(strength_steps);
    u16 marks, kinds;

    if (times == 0) {
        return a;
    }
    marks = (u16)(rd16(act_switches) << 1);
    kinds = rd16(attack_element);
    if (marks & kinds & 0x2000) {
        return a;
    }
    wr16(battle_scratch_1, a);
    wr16(battle_scratch_1, rd16(battle_scratch_1) >> 1);
    do {
        bool over = false;

        a = add16(a, rd16(battle_scratch_1), &over);
        if (over) {
            a = 0xFFFF;
        }
        times--;
    } while (times != 0);
    wr8(strength_steps, 0);
    return a;
}

/*
 * @routine C2:372F BattleMenuForControlled
 * WHAT IT DOES: Fills the member's menu with the four attacks of the enemy he controls.
 * HOW: The list goes to work RAM through WMDATA, 48 bytes into the member's menu, whose address the
 * table at C2:544A gives. Three bytes to an attack: its number from CF:3D00, a byte whose top bit
 * says that it cannot be chosen, and how it is aimed. It cannot be chosen when it costs more MP
 * than the enemy has. Costs and aims are in the attack data at C4:6AC0, 14 bytes to an attack.
 * WAITS: no.
 * Entry: x the member, y the enemy. Exit: nothing.
 */
void BattleMenuForControlled(u8 x, u8 y)
{
    enum { NO_ATTACK = 0xFF, ATTACKS = 4, ATTACK_SIZE = 14 };
    u16 attack_at;
    int i;

    wr16(WMADDL, (u16)(rd16(member_menu_places + x) + 0x0030));
    wr16(battle_scratch_1, (u16)(rd16(fighter_mp + y) + 1));
    attack_at = (u16)(rd16(monster_number_by_slot + y) << 2);
    wr8(WMADDH, 0);
    for (i = 0; i < ATTACKS; i++) {
        u8 attack = rd8(control_attacks + attack_at);
        u8 state = 0xFF;
        u8 aim = 0;

        wr8(WMDATA, attack);
        if (attack != NO_ATTACK) {
            u16 data = BattleMultiplyBytes(W(attack, ATTACK_SIZE));
            u8 cost = rd8(attack_cost + data);
            u8 plenty;

            aim = rd8(attack_records + data);
            plenty = rd8(battle_scratch_1 + 1);
            if (plenty != 0) {
                state = plenty >> 1;
            } else {
                state = cost >> 1;
                if (cost >= rd8(battle_scratch_1)) {
                    state |= 0x80;
                }
            }
        }
        wr8(WMDATA, state);
        wr8(WMDATA, aim);
        attack_at++;
    }
}

/*
 * @routine C2:3792 BattleLevelContest
 * WHAT IT DOES: Decides whether an attack that sets level against level fails, as a sketch or a
 * taking of control does.
 * HOW: 256 times the attacker's level divided by the target's. Below 256 that is the chance in 256
 * to succeed, above it is certain. With c set the target's level counts for two thirds only.
 * WAITS: no.
 * Entry: x the attacker, y the target, c the relic that helps. Exit: true for a failure.
 */
bool BattleLevelContest(u8 x, u8 y, bool c)
{
    u8 resistance = rd8(fighter_level + y);
    bool fails = false;
    u16 chance;

    if (c) {
        resistance = HI(BattleMultiplyBytes(W(resistance, 0xAA)));
    }
    chance = BattleDivide(W(rd8(fighter_level + x), 0), resistance).a;
    if (HI(chance) == 0) {
        fails = BattleRandomByte() >= LO(chance);
    }
    return fails;
}

/*
 * @routine C2:37DC BattleRandomEsper
 * WHAT IT DOES: Picks one of the espers' attacks by chance.
 * HOW: They are $36 and on. Two of them, $41 and $42, are never picked.
 * WAITS: no.
 * Entry: nothing. Exit: the attack.
 */
u8 BattleRandomEsper(void)
{
    enum { FIRST_ESPER = 0x36, CHOICES = 25, LEFT_OUT_FROM = 11 };
    u8 esper = LO(BattleRandomBelow(CHOICES));

    if (esper >= LEFT_OUT_FROM) {
        esper = (u8)(esper + 2);
    }
    return (u8)(esper + FIRST_ESPER);
}
