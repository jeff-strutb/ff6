/* kefkas_side.c: Kefka at the Sealed Gate, against the Espers, in Thamasa, and with Sabin at the camp before Doma
 * (tools/convert/kefka_battles.py).
 *
 * Where he fights the heroes, General Leo or Shadow he stands on the left, as they see him. They go by scripts and he
 * has the menu. At the Gate and in Thamasa they are the original's battles, so they end as those do: nobody of theirs
 * falls.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_worldfall.h"
#include "battle/kefka_figaro.h"
#include "battle/kefka_narshe.h"
#include "battle/kefkas_pupil.h"
#include "battle/kefkas_side.h"

/* The battles, and those of the monsters' numbers that are asked about (tools/convert/kefka_monsters.py). */
enum { AT_THE_GATE = 649, FIRST_ESPER = 651, LAST_ESPER = 656, WITH_LEO = 658, WITH_SHADOW = 659, WITH_SABIN = 660,
       WITH_EMPEROR = 680 };
enum { LOCKE = 434, EDGAR, SABIN, LEO, SHADOW, PURSUER };   /* the last is Sabin again, at the camp */
enum { EMPEROR = 453 };                 /* no monster: only his name (tools/convert/kefka_statues.py) */
enum { SHADOWS_PLACE = 1 };             /* his shadow's among the monsters */

static u16 battle_now(void)
{
    return battle_request.formation;
}

bool BattleFromKefkasSide(void)
{
    return battle_now() == AT_THE_GATE || battle_now() == WITH_LEO || BattleOneAgainstKefka()
        || BattleOfTheArmors() || BattleAtNarshe();
}

bool BattleIsPlayed(u8 character)
{
    return character == (BattleOfTheArmors() ? CHARACTER_IN_ARMOR : CHARACTER_KEFKA);
}

bool BattleOneAgainstKefka(void)
{
    return battle_now() == WITH_SHADOW || battle_now() == WITH_SABIN;
}

bool BattleKefkaUnseen(void)
{
    return battle_now() == WITH_LEO;
}

bool BattleShadowIsDown(void)
{
    return BattleKefkaUnseen() && monster_hp_shown[SHADOWS_PLACE] == 0;
}

bool BattleWithEspers(void)
{
    return battle_now() >= FIRST_ESPER && battle_now() <= LAST_ESPER;
}

static bool is_kefka(u8 battler)
{
    return battler < MEMBERS && BattleIsPlayed(battlers[battler].character);
}

/* Shadow goes down on his knees at the first blow, gets up again, and falls at the second. */
static u16 least_of_shadow(const Fighter *fighter)
{
    enum { KNEELS_AT = 8 };
    u16 low = fighter->hp_most / KNEELS_AT;

    return fighter->hp > low ? low : 0;
}

u16 BattleLeastPoints(u8 target)
{
    enum { SHARE_HELD = 4, SHARE_ON_KNEES = 9 };
    const Fighter *fighter = &fighters[target];
    bool holds_out = false;

    if (battle_now() == WITH_SHADOW) {
        if (target < MEMBERS && !is_kefka(target)) {
            return least_of_shadow(fighter);
        }
        holds_out = is_kefka(target);
    } else if (BattleOfNarsheColumn()) {
        return target < MEMBERS && (party_as_enemies & battler_bit(target)) == 0 ? fighter->hp_most / SHARE_ON_KNEES : 0;
    } else if (BattleTerraCastsFire() && is_kefka(target)) {
        return 1;
    } else if (BattleFromKefkasSide()) {
        holds_out = !is_kefka(target) && (target < MEMBERS || BattleOfTheArmors());
    } else if (battle_now() == LAST_ESPER) {
        holds_out = target >= MEMBERS;
    }
    return holds_out ? fighter->hp_most / SHARE_HELD : BattleLeastInWreckage(target);
}

bool BattleRunsFromSabin(void)
{
    return battle_now() == WITH_SABIN;
}

bool BattleMemberRuns(u8 member)
{
    return BattleRunsFromSabin() ? is_kefka(member) : (party_as_enemies & battler_bit(member)) == 0;
}

bool BattleWardsOffAll(u8 target)
{
    return BattleRunsFromSabin() && target < MEMBERS && !is_kefka(target);
}

bool BattleKefkaMayFall(void)
{
    return battle_now() == LAST_ESPER;
}

bool BattleEspersGoOn(void)
{
    enum { SAID_AND_DONE = 0 };         /* the variable in which their scripts keep it */

    if (!BattleWithEspers() || battle_now() == LAST_ESPER) {
        return false;
    }
    battle_time = 0;                    /* the next one's time, and what it has said and done, begin anew */
    script_variables[SAID_AND_DONE] = 0;
    BattleNextFormation((u16)(battle_now() + 1));
    return true;
}

bool BattleListKefkasFoes(void (*list)(u16 monster))
{
    switch (battle_now()) {
    case AT_THE_GATE:
        list(LOCKE);
        list(EDGAR);
        list(SABIN);
        return true;
    case WITH_LEO:
        list(LEO);
        return true;
    case WITH_SHADOW:
        list(SHADOW);
        return true;
    case WITH_SABIN:
        list(PURSUER);
        return true;
    case WITH_EMPEROR:
        list(EMPEROR);
        return true;
    }
    return BattleListTheHeroes(list) || BattleListNarshesHeroes(list);
}
