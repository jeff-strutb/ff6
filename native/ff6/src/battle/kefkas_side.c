/* kefkas_side.c: Kefka at the Sealed Gate, against the Espers and in Thamasa (tools/convert/kefka_battles.py).
 *
 * Where he fights the heroes or General Leo he stands on the left, as they see him. They go by scripts and he has the
 * menu. They are the original's battles, so they end as those do: nobody of theirs falls.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_pupil.h"
#include "battle/kefkas_side.h"

/* The battles, and those of the monsters' numbers that are asked about (tools/convert/kefka_monsters.py). */
enum { AT_THE_GATE = 649, FIRST_ESPER = 651, LAST_ESPER = 656, WITH_LEO = 658, WITH_SHADOW = 659 };
enum { LOCKE = 434, EDGAR, SABIN, LEO };
enum { SHADOWS_PLACE = 1 };             /* his shadow's among the monsters */

static u16 battle_now(void)
{
    return battle_request.formation;
}

bool BattleFromKefkasSide(void)
{
    return battle_now() == AT_THE_GATE || battle_now() == WITH_LEO;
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
    return battler < MEMBERS && battlers[battler].character == CHARACTER_KEFKA;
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
    enum { SHARE_HELD = 4 };
    const Fighter *fighter = &fighters[target];
    bool holds_out = false;

    if (BattleFromKefkasSide()) {
        holds_out = target < MEMBERS && !is_kefka(target);
    } else if (battle_now() == LAST_ESPER) {
        holds_out = target >= MEMBERS;
    } else if (battle_now() == WITH_SHADOW) {
        if (target < MEMBERS && !is_kefka(target)) {
            return least_of_shadow(fighter);
        }
        holds_out = is_kefka(target);
    }
    return holds_out ? fighter->hp_most / SHARE_HELD : 0;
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
    }
    return false;
}
