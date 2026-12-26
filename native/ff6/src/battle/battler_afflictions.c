/* battler_afflictions.c: what a battler's new states do to him and to those he is tied to: death, zombies, Control. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"

BattleEndWay battle_end_way;
s8 quick_turns;
u8 monster_gone_inside;
u8 member_entered;

/*
 * @routine C2:0728 BattleDeathTakeBack
 * WHAT IT DOES: Takes the wound off a battler before it has had any effect.
 */
static void BattleDeathTakeBack(u8 battler)
{
    fighters[battler].states &= ~STATE_WOUND;
    battler_requests[battler] &= (u8)~REQUEST_QUEUE_EMPTIED;
}

/*
 * @routine C2:0710 BattleDeathInTheAir
 * WHAT IT DOES: A battler who falls while he is up from a Jump is not dead yet: he falls apart after his next act.
 */
static void BattleDeathInTheAir(u8 battler)
{
    if (battlers_off_ground & battler_bit(battler)) {
        BattleDeathTakeBack(battler);
        battler_turn_marks[battler].doomed = true;
    }
}

/*
 * @routine C2:0783 BattleGaugeAskRestart
 * WHAT IT DOES: Has a battler's gauge emptied and started again at the next settling.
 */
static void BattleGaugeAskRestart(u8 battler)
{
    fighter_marks[battler] |= MARK_ACT_CANCELLED;
    BattlePutRightLater(REQUEST_QUEUE_EMPTIED, battler);
    fighter_marks[battler] &= (u16)~MARK_GAUGE_FULL;
}

/*
 * @routine C2:075B BattleControlEnd
 * WHAT IT DOES: Ends the Control of one battler over another; both start their gauges again.
 */
static void BattleControlEnd(u8 controlled, u8 controller)
{
    fighters[controller].window_as_controller = false;
    fighters[controller].states &= ~STATE_CONTROLS;
    fighters[controlled].ties.controlled_by = NOBODY;
    fighters[controlled].ties.controlled_ends = false;
    fighters[controller].ties.controls = NOBODY;
    fighters[controller].ties.controls_ends = false;
    battlers_turned_round &= (BattlerSet)~(battler_bit(controlled) & ALL_MONSTERS);
    BattleGaugeAskRestart(controlled);
    BattleGaugeAskRestart(controller);
}

/*
 * @routine C2:0739 BattleControlCutMarked
 * WHAT IT DOES: Ends Control between a battler and the one who controls him, or the one he controls, where it was
 * marked to end.
 */
static void BattleControlCutMarked(u8 battler)
{
    const Ties *ties = &fighters[battler].ties;

    if (ties->controlled_by != NOBODY && ties->controlled_ends) {
        BattleControlEnd(battler, ties->controlled_by);
    }
    if (ties->controls != NOBODY && ties->controls_ends) {
        BattleControlEnd(ties->controls, battler);
    }
}

/*
 * @routine C2:07AD BattleControlMarkBroken
 * WHAT IT DOES: Marks a battler's ties of Control to be ended when he can no longer hold or be held.
 */
static void BattleControlMarkBroken(u8 battler)
{
    const States breaks = STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE | STATE_BERSERK | STATE_MUDDLE | STATE_SLEEP
        | STATE_DANCE | STATE_STOP | STATE_RAGE | STATE_FREEZE;
    Ties *ties = &fighters[battler].ties;

    if (!BattleStatusNoneOf(battler, breaks)) {
        ties->controls_ends = ties->controls != NOBODY;
        ties->controlled_ends = ties->controlled_by != NOBODY;
    }
}

/*
 * @routine C2:0799 BattleLifeThreeRaise
 * WHAT IT DOES: Brings back a dead battler who had Life 3: that is spent, a monster is taken off those still standing,
 * and the spell is cast on him at once.
 */
static void BattleLifeThreeRaise(u8 battler)
{
    enum { SPELL_LIFE = 0x30 };

    fighters[battler].states &= ~STATE_LIFE_3;
    monsters_left &= (u8)~monsters_of(battler_bit(battler));
    act_operands[0] = SPELL_LIFE;
    BattleActNow(COMMAND_AIMED_SPELL, battler);
}

/*
 * @routine C2:082D BattleTokenTieCut
 * WHAT IT DOES: Cuts one tie between a battler and the one who takes blows for him.
 */
