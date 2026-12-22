/* What battlers remember of who struck them and with what, and what Strago learns from it. */
#include "ff6.h"

/*
 * @routine C2:35E3 BattleRememberAttack
 * WHAT IT DOES: Writes down for a target who attacked it and how, for scripts that answer attacks.
 * HOW: For each thing that counts there is a byte with the thing at $3D48 and on, and one with the
 * attacker at $3290 and on: the command, the spell and the item if there were any, the element.
 * WAITS: no.
 * Entry: x the attacker, y the target. Exit: nothing.
 */
void BattleRememberAttack(u8 x, u8 y)
{
    enum { NONE = 0xFF };
    u8 spell, item;

    BattleRememberAttacker(x, y);
    wr8(attacked_by + y, x);
    wr8(suffered_command + y, rd8(command_given));
    spell = rd8(attack_used);
    if (spell != NONE) {
        wr8(suffered_attack + y, spell);
        wr8(spelled_by + y, x);
    }
    item = rd8(item_used);
    if (item != NONE) {
        wr8(suffered_item + y, item);
        wr8(item_used_by + y, x);
    }
    wr8(suffered_element + y, rd8(attack_element));
    wr8(element_used_by + y, x);
}

/*
 * @routine C2:361B BattleRememberAttacker
 * WHAT IT DOES: Notes who attacked a battler last in this turn; if somebody is noted already, a coin
 * decides between them.
 * HOW: $32E0 holds the attacker's place with the top bit set.
 * WAITS: no.
 * Entry: x the attacker, y the target. Exit: nothing.
 */
void BattleRememberAttacker(u8 x, u8 y)
{
    if ((rd8(last_hit_by + y) & 0x80) && !BattleTossCoin()) {
        return;
    }
    wr8(last_hit_by + y, 0x80 | x >> 1);
}

/*
 * @routine C2:362F BattleRememberAttackerIfNone
 * WHAT IT DOES: Notes who attacked a battler, unless somebody is noted already.
 * HOW: The carry goes into the top bit of $32E0: set, it is a note like that of BattleRememberAttacker,
 * clear, the place is only a hint that a later one replaces.
 * WAITS: no.
 * Entry: x the attacker, y the target, c the top bit. Exit: nothing.
 */
void BattleRememberAttackerIfNone(u8 x, u8 y, bool c)
{
    if (!(rd8(last_hit_by + y) & 0x80)) {
        wr8(last_hit_by + y, (u8)((c ? 0x80 : 0) | x >> 1));
    }
}

/*
 * @routine C2:36D6 BattleStragoSeesLore
 * WHAT IT DOES: Lets Strago learn a lore he has just seen used.
 * HOW: The attack must be one he can learn (bit 2 of $11A3), and he must be there and able to see
 * and think. The lores begin at attack $8B; those not known yet are put on the list at $3A84, which
 * the end of the battle works through.
 * WAITS: no.
 * Entry: y anything. Exit: Strago's place if it was looked up, else y as it came.
 */
u8 BattleStragoSeesLore(u8 y)
{
    enum { CAN_BE_LEARNED = 0x04, FIRST_LORE = 0x8B, LORE_BYTES = 3 };
    struct r_a8_x8 bit;
    u8 known;

    if (!(rd8(attack_flags_2) & CAN_BE_LEARNED)) {
        return y;
    }
    y = rd8(slot_of_character + 7);
    if ((y & 0x80) || !BattleStatusNoneOf(y, 0x2310, 0xB0C3)) {
        return y;
    }
    bit = BattleBitInTable((u8)(rd8(act_shown_number) - FIRST_LORE), false);
    if (bit.x < LORE_BYTES) {
        known = rd8(lores_known + bit.x);
        if (!(known & bit.a)) {
            wr8(lores_seen + bit.x, rd8(lores_seen + bit.x) | bit.a);
        }
    }
    return y;
}

/*
 * @routine C2:384A BattleTakeOutOfFight
 * WHAT IT DOES: Marks a battler to be hidden and to die, and notes who did it.
 * HOW: Bit 5 of the states to set at $3DE9 hides it; the rest is BattleMarkDead.
 * WAITS: no.
 * Entry: x the battler, y the one whose note is made, c goes into the note. Exit: nothing.
 */
void BattleTakeOutOfFight(u8 x, u8 y, bool c)
{
    set8(states_set_marked_2 + 1 + x, 0x20);
    BattleMarkDead(x, y, c);
}

/*
 * @routine C2:3852 BattleMarkDead
 * WHAT IT DOES: Marks a battler to be wounded when the states are next put in force.
 * HOW: Notes it as the attacker of y if y has none, and sets bit 7 of the states to set at $3DD4.
 * WAITS: no.
 * Entry: x the battler, y the one whose note is made, c goes into the note. Exit: nothing.
 */
void BattleMarkDead(u8 x, u8 y, bool c)
{
    BattleRememberAttackerIfNone(x, y, c);
    set8(states_set_marked_1 + x, 0x80);
}
