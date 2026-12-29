/* command_carry.c: carrying a chosen command out from beginning to end, and what is put right around it. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_statues.h"

BattlerSet battlers_in_play;
u8 ready_to_run;
bool end_held_off;
bool aim_at_anyone_once;
bool queues_to_be_emptied;
bool turn_ends_early;
u8 special_attack[BATTLERS];
u8 special_attack_picture[BATTLERS];
u8 battler_act_marks[BATTLERS];
u16 weapon_held[BATTLERS][HANDS];
u8 weapon_power[BATTLERS][HANDS];
u8 weapon_abilities[BATTLERS][HANDS];
u16 relics_worn[BATTLERS][2];
BattleMarks battle_marks;
ActSwitches act_switches;
u8 act_shown_kind;
u16 act_shown_number;
AnnounceKind announce_kind;
u8 strength_steps_of_act;
u8 act_message;
u16 act_mp_cost;
bool leave_out_off_ground;

/* What a battle finds in the lists that the menus read, before they are made. */
static void menu_lists_clear(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        for (int place = 0; place < MENU_COMMANDS; place++) {
            member_commands[member][place] = (MemberCommand){ .command = NO_COMMAND, .barred = true };
            controlled_attacks[member][place] = (MemberCommand){ .command = NOTHING, .barred = true };
        }
        for (int entry = 0; entry < SPELL_LIST_ENTRIES; entry++) {
            member_spell_lists[member][entry] = (SpellListEntry){ .spell = NOTHING, .barred = true };
        }
        member_esper[member] = NOTHING;
        member_spells_known[member] = 0;
    }
    for (int place = 0; place < MENU_CHOICES; place++) {
        menu_commands[place].member = NOBODY;
    }
    menu_choice_next = 0;
}

/* The same for what is kept of each battler. */
static void battlers_clear(void)
{
    for (int battler = 0; battler < BATTLERS; battler++) {
        special_attack[battler] = NOTHING;
        special_attack_picture[battler] = 0;
        dance_chosen[battler] = NOTHING;
        rage_monster[battler] = NO_RAGE;
        battler_item_held[battler] = NOTHING;
        battler_loot[battler] = (Loot){ NOTHING, NOTHING };
        battler_money[battler] = 0;
        battler_act_marks[battler] = 0;
        battler_requests[battler] = 0;
        for (int hand = 0; hand < HANDS; hand++) {
            weapon_held[battler][hand] = 0;
            weapon_power[battler][hand] = 0;
            weapon_abilities[battler][hand] = 0;
            relics_worn[battler][hand] = 0;
        }
    }
}

/*
 * WHAT IT DOES: Sets the state of the commands as a battle finds it: nobody waits, nothing is chosen, nothing is known
 * or held. BattleOpen calls it first of all.
 */
void BattleCommandsClear(bool first_of_chain)
{
    menu_lists_clear();
    battlers_clear();
    ready_line.first = ready_line.end = 0;
    turn_line.first = turn_line.end = 0;
    counter_line.first = counter_line.end = 0;
    battlers_in_play = ALL_BATTLERS;
    forced_action = NOTHING;
    ready_to_run = 0;
    end_held_off = false;
    aim_at_anyone_once = false;
    queues_to_be_emptied = false;
    turn_ends_early = false;
    monsters_keep_points = false;
    battle_marks = (BattleMarks){ 0 };
    act_switches = (ActSwitches){ 0 };
    attack_waiting = NOTHING;
    act_message = NOTHING;
    act_mp_cost = 0;
    strikes_left = 0;
    strokes_left = -1;
    jump_goes_on = false;
    target_missed = false;
    targets_kept = 0;
    rage_count = 0;
    if (first_of_chain) {
        morphed_battler = NOBODY;
        morph_time_step = 0;
        last_stand_used = 0;
        mimic_jump_targets = 0;
        dance_picked = 0;
        last_rage = NO_RAGE;
    }
}

/* What each act begins with, before its command says otherwise. */
static void act_begin(void)
{
    BattleClearAction();
    BattlePointsNote();
    actor_steps_out = true;
    strength_steps_of_act = 0;
    blow_spell = NOTHING;
    monsters_seen_to_fall = 0;
    target_count = 0;
    jump_goes_on = false;
    act_switches = (ActSwitches){ 0 };
    attack_used = NOTHING;
    item_used = NOTHING;
    announce_kind = ANNOUNCE_NOT;
    blow_command = NO_COMMAND;
    damage_varies = true;
    targets_as_aimed = true;
    dog_answers_for = NOBODY;
    attack_lender = NOBODY;
    members_unhurt = ALL_MEMBERS;
    answers_allowed = true;
    leave_out_off_ground = true;
    misses_shown = true;
    empty_act_shown = true;
}

