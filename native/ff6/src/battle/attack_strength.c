/* attack_strength.c: raised damage, contests of level, an esper by chance, and the attacks of a controlled enemy. */
#include "battle/battle_rules.h"
#include "data/menu_items_tables.h"

/*
 * @routine C2:370B BattleRaiseDamage
 * WHAT IT DOES: Makes damage half as much again for each step that was counted, never above 65535, and uses the steps
 * up.
 * HOW: Half of the damage as given is added each time. An attack that pays no heed to defence is left as it is, and
 * keeps the steps, unless this act raises such ones too.
 */
u16 BattleRaiseDamage(u16 damage)
{
    u32 raised;

    if (strength_steps == 0) {
        return damage;
    }
    if ((attack.flags_1 & ATTACK_IGNORES_DEFENCE) && !act_switches.raised_past_defence) {
        return damage;
    }
    raised = damage + (u32)(damage / 2) * strength_steps;
    strength_steps = 0;
    return raised > 0xFFFF ? 0xFFFF : (u16)raised;
}

/*
 * @routine C2:372F BattleMenuForControlled
 * WHAT IT DOES: Fills the member's menu with the four attacks of the enemy he controls. One cannot be chosen when it
 * costs more magic points than the enemy has.
 */
void BattleMenuForControlled(u8 member, u8 enemy)
{
    for (int n = 0; n < MENU_COMMANDS; n++) {
        u8 number = control_attacks[battlers[enemy].monster_number][n];
        MemberCommand *entry = &controlled_attacks[member][n];

        *entry = (MemberCommand){ .command = number, .barred = true };
        if (number != NOTHING) {
            entry->barred = attack_records[number].mp_cost > fighters[enemy].mp;
            entry->aim = attack_records[number].aim;
        }
    }
}

/*
 * @routine C2:3792 BattleLevelContest
 * WHAT IT DOES: Decides whether an attack that sets level against level fails, as Sketch or Control does.
 * HOW: 256 times the attacker's level divided by the target's. Below 256 that is the chance in 256 to succeed, above it
 * is certain. With the relic for it the target's level counts for two thirds only.
 */
bool BattleLevelContest(u8 attacker, u8 target, bool relic_helps)
{
    enum { TWO_THIRDS = 0xAA };
    u8 resistance = fighters[target].level;
    u16 chance;

    if (relic_helps) {
        resistance = (u8)BattleScaleBy256th(resistance, TWO_THIRDS);
    }
    chance = BattleDivide((u16)(fighters[attacker].level * 256), resistance, NULL);
    return chance < 256 && BattleRandomByte() >= chance;
}

/*
 * @routine C2:37DC BattleRandomEsper
 * WHAT IT DOES: Picks one of the espers' attacks by chance, those of the bonus content among them. Two of the
 * original's 27 are never picked.
 */
u16 BattleRandomEsper(void)
{
    enum { FIRST_LEFT_OUT = 11, LEFT_OUT = 2 };
    u8 espers = bonus_there() ? ESPERS : ESPER_LEVIATHAN;
    u8 esper = BattleRandomBelow(espers - LEFT_OUT);

    if (esper >= FIRST_LEFT_OUT) {
        esper += LEFT_OUT;
    }
    return attack_of_esper(esper);
}
