/* command_lines.c: acts waiting to be carried out: taking them from the menus and putting them into lines. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"

MenuChoice menu_commands[MENU_CHOICES];
u8 menu_choice_next;
BattlerLine ready_line;
BattlerLine turn_line;
BattlerLine counter_line;
u8 forced_action;
u16 battler_item_held[BATTLERS];
u8 dance_picked;

/*
 * @routine C2:4D77 BattleCommandKeep
 * @routine C2:4D6D BattleCommandTargets
 * WHAT IT DOES: Sets the act that is about to go into a line, and at whom it is aimed. One who is a zombie or out of
 * his mind has no say in that: his targets are found when the time comes.
 */
static void BattleCommandKeep(CommandChoice act, BattlerSet targets, u8 member)
{
    action_to_queue = act;
    act_targets = fighters[member].states & (STATE_ZOMBIE | STATE_MUDDLE) ? 0 : targets;
}

/* What the reels gave: an attack, or an esper by chance. The first two results have a side of their own beside what
   the player aimed at: all members, or all monsters. Members who fight on the other side are turned over in both. */
static u16 slots_attack(u8 result, BattlerSet *targets)
{
    enum { RESULT_ON_PARTY = 0, RESULT_ON_MONSTERS = 1 };

    if (result == RESULT_ON_PARTY || result == RESULT_ON_MONSTERS) {
        *targets |= result == RESULT_ON_PARTY ? ALL_MEMBERS : ALL_MONSTERS;
        *targets ^= members_of(party_as_enemies);
    }
    return slots_attacks[result] == NOTHING ? BattleRandomEsper() : slots_attacks[result];
}

/* Commands that number what they offer from 0 become attacks here. What would lie past the last attack is a plain
   blow, by which BattleCommandBlitz knows that the buttons were wrong. */
static u16 numbered_attack(u8 command, u16 what)
{
    enum { ATTACK_BLOW = 0xEE };

    if (command == COMMAND_SUMMON) {
        return attack_of_esper(what);
    }
    if (command == COMMAND_MAGIC) {
        return attack_of_spell(what);
    }
    for (int i = 0; i < NUMBERED_COMMANDS; i++) {
        if (numbered_commands[i].command == command) {
            int number = what + numbered_commands[i].first_attack;

            return number < OLD_ATTACKS ? (u16)number : ATTACK_BLOW;
        }
    }
    return what;
}

/*
 * WHAT IT DOES: An item is in a member's hand: chosen, and so out of the bag, or stolen; NOTHING when he has chosen
 * something else to do. What he still had there goes back in the bag first: an item he never got to use, or what he
 * stole a moment before.
 */
void BattleItemTakeInHand(u8 member, u16 item)
{
    if (battler_item_held[member] != NOTHING) {
        items_to_hand_back |= members_of(battler_bit(member));
        BattleItemsHandBack();
    }
    battler_item_held[member] = item;
}

/*
 * @routine C2:4D89 BattleCommandToAttack
 * WHAT IT DOES: Turns what was chosen in a menu into what comes of it: which esper, which step of a dance, which act of
 * a rage, which Blitz, what the reels gave.
 * HOW: X-Magic counts as Magic. An esper called without being named is the one the member wears, and he has called him
 * with this. A Blitz that is not known is none. Some commands have no targets yet. Whatever he chooses, an item from
 * before that he never got to use goes back in the bag.
 */
static CommandChoice BattleCommandToAttack(CommandChoice act, BattlerSet *targets, u8 member)
{
    if (act.command == COMMAND_X_MAGIC) {
        act.command = COMMAND_MAGIC;
    }
    BattleItemTakeInHand(member, act.command == COMMAND_ITEM || act.command == COMMAND_THROW ? act.what : NOTHING);
    switch (act.command) {
    case COMMAND_SUMMON:
        if (act.what == NOTHING) {
            act.what = member_esper[member];
        }
        summons_used |= (u8)(1 << member);
        break;
    case COMMAND_SLOT:
        act.what = slots_attack(act.what, targets);
        break;
    case COMMAND_DANCE:
        dance_chosen[member] = act.what;
        act.what = BattleDanceStepAtRandom(member);
        break;
    case COMMAND_RAGE:
        rage_monster[member] = act.what;                /* 255 is a rage like any other here */
        act.what = BattleRageAttackAtRandom(member);
        break;
    case COMMAND_MIMIC:
        /* A dance or a rage of his own from before must not stand in the way of the one he may mimic now. */
        dance_chosen[member] = NOTHING;
        rage_monster[member] = NO_RAGE;
        break;
    case COMMAND_BLITZ:
        if (act.what >= 8 || !(game.blitzes & 1 << act.what)) {
            act.what = NOTHING;
        }
        break;
    default:
        break;
    }
    act.what = numbered_attack(act.command, act.what);
    if (bit_get(commands_without_targets, act.command)) {
        *targets = 0;
    }
    return act;
}

/*
 * @routine C2:4D1F BattleCommandsFromMenus
 * WHAT IT DOES: Takes over every command that the player has chosen since the last time. The member no longer waits for
 * a command and gets in line to make ready, and the command goes to the end of his turns; X-Magic makes two of them.
 */
