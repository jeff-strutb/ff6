/* battler_settling.c: after each act the changes that were asked for on every battler are made: to his gauge, speed,
   line of acts and menu. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_worldfall.h"
#include "battle/kefka_judgment.h"
#include "battle/kefkas_pupil.h"

u16 fighter_marks[BATTLERS];
TurnMarks battler_turn_marks[BATTLERS];
u16 gauge_step[BATTLERS];
u8 monster_gauge_speed;
u8 quick_battler;

/*
 * @routine C2:0986 BattleMenuShut
 * WHAT IT DOES: Shuts a member's command menu.
 * HOW: One whose gauge was full, and who is neither hidden nor leaving, gets in line to make ready again. That holds
 * for monsters too.
 */
static void shut_menu(u8 battler)
{
    if (!(fighters[battler].states & STATE_HIDDEN) && !(battlers_going & battler_bit(battler))
        && (fighter_marks[battler] & MARK_GAUGE_FULL)) {
        fighter_marks[battler] &= (u16)~MARK_GAUGE_FULL;
        BattleQueueGetReady(battler);
    }
    fighter_marks[battler] &= (u16)~(MARK_CHOOSES | MARK_MENU_ASKED);
    if (BattleMenuOf(battler) != NOBODY) {
        BattleGfxRequestCloseCommandWindow(BattleMenuOf(battler));
    }
}

/*
 * @routine C2:0977 BattleGaugeEmpty
 * WHAT IT DOES: Empties a battler's gauge and shuts his menu.
 */
static void empty_gauge(u8 battler)
{
    enum { LEAST_RUNNING = 0x100 };         /* below it a gauge rests */

    fighter_marks[battler] &= (u16)~(MARK_MENU_ASKED | MARK_WAITS_TO_ACT | MARK_WAIT_OVER | MARK_ACT_CANCELLED);
    battlers[battler].gauge = LEAST_RUNNING + battlers[battler].gauge % LEAST_RUNNING;
    shut_menu(battler);
}

/*
 * @routine C2:09B4 BattleCondemnedCountSet
 * WHAT IT DOES: Sets the count that a condemned battler has left.
 * HOW: 81 less the attacker's level and less a random number below that level, but at least 20.
 */
static void set_condemned_count(u8 battler)
{
    enum { COUNT_FROM = 81, COUNT_LEAST = 20 };
    int count = COUNT_FROM - attack.level - BattleRandomBelow(attack.level);

    fighters[battler].timers.doom = BattleDoomsCount() ? BattleDoomsCount()
        : count > COUNT_LEAST ? (u8)count : COUNT_LEAST;
}

/*
 * @routine C2:09D2 BattleGaugeSpeedSet
 * WHAT IT DOES: Works out how fast a battler's gauge fills: from his speed, from Haste or Slow, and for monsters from
 * the battle speed the player chose. Haste and Slow hold for his other timers too.
 */
static void set_gauge_speed(u8 battler)
{
    enum { PACE_SLOW = 32, PACE_PLAIN = 64, PACE_HASTE = 84, SPEED_MORE = 20 };
    int pace = PACE_PLAIN;
    int speed = battlers[battler].speed + SPEED_MORE;

    if (fighters[battler].states & STATE_SLOW) {
        pace = PACE_SLOW;
    } else if (fighters[battler].states & STATE_HASTE) {
        pace = PACE_HASTE;
    }
    fighters[battler].clock_speed = (u8)pace;
    if (battler >= MEMBERS) {
        speed = speed * monster_gauge_speed / 256;
    }
    gauge_step[battler] = (u16)(speed * (pace + pace / 2) / 16);
}

/*
 * @routine C2:0A0F BattleQueueEmpty
 * WHAT IT DOES: Throws away every act a battler has in line and strikes him out of those who make ready. A gauge that
 * rested is full after it, so that he can choose anew. The display shows a member as he stands.
 */