static void BattleTokenTieCut(u8 battler, u8 protector)
{
    fighters[battler].ties.protected_by = NOBODY;
    fighters[protector].ties.protects = NOBODY;
}

/*
 * @routine C2:0836 BattleCharmTieCut
 * WHAT IT DOES: Cuts one tie of charm.
 */
static void BattleCharmTieCut(u8 charmer, u8 charmed)
{
    fighters[charmer].ties.charmed = NOBODY;
    fighters[charmed].ties.charmed_by = NOBODY;
}

/* The monster that has gone into a member comes out again. First it is made to go once more, in the way that keeps the
   battle from ending before it is there. The numbers after are the manner in which the display shows it. */
static void monster_comes_out(void)
{
    enum { WAY_GOES_BATTLE_STAYS = 4, WAY_COMES = 2, MANNER_OF_GOING = 0, MANNER_OF_COMING = 8 };

    act_operands[1] = monsters_of(battler_bit(monster_gone_inside));
    act_operands[0] = WAY_GOES_BATTLE_STAYS;
    BattleActNow(COMMAND_MONSTERS_COME_GO, MANNER_OF_GOING);
    act_operands[0] = WAY_COMES;
    BattleActNow(COMMAND_MONSTERS_COME_GO, MANNER_OF_COMING);
    monster_gone_inside = NOBODY;
    member_entered = NOBODY;
}

/*
 * @routine C2:07C8 BattleTiesEnd
 * WHAT IT DOES: Ends whatever ties a battler has to others, and his Quick, when he falls or leaves. If a monster has
 * gone into him, it comes out.
 * HOW: Control, over another or by another, is marked to be cut when the afflictions are next settled.
 */
void BattleTiesEnd(u8 battler)
{
    Ties *ties = &fighters[battler].ties;

    ties->controls_ends = ties->controls != NOBODY;
    ties->controlled_ends = ties->controlled_by != NOBODY;
    if (battler == member_entered) {
        monster_comes_out();
    }
    if (ties->protected_by != NOBODY) {
        BattleTokenTieCut(battler, ties->protected_by);
    }
    if (ties->protects != NOBODY) {
        BattleTokenTieCut(ties->protects, battler);
    }
    if (ties->charmed != NOBODY) {
        BattleCharmTieCut(battler, ties->charmed);
    }
    if (ties->charmed_by != NOBODY) {
        BattleCharmTieCut(ties->charmed_by, battler);
    }
    if (battler == quick_battler) {
        quick_battler = NOBODY;
        quick_turns = -1;
    }
}

/* What a battler's states mean for him now that they are in force. */
static void settle(u8 battler)
{
    enum { CHARACTER_BANON = 14 };
    Fighter *fighter = &fighters[battler];

    BattleControlMarkBroken(battler);
    if (fighter->states & (STATE_WOUND | STATE_ZOMBIE)) {
        fighter->hp = 0;
    }
    if (fighter->states & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)) {
        monsters_fallen |= monsters_of(battler_bit(battler));
        BattleTiesEnd(battler);
    }
    if (!(fighter->states & STATE_WOUND)) {
        return;
    }
    if (battler < MEMBERS && battlers[battler].character == CHARACTER_BANON) {
        battle_end_way = END_LOST_BY_MESSAGE;
    }
    BattleDeathInTheAir(battler);
    if (fighter->states & STATE_ZOMBIE) {
        BattleDeathTakeBack(battler);
    }
    if ((fighter->states & STATE_WOUND) && (fighter->states & STATE_LIFE_3)) {
        BattleLifeThreeRaise(battler);
    }
}

/*
 * @routine C2:069B BattleAfflictionsSettle
 * WHAT IT DOES: Goes through all ten battlers after an act and settles what their states mean: who no longer controls
 * whom, whose hit points are gone, who has fallen, who comes back by Life 3.
 * HOW: Only battlers in the battle and not among those still to come. The dead and zombies have 0 hit points. The
 * dead, the petrified and zombies lose their ties. When Banon falls the battle is lost. Those who died in the air, and
 * zombies, are not dead after all. Then the ties of Control that were marked are cut, and the states are copied for the
 * windows. The points are not: the act that changed them has not been shown yet.
 */
void BattleAfflictionsSettle(void)
{
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        if ((fighter_marks[battler] & MARK_HERE) && !(battlers_coming & battler_bit(battler))) {
            settle(battler);
        }
    }
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        BattleControlCutMarked(battler);
    }
    BattlePanelStates();
}