/*
 * @routine C2:1429 BattleDropGoneMonsters
 * WHAT IT DOES: Takes fallen monsters off those who are left in the battle. One who still has an answer to give stays
 * for it, unless he is hidden, of the kind that goes at once, or has been seen to fall already.
 * HOW: An answer in which nothing is to be seen does not keep him.
 */
static void BattleDropGoneMonsters(void)
{
    for (int place = 0; place < MONSTERS; place++) {
        u8 battler = (u8)(MEMBERS + place);

        if (!(monsters_fallen & 1 << place)) {
            continue;
        }
        if ((fighters[battler].states & STATE_HIDDEN) || (battler_act_marks[battler] & ACT_MARK_GOES_AT_ONCE)
            || counter_queue[battler] == NO_ACT || (monsters_seen_to_fall & 1 << place)
            || !BattleHasLastAct(battler)) {
            monsters_left &= (u8)~(1 << place);
        }
    }
}

/*
 * @routine C2:144F BattleTakeAwayBattlers
 * WHAT IT DOES: Takes off the field the battlers that this act made leave. Each is hidden and lets go of whomever he
 * was tied to.
 */
static void BattleTakeAwayBattlers(void)
{
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        BattlerSet bit = battler_bit((u8)battler);

        if (!(battlers_going & bit)) {
            continue;
        }
        battlers_going &= (BattlerSet)~bit;
        monsters_left &= (u8)~monsters_of(bit);
        fighter_marks[battler] &= (u16)~MARK_HERE;
        fighters[battler].states |= STATE_HIDDEN;
        BattleTiesEnd((u8)battler);
    }
}

/*
 * @routine C2:147A BattleBringInBattlers
 * WHAT IT DOES: Puts on the field the battlers that this act made appear. Of the states that last beyond a battle each
 * keeps only darkness, poison, the armour and being vanished; one of the kind that strikes first does so.
 */
static void BattleBringInBattlers(void)
{
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        BattlerSet bit = battler_bit((u8)battler);

        if (!(battlers_coming & bit)) {
            continue;
        }
        battlers_coming &= (BattlerSet)~bit;
        monsters_left |= monsters_of(bit);
        fighter_marks[battler] |= MARK_HERE;
        fighters[battler].states &= ~(STATE_ZOMBIE | STATE_IMP | STATE_PETRIFY | STATE_WOUND | STATE_HIDDEN);
        BattleQueueFirstStrike((u8)battler);
    }
}

/*
 * @routine C2:2095 BattleApplyNewEquipment
 * WHAT IT DOES: Takes over what the battle's item menu put into a member's hands: his gear in the saved game changes,
 * his figures are worked out again, and so is what he may do.
 */
void BattleApplyNewEquipment(void)
{
    for (int member = MEMBERS - 1; member >= 0; member--) {
        Character *character;

        if (!hands_changed[member]) {
            continue;
        }
        hands_changed[member] = false;
        character = member_character((u8)member);
        character->gear[GEAR_RIGHT_HAND] = hand_items[0][member].item;
        character->gear[GEAR_LEFT_HAND] = hand_items[1][member].item;
        character->states = (u8)fighters[member].states;
        BattleEquipmentSum(battlers[member].record);
        BattleCopyMemberFigures((u8)member);
        BattleMenuCommandsJudge((u8)member);
        BattleSetPairedGuards((u8)member);
    }
}

/* Whether a member who has run far enough can really go: not while his gauge moves, nor when he cannot move. */
static bool can_leave(u8 member)
{
    u16 marks = fighter_marks[member];

    return battlers[member].gauge >> 8 == 0 && !(marks & (MARK_STOPPED | MARK_HELD)) && (marks & MARK_HERE)
        && !(fighters[member].states & (STATE_ZOMBIE | STATE_HIDDEN));
}

/*
 * @routine C2:20DE BattleRunAway
 * WHAT IT DOES: Lets the members who have run for long enough leave the battle, or has it said that nobody can run
 * from this one.
 * HOW: The picture shows them all leaving in one act, whose actor is the first of them by his place.
 */
