/* battle_end.c: how a battle ends: who has won, what is kept of it, and the last battle's next stage. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"
#include "battle/kefka_figaro.h"
#include "battle/kefka_narshe.h"
#include "battle/kefkas_pupil.h"
#include "battle/kefkas_side.h"

enum { STATES_FALLEN = STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE };

/* What is still to be shown when a battle ends. */
typedef enum {
    ENDS_NOT,
    ENDS_AFTER_SCENE,                   /* a scene stands in line and is played first */
    ENDS_AT_ONCE,
    ENDS_PLAIN,                         /* the display comes to rest, and nothing is said */
    ENDS_WITH_LINE,                     /* lost */
    ENDS_WON,
    ENDS_WITH_STAGE                     /* goes on with the next stage */
} Ending;

/*
 * @routine C2:47E3 BattleLeaveParty
 * WHAT IT DOES: Takes a member out of the party for good.
 */
static void leave_party(u8 member)
{
    game.places[battlers[member].record] = (CharacterPlace){ 0 };
}

/*
 * @routine C2:48C4 BattleEndScene
 * WHAT IT DOES: Puts a scene in line, to be played before the battle can end.
 */
static Ending scene_first(u8 scene)
{
    BattleActNow(COMMAND_SCENE, scene);
    return ENDS_AFTER_SCENE;
}

/* Gau is asked once for each battle that is marked for it, and comes five times in eight. */
static bool gau_comes_back(u8 gau)
{
    enum { CHANCE = 0xA0 };             /* of 256 */

    if (gau == NOBODY || !(battle_request.flags & BATTLE_GAU_MAY_COME)) {
        return false;
    }
    battle_request.flags &= (u8)~BATTLE_GAU_MAY_COME;
    if (BattleRandomByte() >= CHANCE) {
        return false;
    }
    return (script_variables[VARIABLE_MEMBERS] & MEMBER_GAU_KNOWN) || members_able_count >= 2;
}

/*
 * @routine C2:48CE BattleEndGauReturns
 * WHAT IT DOES: Gau comes back to the party after a battle on the Veldt.
 * HOW: He comes in on the monsters' side, and the scene of his coming is played.
 */
static Ending gau_returns(u8 gau)
{
    battlers_coming |= battler_bit(gau);
    party_as_enemies |= battler_bit(gau);
    queues_to_be_emptied = true;
    return scene_first(SCENE_RETURNS);
}

/* Shadow, on his feet after a battle face to face with somebody else still standing, may walk away: 1 in 16. */
static bool shadow_wants_to_leave(u8 shadow)
{
    enum { CHANCE = 0x10 };             /* of 256 */

    if (shadow == NOBODY || BattleRandomByte() >= CHANCE) {
        return false;
    }
    return sides_stand == STAND_FACING && members_able_count >= 2 && !(fighters[shadow].states & STATES_FALLEN)
        && !(script_variables[VARIABLE_MEMBERS] & MEMBER_SHADOW_STAYS)
        && event_flag(FLAG_ROSTER_LEVEL + CHARACTER_SHADOW);
}

/*
 * @routine C2:48A6 BattleEndShadowLeaves
 * WHAT IT DOES: Shadow leaves the party after the battle, for good.
 * HOW: He gives his esper back, and the scene of his going is played. Nobody cheers after it.
 */
static Ending shadow_leaves(u8 shadow)
{
    event_flag_set(FLAG_ROSTER_LEVEL + CHARACTER_SHADOW, false);
    leave_party(shadow);
    member_character(shadow)->esper = NOTHING;
    fighter_marks[shadow] &= (u16)~MARK_HERE;
    battle_record.quiet_win = true;
    return scene_first(SCENE_LEAVES_PARTY);
}

/*
 * @routine C2:4A07 BattleLearnRages
 * @routine C2:48EB BattleEndRagesLearnt
 * WHAT IT DOES: Gau learns the rage of every monster that was in the battle, of the first 256 kinds.
 */
static Ending learn_rages(void)
{
    enum { KINDS_WITH_RAGE = 256 };

    for (int battler = MEMBERS; battler < BATTLERS; battler++) {
        if (battlers[battler].monster_number < KINDS_WITH_RAGE) {
            bit_put(game.rages, battlers[battler].monster_number, true);
        }
    }
    return ENDS_AT_ONCE;
}

/*
 * @routine C2:4897 BattleEndFled
 * WHAT IT DOES: Ends a battle the party ran away from. In the colosseum the bet is kept.
 */
static Ending fled(void)
{
    colosseum.bet = NOTHING;
    script_variables[VARIABLE_EVENTS] |= EVENT_FLED;
    return ENDS_PLAIN;
}

