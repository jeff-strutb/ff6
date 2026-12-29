/* kefka_narshe.c: the battles of Narshe from below (tools/convert/kefka_narshe.py). */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_narshe.h"

/* The numbers that their names are listed by; those of the three pairs, and of the three together. */
enum { TERRA = 496, EDGAR, CELES, LOCKE, CYAN, SABIN, TERRA_BELOW, CELES_BELOW, CYAN_BELOW };
enum { PAIRS = 3 };

void BattleNarsheSpellCaught(u8 attacker)
{
    enum { SAID_AND_DONE = 0, CAUGHT = 0x20 };  /* the variable in which the scripts keep it, and the bit */

    if (BattleWithCeles() && attacker < MEMBERS && battlers[attacker].character == CHARACTER_KEFKA) {
        script_variables[SAID_AND_DONE] |= CAUGHT;
    }
}

u8 BattleNarsheOnTheirKnees(void)
{
    enum { SHARE = 8 };                 /* below this he can only kneel: kefkas_side.c holds him at a little less */
    u8 members = 0;

    for (u8 member = 0; member < MEMBERS && BattleAtNarshe(); member++) {
        const MemberPanel *panel = &member_panels[member];

        if ((party_as_enemies & battler_bit(member)) == 0 && panel->hp <= panel->hp_most / SHARE) {
            members |= (u8)(1u << member);
        }
    }
    return members;
}

bool BattleListNarshesHeroes(void (*list)(u16 monster))
{
    if (BattleOfNarsheColumn()) {
        u16 first = (u16)(TERRA + (battle_request.formation - FIRST_OF_COLUMNS) % PAIRS * 2);

        list(first);
        list((u16)(first + 1));
        return true;
    }
    if (BattleWithCeles()) {
        list(TERRA_BELOW);
        list(CELES_BELOW);
        list(CYAN_BELOW);
        return true;
    }
    return false;
}