static void empty_line(u8 battler)
{
    enum { AT_REST = 0x100 };

    while (turn_queue[battler] != NO_ACT) {
        BattleQueueDropFirst(&turn_queue[battler]);
    }

    for (u8 place = ready_line.first; place != ready_line.end; place++) {       /* round from 255 to 0 */
        if (ready_line.battlers[place] == battler) {
            ready_line.battlers[place] = NOBODY;
        }
    }

    if (battlers[battler].gauge < AT_REST) {
        battlers[battler].gauge |= 0xFF00;
        fighter_marks[battler] &= (u16)~(MARK_MENU_ASKED | MARK_WAITS_TO_ACT | MARK_WAIT_OVER);
    }
    if (battler < MEMBERS) {
        BattleActNow(COMMAND_SHOW_BATTLER, battler);
    }
}

/*
 * @routine C2:09CE BattleCondemnedCountClear
 * WHAT IT DOES: Makes the changes that were asked for on one battler, in their order: a condemned one's count is ended
 * here too.
 */
static void do_requests(u8 battler)
{
    u8 requests = battler_requests[battler];

    battler_requests[battler] = 0;
    if (requests & REQUEST_JUMP) {
        BattleJumpUp(battler);
    }
    if (requests & REQUEST_SPELL_LIST) {
        BattleSpellListDim(battler);
    }
    if (requests & REQUEST_QUEUE_EMPTIED) {
        empty_line(battler);
        fighter_marks[battler] |= MARK_PASSED_OVER;
    }
    if (requests & REQUEST_CONDEMNED_BEGINS) {
        set_condemned_count(battler);
    }
    if (requests & REQUEST_CONDEMNED_ENDS) {
        fighters[battler].timers.doom = 0;
    }
    if ((requests & REQUEST_COMMANDS) && battler < MEMBERS) {
        BattleMenuCommandsJudge(battler);
    }
    if (requests & REQUEST_GAUGE_SPEED) {
        set_gauge_speed(battler);
    }
    if (requests & REQUEST_MORPH) {
        BattleMorphChange(battler);
    }
}

/* Whether a battler takes commands from the player at all. */
static bool chooses_himself(u8 member)
{
    enum { CHARACTER_UMARO = 13 };

    if (member >= MEMBERS || BattleIsJudgment()) {
        return BattleMenuOf(member) != NOBODY && (fighter_marks[member] & MARK_HERE);
    }
    return battlers[member].character != CHARACTER_UMARO && !goes_by_script(member) && !colosseum_match
        && !BattleIsPupil(member);
}

/*
 * @routine C2:091F BattleSettleMenuReady
 * WHAT IT DOES: Opens or shuts a member's command menu, as his state allows.
 * HOW: The one with Quick may choose at any time. When a member can choose, his gauge is full and he has no act in
 * line, his menu is asked for.
 */
static void settle_menu(u8 battler)
{
    const States kept_from_choosing = STATE_ZOMBIE | STATE_PETRIFY | STATE_WOUND | STATE_BERSERK | STATE_MUDDLE
        | STATE_SLEEP | STATE_DANCE | STATE_RAGE | STATE_HIDDEN;
    const Ties *ties = &fighters[battler].ties;

    if (!chooses_himself(battler)) {
        return;
    }
    fighter_marks[battler] |= MARK_CHOOSES;
    if (battler == quick_battler) {
        fighter_marks[battler] |= MARK_WAITS_TO_ACT | MARK_GAUGE_FULL;
    }
    if ((battlers_going & battler_bit(battler)) || ties->seized_by != NOBODY || ties->charmed_by != NOBODY
        || !BattleStatusNoneOf(battler, kept_from_choosing)) {
        shut_menu(battler);
        return;
    }
    if ((fighter_marks[battler] & MARK_GAUGE_FULL) && turn_queue[battler] == NO_ACT) {
        fighter_marks[battler] |= MARK_WAITS_TO_ACT;
        BattleClockOpenWindow(battler);
    }
}

/*
 * @routine C2:08C6 BattleSettleGaugeRuns
 * WHAT IT DOES: Says whether a battler's gauge may run and whether he may act. One who was only held up when his turn
 * came, and still has an act in line, goes back to where he was waiting.
 */