/*
 * @routine C2:48E0 BattleEndGauLeaps
 * @routine C2:48F0 BattleEndLostByMessage
 * WHAT IT DOES: The end that something in the battle has asked for: an act, or a monster's script.
 * HOW: Gau, who has leapt, leaves the party and learns the monsters' rages.
 */
static Ending end_asked_for(u8 *line)
{
    switch (battle_end_way) {
    case END_NOT:
        break;
    case END_FLED:
        return fled();
    case END_GAU_LEAPS:
        leave_party(member_of_character[CHARACTER_GAU]);
        event_flag_set(FLAG_ROSTER_LEVEL + CHARACTER_GAU, false);
        return learn_rages();
    case END_LOST_BY_MESSAGE:
        *line = LINE_LOST_BY_MESSAGE;
        return ENDS_WITH_LINE;
    case END_PLAIN:
        return ENDS_PLAIN;
    case END_RAGES_LEARNT:
        return learn_rages();
    case END_NEXT_STAGE:
        return ENDS_WITH_STAGE;
    }
    return ENDS_NOT;
}

/* Nobody of the party stands any more. In the colosseum nothing is said. */
static Ending nobody_stands(u8 *line)
{
    if (members_swallowed != 0 && members_swallowed == members_all) {
        script_variables[VARIABLE_EVENTS] |= EVENT_ALL_SWALLOWED;
        return ENDS_PLAIN;
    }
    if (members_gone != 0) {
        return fled();
    }
    *line = colosseum_match ? NO_LINE : LINE_LOST;
    return ENDS_WITH_LINE;
}

/*
 * @routine C2:4A76 BattleLastBattleStage
 * WHAT IT DOES: Looks whether the battle just won is a stage of the last battle that another one follows, and if so
 * makes that the next formation.
 */
static bool next_stage_follows(void)
{
    for (int n = LAST_BATTLE_STAGES - 1; n >= 0; n--) {
        if (last_battle_stages[n].battle == battle_request.formation) {
            battle_request.formation = last_battle_stages[n].next;
            stage_change_way = last_battle_stages[n].way;
            return true;
        }
    }
    return false;
}

/* The battles of Kefka's last chapter, which the party cannot lose. */
static Ending judgment_ending(void)
{
    if (BattleJudgmentGoesUp()) {
        return BattleJudgmentNextStage() ? ENDS_WITH_STAGE : ENDS_NOT;
    }
    if (foes_able_count == 0) {
        return BattleJudgmentNextStage() ? ENDS_WITH_STAGE : ENDS_PLAIN;
    }
    return members_of(battlers_able) == 0 && BattleHeroesRise() ? ENDS_AFTER_SCENE : ENDS_NOT;
}

/* Whether the battle ends now, and how; line: what is said when it is lost. */
static Ending find_ending(u8 *line)
{
    enum { FLAGS_OF_EVENTS = VARIABLE_EVENTS - SCRIPT_VARIABLES_KEPT };
    u8 gau = member_of_character[CHARACTER_GAU], shadow = member_of_character[CHARACTER_SHADOW];

    if (!last_battle && battle_end_way != END_NOT) {
        return end_asked_for(line);
    }
    if (game.battle_flags[FLAGS_OF_EVENTS] & EVENT_ENDED_QUIETLY) {
        script_variables[VARIABLE_EVENTS] |= EVENT_ENDED_QUIETLY;
        return ENDS_PLAIN;
    }
    if (end_held_off) {
        return ENDS_NOT;
    }
    if (BattleIsJudgment()) {
        return judgment_ending();
    }
    if (BattleOneAgainstKefka() || BattleOfTheArmors() || BattleAtNarshe()) {
        if (party_enemies_standing == 0) {
            return BattleWithCeles() ? ENDS_PLAIN : nobody_stands(line);
        }
        return members_of(battlers_able) == 0 ? ENDS_PLAIN : ENDS_NOT;
    }
    if (members_of(battlers_able) == 0 && BattleKefkaMayFall()) {
        return ENDS_PLAIN;
    }
    if (members_of(battlers_able) == 0 || BattleArenaLost()) {
        return nobody_stands(line);
    }
    if (foes_able_count != 0) {
        return ENDS_NOT;
    }
    if (BattleArenaGoesOn() || BattleEspersGoOn()) {
        return ENDS_AFTER_SCENE;
    }
    if (last_battle && next_stage_follows()) {
        return ENDS_WITH_STAGE;
    }
    if (gau_comes_back(gau)) {
        return gau_returns(gau);
    }
    if (shadow_wants_to_leave(shadow)) {
        return shadow_leaves(shadow);
    }
    return ENDS_WON;
}