static void BattleRunAway(void)
{
    enum { MESSAGE_CANNOT_RUN = 0x09, SHOWN_RUNNING = 0x22 };
    u8 ready = ready_to_run;
    u8 actor = NOBODY;

    if (!party_running) {
        return;
    }
    if (battle_marks.no_running) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_MESSAGE, .what = MESSAGE_CANNOT_RUN });
        return;
    }
    if (ready == 0) {
        return;
    }
    ready_to_run = 0;
    act_targets = 0;
    BattleActRecordClear();
    for (int member = MEMBERS - 1; member >= 0; member--) {
        BattlerSet bit = battler_bit((u8)member);

        if (!(ready & bit) || !can_leave((u8)member)) {
            continue;
        }
        act_targets |= bit;
        members_gone |= members_of(bit);
        battlers_going |= bit;
        fighter_marks[member] |= MARK_ACT_CANCELLED;
        battler_requests[member] |= REQUEST_QUEUE_EMPTIED;
        BattleTiesEnd((u8)member);
        actor = (u8)member;
    }
    if (actor == NOBODY) {
        return;
    }
    BattleActRecordFill(actor);
    BattleActRecordAdd();
    BattleOrderAdd((DisplayOrder){ .kind = SHOW_ACT, .what = SHOWN_RUNNING });
}

/*
 * WHAT IT DOES: Starts a command. Mimic does nothing of its own: by now it has become what it repeats.
 */
void BattleCommandTable(u8 command, u8 battler)
{
    if (BattleEmperorsAct(command, battler)) {
        return;
    }
    switch (command) {
    case COMMAND_FIGHT: BattleCommandFight(battler); break;
    case COMMAND_ITEM: BattleCommandItem(battler); break;
    case COMMAND_MAGIC: BattleCommandMagic(battler); break;
    case COMMAND_MORPH: BattleCommandMorph(battler); break;
    case COMMAND_REVERT: BattleCommandRevert(battler); break;
    case COMMAND_STEAL: BattleCommandSteal(battler); break;
    case COMMAND_CAPTURE: BattleCommandCapture(battler); break;
    case COMMAND_SWORDTECH: BattleCommandSwordTech(battler); break;
    case COMMAND_THROW: BattleCommandThrow(battler); break;
    case COMMAND_TOOLS: BattleCommandTools(battler); break;
    case COMMAND_BLITZ: BattleCommandBlitz(battler); break;
    case COMMAND_RUNIC: BattleCommandRunic(battler); break;
    case COMMAND_LORE: BattleCommandSpell(battler); break;
    case COMMAND_SKETCH: BattleCommandSketch(battler); break;
    case COMMAND_CONTROL: BattleCommandControl(battler); break;
    case COMMAND_SLOT: BattleCommandSlot(battler); break;
    case COMMAND_RAGE: BattleCommandRage(battler); break;
    case COMMAND_LEAP: BattleCommandLeap(battler); break;
    case COMMAND_DANCE: BattleCommandDance(battler); break;
    case COMMAND_ROW: BattleCommandRow(battler); break;
    case COMMAND_DEFEND: BattleCommandDefend(battler); break;
    case COMMAND_JUMP: BattleCommandJump(battler); break;
    case COMMAND_X_MAGIC: BattleCommandMagic(battler); break;
    case COMMAND_COIN_TOSS: BattleCommandCoinToss(battler); break;
    case COMMAND_SUMMON: BattleCommandSummon(battler); break;
    case COMMAND_HEALTH: BattleCommandHealth(battler); break;
    case COMMAND_SHOCK: BattleCommandShock(battler); break;
    case COMMAND_POSSESS: BattleCommandPossess(battler); break;
    case COMMAND_MAGITEK: BattleCommandSpell(battler); break;
    case COMMAND_LORE_WITH_REQUEST: BattleCommandLoreWithRequest(battler); break;
    case COMMAND_NEW_FORMATION: BattleCommandNewFormation(battler); break;
    case COMMAND_SHOW_MESSAGE: BattleCommandShowMessage(battler); break;
    case COMMAND_SLOW_DAMAGE: BattleCommandSlowDamage(battler); break;
    case COMMAND_SCENE: BattleCommandScene(battler); break;
    case COMMAND_MONSTERS_COME_GO: BattleCommandMonstersComeGo(battler); break;
    case COMMAND_SHOW_DIALOGUE: BattleCommandShowTwo(battler); break;
    case COMMAND_AIMED_SPELL: BattleCommandAimedSpell(battler); break;
    case COMMAND_STATUS_RUNS_OUT: BattleCommandStatusRunsOut(battler); break;
    case COMMAND_RUN_AWAY: BattleRunAway(); break;
    case COMMAND_SHOW_ACT_ORDER: BattleActOrderShow(battler); break;
    case COMMAND_SHOW_BATTLER: BattleCommandShowBattler(battler); break;
    case COMMAND_DRAIN_HELD: BattleCommandDrainHeld(battler); break;
    case COMMAND_VARIABLE: BattleVariableChange(battler); break;
    case COMMAND_VARIABLE_BIT: BattleVariableBitChange(battler); break;
    case COMMAND_VARIOUS: BattleActVarious(battler); break;
    default: BattleCommandIdle(battler); break;
    }
}

