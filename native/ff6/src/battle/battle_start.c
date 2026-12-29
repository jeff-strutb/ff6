/* battle_start.c: the start of a battle: its state, the people in it, their gauges and the first message. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"

/* What battle.h declares: some of it only the display writes. */
Battler battlers[BATTLERS];
u8 monsters_left;
SidesStand sides_stand;
MemberPanel member_panels[MEMBERS];
u16 monster_hp_shown[MONSTERS];
EnemyLine enemy_lines[ENEMY_LINES];
MemberLook member_looks[MEMBERS];
bool gauges_on;
bool command_menu_short;
bool two_weapons_allowed[MEMBERS];
u8 swordtechs_known;
u16 rage_list[256];
u8 dance_list[8];
u32 message_values[MESSAGE_VALUES];
u16 battle_frames;
bool battle_menu_open;
bool hands_changed[MEMBERS];

BattleItem battle_items[BAG_PLACES];
BattleItem hand_items[HANDS][MEMBERS];
u8 members_all;
u8 member_of_character[CHARACTERS];
u8 summons_used;
u16 first_battle;
u8 script_variables[SCRIPT_VARIABLES];

/* A battler as every battle finds him; who he is stays through a chain of them. */
static void clear_battler(Battler *battler)
{
    *battler = (Battler){
        .character = battler->character, .record = battler->record,
        .monster_number = NO_MONSTER, .name_monster = NO_MONSTER,
        .gauge = 0xFFFF                 /* full */
    };
}

/* This part's state as a battle begins with it. */
static void clear_state(void)
{
    for (int n = 0; n < BATTLERS; n++) {
        clear_battler(&battlers[n]);
    }
    for (int member = 0; member < MEMBERS; member++) {
        member_panels[member] = (MemberPanel){ 0 };
        member_looks[member] = (MemberLook){ .character = NOBODY };
        two_weapons_allowed[member] = false;
        hands_changed[member] = false;
    }
    for (int character = 0; character < CHARACTERS; character++) {
        member_of_character[character] = NOBODY;
    }
    for (int value = 0; value < MESSAGE_VALUES; value++) {
        message_values[value] = 0;
    }
    for (int variable = 0; variable < SCRIPT_VARIABLES_KEPT; variable++) {
        script_variables[variable] = 0;
    }
    monsters_left = monsters_of(ALL_MONSTERS);
    sides_stand = STAND_FACING;
    members_all = 0;
    items_to_hand_back = 0;
    menus_to_refresh = 0;
    clock_steps = 0;
    clock_frame = 0;
}

/* The message a battle opens with, by how the two sides stand. */
static u8 opening_message(void)
{
    if (battle_record.plain_start) {
        return NO_LINE;
    }
    if (sides_stand == STAND_FROM_BEHIND) {
        return LINE_FROM_BEHIND;
    }
    if (sides_stand == STAND_PARTY_BETWEEN) {
        return LINE_PARTY_BETWEEN;
    }
    if (party_has_first_blow) {
        return LINE_FIRST_BLOW;
    }
    return sides_stand == STAND_MONSTERS_BETWEEN ? LINE_MONSTERS_BETWEEN : NO_LINE;
}

/* The settings that hold for the whole battle. */
static void take_settings(void)
{
    enum { SPEED_STEP = 24 };

    command_menu_short = game.settings.short_commands;
    clock_stops_for_menu = game.settings.wait_mode;
    monster_gauge_speed = (u8)(255 - game.settings.battle_speed * SPEED_STEP);
    gauges_on = !game.settings.gauges_off;
    battle_menu_open = false;
}

/* Whoever is still up in the air from a jump comes down as his first act. */
static void queue_jumpers(void)
{
    act_targets = 0;
    for (int member = MEMBERS - 1; member >= 0; member--) {
        if (battlers_off_ground & battler_bit((u8)member)) {
            fighter_marks[member] |= MARK_WAITS_TO_ACT | MARK_WAIT_OVER;
            battlers[member].gauge %= 256;
            BattleQueueTurn((u8)member);
            action_to_queue = (CommandChoice){ COMMAND_JUMP, 0 };
            BattleActTurn((u8)member);
        }
    }
}

/* Everything but the picture. */
static void set_up(void)
{
    enum { LAST_BATTLE = 0x1D7, LEVEL_AT_FIRST = 20 };
    u8 message;

    clear_state();
    BattleScriptClear(first_battle == NO_BATTLE);
    BattleRulesClear(first_battle == NO_BATTLE);
    BattleCommandsClear(first_battle == NO_BATTLE);
    if (BattleJudgmentBegins() || battle_request.formation == LAST_BATTLE) {
        last_battle = true;
    }
    for (unsigned n = 0; n < sizeof(game.battle_flags); n++) {
        script_variables[SCRIPT_VARIABLES_KEPT + n] = game.battle_flags[n];
    }
    battle_random_place = (u8)(game.frames * 4);

    BattleLoadFormation();
    BattleLineUpParty();
    script_variables[VARIABLE_RULES] &= 0x7F;
    script_variables[VARIABLE_EVENTS] &= (u8)~(EVENT_LOST | EVENT_FLED | EVENT_ALL_SWALLOWED);
    for (int n = BATTLERS - 1; n >= 0; n--) {
        fighters[n].clock_step = BattleRandomByte();
        battler_requests[n] = REQUEST_GAUGE_SPEED | REQUEST_COMMANDS | REQUEST_CONDEMNED_ENDS
            | REQUEST_CONDEMNED_BEGINS | REQUEST_SPELL_LIST | (n == morphed_battler ? REQUEST_MORPH : 0);
    }
    BattleLoadParty();
    take_settings();

    BattleItemListBuild();
    BattleLearnedListsSetup();
    BattleLoadFormationMonsters();
    BattleSettleStates();
    BattleAfflictionsSettle();
    BattlePanelVitals();
    attack.level = LEVEL_AT_FIRST;
    BattleSettleAll();
    BattleCountStanding();
    BattleChooseFormation();
    BattleSetAllPairedGuards();
    BattleApplyFormation();
    BattleStartGauges();

    message = opening_message();
    if (message != NO_LINE) {
        BattleActNow(COMMAND_SHOW_DIALOGUE, message);
    }
    BattleMonsterListMake();
    BattlePanelGauges();
    queue_jumpers();
}