/* What was taken out of the bag and not used, or changed in the hands, goes where it belongs. */
static void put_things_back(void)
{
    enum { ALL_MEMBERS_HAND_BACK = 0x0F };

    items_to_hand_back |= ALL_MEMBERS_HAND_BACK;
    BattleItemsHandBack();
    BattleGfxTakeItemChanges();
    BattleApplyNewEquipment();
}

/*
 * @routine C2:4903 BattleEndSettle
 * WHAT IT DOES: Brings the display to rest: no gauges, no windows, everything that still moved played out, and the
 * things taken out of the bag or changed in the hands put where they belong.
 * HOW: The time Terra has spent in her other form is paid for when the battle is over. With another stage to come she
 * stays as she is, and all of it is paid for later.
 */
Flow BattleEndSettle(bool battle_over)
{
    enum { START, RUNNING_ON };
    enum { FRAMES = 32 };
    struct { u8 frame; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (battle_over) {
            BattleMorphSupplyPay();
        }
        for (int member = MEMBERS - 1; member >= 0; member--) {
            battlers[member].morph_left = 0;
            BattleGfxRequestCloseCommandWindow((u8)member);
        }
        battle_marks.monster_strikes_first = true;      /* no window opens again */
        step->at = RUNNING_ON;
        /* fall through */
    case RUNNING_ON:
        for (; k->frame < FRAMES; k->frame++) {
            if (BattleGfxFrameStepFull() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        }
    }
    put_things_back();
    return flow_done();
}

/* A member's points and lasting states. The two ghosts leave when they have fallen. */
static void write_back_member(u8 member)
{
    enum { STATES_MORE_KEPT = 0xC0 };
    const Fighter *fighter = &fighters[member];
    u8 who = battlers[member].character;
    Character *character;

    if (who == NOBODY) {
        return;
    }
    if (((who == CHARACTER_GHOST_1 || who == CHARACTER_GHOST_2) && (fighter->states & STATES_FALLEN))
        || (members_lost_for_good >> member & 1)) {
        leave_party(member);
    }
    character = member_character(member);
    character->states = (u8)fighter->states;
    character->states_more = (u8)(fighter->states >> 24) & STATES_MORE_KEPT;
    character->hp = fighter->hp;
    if (battlers[member].mp_most != 0) {
        character->mp = fighter->mp;
    }
}

/* The bag; and the thing bet in the colosseum goes out of it. */
static void write_back_bag(void)
{
    for (int place = 0; place < BAG_PLACES; place++) {
        game.bag_items[place] = battle_items[place].item;
        game.bag_counts[place] = battle_items[place].item == NOTHING ? 0 : battle_items[place].count;
    }
    if (!colosseum_match || colosseum.bet == NOTHING) {
        return;
    }
    for (int place = 0; place < BAG_PLACES; place++) {
        if (game.bag_items[place] == colosseum.bet) {
            game.bag_counts[place]--;
            if (game.bag_counts[place] == 0) {
                game.bag_items[place] = NOTHING;
            }
            return;
        }
    }
}

/* The formation counts as met, for the Veldt, when one of its monsters is of the first 256 kinds. */
static void note_formation(void)
{
    enum { KINDS_ON_VELDT = 256, FORMATIONS_NOTED = 512 };
    bool is_new = first_battle >= FIRST_NEW_BATTLE;

    if (battle_record.not_noted || (first_battle >= FORMATIONS_NOTED && !is_new)) {
        return;
    }
    for (int battler = MEMBERS; battler < BATTLERS; battler++) {
        if (battlers[battler].monster_number >= KINDS_ON_VELDT) {
            continue;
        }
        if (is_new) {
            bit_put(game.new_formations_met, first_battle - FIRST_NEW_BATTLE, true);
        } else {
            bit_put(game.formations_met, first_battle, true);
        }
    }
}

/*
 * @routine C2:4936 BattleWriteBack
 * WHAT IT DOES: Writes what the battle has changed into the game: points, lasting states, the bag, the flags that the
 * monsters' scripts keep, and that this formation has been met.
 * HOW: Magic points are written only for one who has any. The points of a monster that is met again are kept among the
 * scripts' flags.
 */
static void write_back(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        write_back_member((u8)member);
    }
    write_back_bag();
    if (hp_kept_monster != NOBODY) {
        script_variables[VARIABLE_KEPT_HP] = (u8)fighters[hp_kept_monster].hp;
        script_variables[VARIABLE_KEPT_HP + 1] = (u8)(fighters[hp_kept_monster].hp >> 8);
    }
    for (unsigned n = 0; n < sizeof(game.battle_flags); n++) {
        game.battle_flags[n] = script_variables[SCRIPT_VARIABLES_KEPT + n];
    }
    note_formation();
}