static void settle_gauge(u8 battler)
{
    const States states = fighters[battler].states;

    fighter_marks[battler] |= MARK_STOPPED | MARK_HELD;
    if ((quick_battler != NOBODY && battler != quick_battler)
        || (states & (STATE_PETRIFY | STATE_WOUND | STATE_STOP))) {
        return;
    }
    fighter_marks[battler] &= (u16)~MARK_STOPPED;
    if (battler_controlled_by(battler) != NOBODY || (states & (STATE_SLEEP | STATE_FREEZE))
        || fighters[battler].ties.seized_by != NOBODY) {
        return;
    }
    fighter_marks[battler] &= (u16)~MARK_HELD;
    if (!(fighter_marks[battler] & MARK_PASSED_OVER)) {
        return;
    }
    fighter_marks[battler] &= (u16)~MARK_PASSED_OVER;
    if (turn_queue[battler] == NO_ACT) {
        return;
    }
    if (fighter_marks[battler] & MARK_WAITS_FOR_TURN) {
        BattleQueueTurn(battler);
    } else {
        BattleQueueGetReady(battler);
    }
}

/*
 * @routine C2:0A4A BattleNearDeathRelics
 * WHAT IT DOES: When a battler comes near death, casts what his relics promise: Safe, Shell, Reflect. Once in a battle.
 */
static void cast_by_relics(u8 battler)
{
    enum { SPELL_SHELL = 0x1C, SPELL_REFLECT = 0x24, SPELL_SAFE = 0x25 };
    static const struct { u8 relic, spell; } promises[] = {
        { RELIC_LAST_SAFE, SPELL_SAFE }, { RELIC_LAST_SHELL, SPELL_SHELL }, { RELIC_LAST_REFLECT, SPELL_REFLECT },
    };

    if ((fighter_marks[battler] & MARK_STOPPED) || !(fighters[battler].states & STATE_NEAR_DEATH)
        || !battler_turn_marks[battler].relics_to_answer) {
        return;
    }
    battler_turn_marks[battler].relics_to_answer = false;
    for (int i = 0; i < 3; i++) {
        if (battlers[battler].near_death_relics & promises[i].relic) {
            act_operands[0] = promises[i].spell;
            BattleActNow(COMMAND_AIMED_SPELL, battler);
        }
    }
}

/*
 * @routine C2:0A41 BattleDefendEnd
 * WHAT IT DOES: A battler no longer defends.
 */
void BattleDefendEnd(u8 battler)
{
    fighter_marks[battler] &= (u16)~MARK_DEFENDS;
}

/*
 * @routine C2:083F BattleSettleAll
 * WHAT IT DOES: Goes through all ten battlers and makes the changes that were asked for on each. Then, asked for or
 * not, it settles whether a member may open his menu, whether the gauge may run, and whether relics cast something now
 * that he is near death. With it the act is over: who was hit by it has been hit before.
 */
void BattleSettleAll(void)
{
    for (int i = BATTLERS - 1; i >= 0; i--) {
        u8 battler = (u8)i;

        if (!(fighter_marks[battler] & MARK_HERE)) {
            continue;
        }
        last_hit[battler].in_this_act = false;
        if ((fighters[battler].states & STATE_WOUND) || (fighter_marks[battler] & MARK_ACT_CANCELLED)) {
            empty_gauge(battler);
        }
        do_requests(battler);
        settle_menu(battler);
        settle_gauge(battler);
        if (fighter_marks[battler] & (MARK_STOPPED | MARK_HELD)) {
            BattleDefendEnd(battler);
        }
        cast_by_relics(battler);
    }
}

/*
 * @routine C2:0A91 BattlePartyQueuesEmpty
 * WHAT IT DOES: Throws away the acts that the members who still stand have in line, but for those in the air from a
 * Jump.
 */
void BattlePartyQueuesEmpty(void)
{
    for (int i = MEMBERS - 1; i >= 0; i--) {
        if (battlers_able & ~battlers_off_ground & battler_bit((u8)i)) {
            empty_line((u8)i);
        }
    }
}