/*
 * @routine C2:23ED BattleOpen
 * WHAT IT DOES: Sets everything up for a battle: its state, the formation, the party and the monsters, the first gauges
 * and the opening message; then has the display show it.
 * HOW: The first stage of the last battle opens as any other. For a later one the display changes the scene.
 */
Flow BattleOpen(void)
{
    enum { START, SHOWN };
    FlowStep *step = FLOW_ENTER_PLAIN();
    Flow shown;

    if (step->at == START) {
        set_up();
        step->at = SHOWN;
    }
    if (stage_change_way == NO_STAGE_CHANGE) {
        shown = BattleGfxRequestStart();
    } else {
        shown = BattleShowOneOrder((DisplayOrder){
            .kind = SHOW_NEW_FORMATION, .what = stage_change_way, .number = 0xFF,
            .detail = monsters_of(battlers_able)
        });
    }
    return shown == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/*
 * @routine C2:2544 BattleLoadParty
 * WHAT IT DOES: Works out the figures, magic and commands of everyone in the party.
 */
void BattleLoadParty(void)
{
    BattleSpellListsSetUp();
    for (int n = MEMBERS - 1; n >= 0; n--) {
        u8 member = (u8)n, who = battlers[member].character;

        if (who == NOBODY) {
            continue;
        }
        if (who < CHARACTERS) {
            member_of_character[who] = member;
        }
        members_all |= (u8)battler_bit(member);
        BattleEquipmentSum(battlers[member].record);
        BattleCopyMemberFigures(member);
        BattleLoadMemberRecord(member);
        BattleSpellListBuild(member);
        BattleMenuCommandsSetUp(member);
    }
}

/* Where a gauge starts, in points of 256; 255 is full. */
static u8 first_gauge(u8 battler, u8 head_start, u8 for_empty_places)
{
    enum { FULL = 255, LAST_IN_ORDER = 2 };
    bool for_party = battler < MEMBERS && !(party_as_enemies & battler_bit(battler));
    int points;

    if (for_party) {
        if (party_has_first_blow || sides_stand == STAND_MONSTERS_BETWEEN) {
            return FULL;
        }
        if (sides_stand != STAND_FACING) {
            return head_start + 1;
        }
    } else if (party_has_first_blow || sides_stand == STAND_MONSTERS_BETWEEN) {
        return LAST_IN_ORDER;
    }
    points = battlers[battler].speed + BattleRandomBelow(battlers[battler].speed) + head_start + for_empty_places + 1;
    return points > FULL ? FULL : (u8)points;
}

/*
 * @routine C2:2575 BattleStartGauges
 * WHAT IT DOES: Gives every battler the gauge he starts the battle with.
 * HOW: Each draws a number from 0 to 9, never the same twice; eight times that is his head start. As a rule the gauge
 * is his speed, a random part of it, the head start, 16 for every empty place and one more. The party keeps a full
 * gauge after a first blow or with the monsters in the middle, and has only the head start when it is taken from behind
 * or from both sides; its enemies hardly begin after a first blow or in the middle. In a later stage of a battle all
 * are full, but the numbers are drawn all the same.
 */
void BattleStartGauges(void)
{
    enum { POINTS_FOR_EMPTY = 16 };
    u16 numbers = ALL_BATTLERS;
    u8 for_empty_places = 0;

    for (int n = 0; n < BATTLERS; n++) {
        if (!(fighter_marks[n] & MARK_HERE)) {
            for_empty_places += POINTS_FOR_EMPTY;
        }
    }
    for (int n = BATTLERS - 1; n >= 0; n--) {
        u16 drawn = BattlePickOneBit(numbers);

        numbers &= (u16)~drawn;
        if (stage_change_way == NO_STAGE_CHANGE && battlers[n].gauge / 256 == 255) {
            u8 points = first_gauge((u8)n, (u8)(BattleHighestBit(drawn) * 8), for_empty_places);

            battlers[n].gauge = (u16)(points * 256 + 255);
        }
    }
}

/*
 * @routine C2:261E BattleClearLastingState
 * WHAT IT DOES: Clears what lasts through a chain of battles: who is in the party, whose esper has been called, the
 * time of Morph. The states and what else the other parts keep are cleared with the first battle of the chain.
 */
void BattleClearLastingState(void)
{
    for (int n = 0; n < BATTLERS; n++) {
        battlers[n].character = NOBODY;
        battlers[n].record = NOTHING;
    }
    first_battle = NO_BATTLE;
    last_battle = false;
    stage_change_way = NO_STAGE_CHANGE;
    summons_used = 0;
    battle_morph_time = 0;
}

/*
 * @routine C2:2639 BattleClearAction
 * WHAT IT DOES: Puts back what is counted anew with each act: orders for the display, strikes to come, targets.
 */
void BattleClearAction(void)
{
    display_order_count = 0;
    act_record_count = 0;
    number_set_count = 0;
    strikes_left = 0;
    targets_kept = 0;
    targets_spare = 0;
}