/*
 * @routine C2:4A9E BattleWipeStatuses
 * WHAT IT DOES: Makes room for those who come in with the next stage: takes the fallen, the absent and those about to
 * fall apart out of their places, and every state off them and off the monsters.
 * HOW: Whoever goes along keeps his states, but he no longer dances, rages or controls a monster. If the one in his
 * other form stays behind, the time he used is paid for here.
 */
static void make_room(void)
{
    for (int member = 0; member < MEMBERS; member++) {
        if ((fighter_marks[member] & MARK_HERE) && !(fighters[member].states & STATES_FALLEN)
            && !battler_turn_marks[member].doomed) {
            fighters[member].states &= ~(STATE_DANCE | STATE_RAGE | STATE_CONTROLS);
            continue;
        }
        if (member == morphed_battler) {
            BattleMorphSupplyPay();
            morphed_battler = NOBODY;
        }
        battlers[member].character = NOBODY;
        battlers_off_ground &= (BattlerSet)~battler_bit((u8)member);
        summons_used &= (u8)~(1u << member);
        last_stand_used &= (u8)~(1u << member);
        fighters[member].states = 0;
    }
    for (int battler = MEMBERS; battler < BATTLERS; battler++) {
        fighters[battler].states = 0;
    }
}

/*
 * @routine C2:4A22 BattleNextStage
 * WHAT IT DOES: Leaves one stage of a battle for the next: what is left to show is shown, the game takes over what has
 * changed, and the scene is cleared. BattleSetUpAndRun then sets up the new formation.
 */
static Flow leave_stage(void)
{
    enum { SHOWING_END, SETTLING, CLEARING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case SHOWING_END:
        if (BattleTurnShowEnd() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SETTLING;
        /* fall through */
    case SETTLING:
        if (BattleEndSettle(false) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        write_back();
        make_room();
        step->at = CLEARING;
        /* fall through */
    case CLEARING:
        if (BattleGfxRequestClearScene() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* What an ending shows before the picture goes. */
static Flow show_ending(Ending ending, u8 line)
{
    switch (ending) {
    case ENDS_NOT:
    case ENDS_AFTER_SCENE:
    case ENDS_AT_ONCE:
        break;
    case ENDS_PLAIN:
        return BattleEndSettle(true);
    case ENDS_WITH_LINE:
        return BattleEndSay(line);
    case ENDS_WON:
        return BattleWon();
    case ENDS_WITH_STAGE:
        return leave_stage();
    }
    return FLOW_DONE;
}

/*
 * @routine C2:47ED BattleCheckEnd
 * @routine C2:488F BattleEndClose
 * @routine C2:48A1 BattleEndPlain
 * @routine C2:00C5 BattleCloseDisplay
 * WHAT IT DOES: Decides whether the battle is over, and how: called off by something in it, fled, lost, swallowed whole
 * or won. After a win Gau may come back and Shadow may leave. Then it ends the battle: writes the party back into the
 * game and closes the picture.
 * HOW: An end that something has asked for comes first, but not in the last battle. Then in this order: the flag that
 * the battle is to end without more ado; the battle that must not end now; nobody of the party standing, which is a
 * loss, or an escape when somebody got away; no monster standing, which is the next stage of the last battle or a win.
 */
Flow BattleCheckEnd(void)
{
    enum { LOOKING, SHOWING, CLOSING };
    struct { Ending ending; u8 line; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case LOOKING:
        k->ending = find_ending(&k->line);
        if (k->ending == ENDS_NOT || k->ending == ENDS_AFTER_SCENE) {
            battle_course = k->ending == ENDS_NOT ? BATTLE_GOES_ON : BATTLE_SHOWS_SCENE;
            return flow_done();
        }
        if (k->ending == ENDS_AT_ONCE) {
            BattleMorphSupplyPay();
            put_things_back();
        }
        step->at = SHOWING;
        /* fall through */
    case SHOWING:
        if (show_ending(k->ending, k->line) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (k->ending == ENDS_WITH_STAGE) {
            battle_course = BATTLE_NEXT_STAGE;
            return flow_done();
        }
        write_back();
        step->at = CLOSING;
        /* fall through */
    case CLOSING:
        if (BattleGfxRequestShutDown() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    battle_course = BATTLE_OVER;
    return flow_done();
}