void BattleCommandsFromMenus(void)
{
    while (menu_commands[menu_choice_next].member != NOBODY) {
        MenuChoice *choice = &menu_commands[menu_choice_next];
        u8 member = choice->member;
        BattlerSet targets = choice->first.targets;
        CommandChoice act;

        choice->member = NOBODY;
        menu_choice_next = (menu_choice_next + 1) % MENU_CHOICES;
        if (BattleMenuTaken(choice, BattleOfMenu(member))) {
            continue;
        }
        BattleQueueGetReady(member);
        fighter_marks[member] &= (u16)~(MARK_MENU_ASKED | MARK_GAUGE_FULL);

        act = BattleCommandToAttack((CommandChoice){ choice->command, choice->first.what }, &targets, member);
        BattleCommandKeep(act, targets, member);
        BattleActTurn(member);
        if (choice->command == COMMAND_X_MAGIC) {
            act = (CommandChoice){ COMMAND_X_MAGIC, attack_of_spell(choice->second.what) };
            BattleCommandKeep(act, choice->second.targets, member);
            BattleActTurn(member);
        }
    }
}

/*
 * @routine C2:4E54 BattleEntryNew
 * WHAT IT DOES: Finds a free place for a waiting act, and makes it a line of its own. When all are taken the first is
 * used, whosever it is.
 */
u8 BattleEntryNew(void)
{
    u8 place = WAITING_ACTS - 1;

    while (place > 0 && waiting_acts[place].next != NO_ACT) {
        place--;
    }
    waiting_acts[place].next = place;
    return place;
}

static void line_add(BattlerLine *line, u8 battler)
{
    line->battlers[line->end++] = battler;
}

/*
 * @routine C2:4E66 BattleQueueGetReady
 * WHAT IT DOES: Puts a battler into the line of those who make ready: the wait before the act.
 */
void BattleQueueGetReady(u8 battler)
{
    line_add(&ready_line, battler);
    fighter_marks[battler] &= (u16)~MARK_WAITS_FOR_TURN;
}

/*
 * @routine C2:4E77 BattleQueueTurn
 * WHAT IT DOES: Puts a battler into the line of those whose turn has come.
 */
void BattleQueueTurn(u8 battler)
{
    line_add(&turn_line, battler);
}

/*
 * @routine C2:4E84 BattleQueueAnswer
 * WHAT IT DOES: Puts a battler into the line of those who answer an act.
 */
static void BattleQueueAnswer(u8 battler)
{
    line_add(&counter_line, battler);
}

/*
 * @routine C2:4F08 BattleActCost
 * WHAT IT DOES: What the act about to go into a line costs in magic points. A member pays what his own list says, where
 * his relics count, and nothing for what is not in it; a monster what the attack itself costs.
 * HOW: An act that is to be free uses that up, whatever it is.
 */
static u8 BattleActCost(u8 battler)
{
    u8 command = action_to_queue.command;
    u16 attack_number = action_to_queue.what;

    if (battle_marks.next_act_free) {
        battle_marks.next_act_free = false;
        return 0;
    }
    if (command != COMMAND_SUMMON && command != COMMAND_LORE && command != COMMAND_MAGIC
        && command != COMMAND_X_MAGIC) {
        return 0;
    }
    if (battler >= MEMBERS) {
        return attack_records[attack_number].mp_cost;
    }
    if (spell_place[attack_number] == NOTHING) {
        return 0;
    }
    return member_spell_lists[battler][spell_place[attack_number]].cost;
}

/*
 * @routine C2:4EDF BattleEntryAppend
 * WHAT IT DOES: Puts a new act at the end of a line of waiting acts, or begins the line with it.
 */
static void BattleEntryAppend(u8 *line, u8 battler, u8 place)
{
    WaitingAct *waiting = &waiting_acts[place];

    if (*line == NO_ACT) {
        *line = place;
    } else {
        u8 last = *line;

        while (waiting_acts[last].next != last && waiting_acts[last].next != NO_ACT) {
            last = waiting_acts[last].next;
        }
        waiting_acts[last].next = place;
    }
    waiting->mp_cost = BattleActCost(battler);
    waiting->act = action_to_queue;
    waiting->targets = act_targets;
    waiting->operands[0] = act_operands[0];
    waiting->operands[1] = act_operands[1];
}

/*
 * @routine C2:4E91 BattleActNow
 * WHAT IT DOES: Has the battle itself do something before anybody's next turn: a scene, a message, a change of who is
 * there.
 */
void BattleActNow(u8 command, u16 what)
{
    action_to_queue = (CommandChoice){ command, what };
    BattleEntryAppend(&forced_action, NOBODY, BattleEntryNew());
}

/*
 * @routine C2:4EAD BattleActByOccasion
 * WHAT IT DOES: Puts an act that a script asks for where it belongs: among the battler's answers while his script is
 * answering, else among his turns.
 */
void BattleActByOccasion(u8 battler)
{
    if (battle_marks.out_of_turn) {
        BattleActAnswer(battler);
    } else {
        BattleActTurn(battler);
    }
}

/*
 * @routine C2:4EB2 BattleActAnswer
 * WHAT IT DOES: Puts an act at the end of a battler's answers. With the first of them he gets in line to answer.
 */
void BattleActAnswer(u8 battler)
{
    u8 place = BattleEntryNew();

    if (counter_queue[battler] == NO_ACT) {
        BattleQueueAnswer(battler);
    }
    BattleEntryAppend(&counter_queue[battler], battler, place);
}

/*
 * @routine C2:4ECB BattleActTurn
 * WHAT IT DOES: Puts an act at the end of a battler's turns.
 */
void BattleActTurn(u8 battler)
{
    BattleEntryAppend(&turn_queue[battler], battler, BattleEntryNew());
}