/*
 * @routine C2:13D3 BattleCarryOutCommand
 * WHAT IT DOES: Carries out one battler's command from beginning to end: the command itself, what it did shown, and
 * everything that follows from it.
 */
Flow BattleCarryOutCommand(u8 battler)
{
    enum { START, SCANNING, CARRIED_OUT, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        act_begin();
        if (act_shown_kind != COMMAND_SCAN) {
            BattleCommandTable(act_shown_kind, battler);
        }
        step->at = SCANNING;
        // fall through
    case SCANNING:
        if (act_shown_kind == COMMAND_SCAN && BattleCommandScan() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CARRIED_OUT;
        // fall through
    case CARRIED_OUT:
        attack_lender = NOBODY;
        BattleAfflictionsSettle();
        BattlePointsNote();
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_END });
        BattleAnswersAsk();
        BattleDropGoneMonsters();
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleGfxRunDisplayScript() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    BattleCountStanding();
    BattleBringInBattlers();
    BattleSettleAll();
    BattleTakeAwayBattlers();
    BattleItemsHandBack();
    return flow_done();
}

/*
 * @routine C2:2163 BattleTakeForcedCommand
 * WHAT IT DOES: Takes the next of the acts that go before anybody's turn, out of their line, and carries it out.
 */
Flow BattleTakeForcedCommand(void)
{
    enum { START, CARRYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START: {
        u8 place = forced_action;
        u8 next = waiting_acts[place].next;

        BattleActionLoad(NOBODY, place, false);
        forced_action = next == place ? NOTHING : next;
        waiting_acts[place].next = NO_ACT;
        battle_marks.out_of_turn = true;
        step->at = CARRYING;
    }
        // fall through
    case CARRYING:
        if (BattleCarryOutCommand(NOBODY) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* One who has chosen to jump is gone from the field at once, and Mimic will know of it. False when he is up there
   already. */
static bool jumper_leaves(u8 battler, BattlerSet targets)
{
    if (battler_turn_marks[battler].jumping) {
        return false;
    }
    if (battler < MEMBERS) {
        mimic.has_jump = true;
        mimic_jump_targets = targets;
    }
    battlers_off_ground |= battler_bit(battler);
    fighters[battler].states |= STATE_HIDDEN;
    BattlePanelVitals();
    return true;
}

/* Begins the wait of the first act in his line. False when there is nothing to be shown of it. */
static bool wait_begin(u8 battler, u8 *command)
{
    const WaitingAct *waiting;

    fighter_marks[battler] |= MARK_PASSED_OVER;
    if (fighter_marks[battler] & (MARK_STOPPED | MARK_HELD)) {
        return false;
    }
    fighter_marks[battler] = (u16)((fighter_marks[battler] & ~MARK_PASSED_OVER) | MARK_WAITS_FOR_TURN);
    BattleGaugeFullChooseAction(battler);
    if (turn_queue[battler] == NO_ACT) {
        return false;
    }
    waiting = &waiting_acts[turn_queue[battler]];
    *command = waiting->act.command;
    if (*command >= COMMANDS_OF_PLAYERS) {
        return false;
    }
    if (*command == COMMAND_JUMP) {
        if (!jumper_leaves(battler, waiting->targets)) {
            return false;
        }
    } else if (battler >= MEMBERS) {
        return false;
    }
    BattleClearAction();
    BattleActRecordClear();
    act_targets = waiting->targets;
    BattleActRecordFill(battler);
    BattleActRecordAdd();
    return true;
}

/*
 * @routine C2:2188 BattleStartWait
 * WHAT IT DOES: A battler from the line of those who have chosen begins the wait before his act; one who acts by
 * himself chooses now. A member is shown making ready, and whoever jumps, leaving the ground.
 */
Flow BattleStartWait(u8 battler)
{
    enum { START, SHOWING };
    struct { u8 command; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (!wait_begin(battler, &k->command)) {
            return flow_done();
        }
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleShowOneOrder((DisplayOrder){ .kind = SHOW_COMMAND_BEGINS, .what = k->command }) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
