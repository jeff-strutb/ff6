/*
 * states_in_force.c: puts states in force. Attacks only mark what they would
 * set and clear; after the attack it is all settled for every battler at once.
 */
#include "battle/battle_rules.h"

Fighter fighters[BATTLERS];
BattlerSet battlers_turned_round;

/* The battle's own start, BattleOpen (battle_start.c), has every part set its state anew. */
void BattleRulesClear(bool first_of_chain)
{
    for (int battler = 0; battler < BATTLERS; battler++) {
        Fighter *fighter = &fighters[battler];
        States states = first_of_chain ? 0 : fighter->states;
        FighterTimers timers = {
            .reflect = first_of_chain ? 0 : fighter->timers.reflect,
            .freeze = first_of_chain ? 0 : fighter->timers.freeze
        };

        *fighter = (Fighter){
            .hands = { { .spell = NOTHING }, { .spell = NOTHING } },
            .states = states,
            .open_states = ~(States)0,
            .timers = timers,
            .ties = {
                .controls = NOBODY, .controlled_by = NOBODY, .seized = NOBODY, .seized_by = NOBODY,
                .protected_by = NOBODY, .protects = NOBODY, .charmed = NOBODY, .charmed_by = NOBODY
            },
            .suffered = {
                .attack = NOTHING, .attack_by = NOBODY, .item = NOTHING, .item_by = NOBODY, .element_by = NOBODY,
                .hurt_by = NOBODY
            }
        };
    }
    attack = (Attack){ 0 };
    act_aim = 0;
    act_aim_rules = 0;
    act_shown_detail = 0;
    blow_spell = NOTHING;
    item_used = NOTHING;
    elements_switched_off = 0;
    valorous = 0;
    targets_spare = 0;
    targets_missed = 0;
    struck_in_back = 0;
    members_in_reach = ALL_MEMBERS;
    members_unhurt = ALL_MEMBERS;
    damage_varies = true;
    answers_allowed = true;
    empty_act_shown = true;

    golem_hit_points = 0;
    golem_shields = NOBODY;
    dog_shields = NOBODY;

    roulette_target = NOBODY;
    monsters_not_drawn = 0;
    battlers_going = 0;
    battlers_turned_round = 0;
    enemies_on_left = monsters_of(ALL_MONSTERS);
    enemies_on_right = monsters_of(ALL_MONSTERS);
    members_facing_bits = ALL_MEMBERS;
    enemies_facing_bits = monsters_of(ALL_MONSTERS);

    battle_end_way = END_NOT;
    clock_tick = 0;
    quick_turns = -1;
    monsters_fallen = 0;
    members_lost_for_good = 0;
    members_swallowed = 0;
    monster_gone_inside = NOBODY;
    member_entered = NOBODY;
    for (size_t n = 0; n < COUNT(lores_seen); n++) {
        lores_seen[n] = 0;
    }
    for (size_t draw = 0; draw < COUNT(targets_drawn); draw++) {
        targets_drawn[draw] = 0;
    }
}

/*
 * @routine C2:4598 BattleMeetOpposites
 * WHAT IT DOES: Marks states to be cleared, as far as the battler has them or is about to have them.
 */
void BattleMeetOpposites(StateChanges *changes, States opposites)
{
    changes->clear |= (changes->held | changes->set) & opposites;
}

/*
 * @routine C2:45C1 BattleMarkChangedMember
 * WHAT IT DOES: Marks a member as one whose way of choosing commands has changed. Nothing for a monster.
 */
static void BattleMarkChangedMember(u8 battler)
{
    members_changed |= members_of(battler_bit(battler));
}

/*
 * @routine C2:45A3 BattleZombieBegins
 * WHAT IT DOES: What goes with becoming a zombie: the wound goes away, and the battler counts as fallen.
 */
static void BattleZombieBegins(u8 battler, StateChanges *changes)
{
    BattleMeetOpposites(changes, STATE_WOUND);
    BattleNoteFallen(battler);
    BattleMarkChangedMember(battler);
}

/*
 * @routine C2:45AE BattleZombieEnds
 * WHAT IT DOES: What goes with ceasing to be a zombie: a monster is back among those standing.
 */
static void BattleZombieEnds(u8 battler)
{
    BattleMonsterStandsAgain(battler);
    BattleMarkChangedMember(battler);
}

/*
 * @routine C2:45B3 BattleMuddleBegins
 * WHAT IT DOES: What goes with becoming muddled: the battler is shown facing his own side.
 */
static void BattleMuddleBegins(u8 battler)
{
    battlers_turned_round |= battler_bit(battler);
    BattleMarkChangedMember(battler);
}

/*
 * @routine C2:45BB BattleMuddleEnds
 * WHAT IT DOES: What goes with coming to one's senses: the battler faces the other side again.
 */
static void BattleMuddleEnds(u8 battler)
{
    battlers_turned_round &= (BattlerSet)~battler_bit(battler);
    BattleMarkChangedMember(battler);
}

/* What goes with one state that comes. Those not named have no more to them than their bit. */
static void state_comes(States state, u8 battler, StateChanges *changes)
{
    switch (state) {
    case STATE_ZOMBIE:
        BattleZombieBegins(battler, changes);
        break;
    case STATE_VANISH:
        BattleStatusVanishSet(battler);
        break;
    case STATE_IMP:
        BattleStatusImpChanged(battler);
        break;
    case STATE_PETRIFY:
        BattleStatusPetrifySet(battler, changes);
        break;
    case STATE_WOUND:
        BattleStatusWoundSet(battler, changes);
        break;
    case STATE_CONDEMNED:
        BattleStatusCondemnedSet(battler);
        break;
    case STATE_MUTE:
        BattleStatusMuteChanged(battler);
        break;
    case STATE_MUDDLE:
        BattleMuddleBegins(battler);
        break;
    case STATE_SEIZURE:
        BattleStatusSeizureSet(changes);
        break;
    case STATE_SLEEP:
        BattleStatusSleepSet(battler);
        break;
    case STATE_REGEN:
        BattleStatusRegenSet(changes);
        break;
    case STATE_SLOW:
        BattleStatusSlowSet(battler, changes);
        break;
    case STATE_HASTE:
        BattleStatusHasteSet(battler, changes);
        break;
    case STATE_STOP:
        BattleStatusStopSet(battler);
        break;
    case STATE_REFLECT:
        BattleStatusReflectSet(battler);
        break;
    case STATE_FREEZE:
        BattleStatusFrozenSet(battler);
        break;
    case STATE_MORPH:
        BattleStatusMorphChanged(battler);
        break;
    default:
        break;
    }
}

/* The same for one that goes. */
static void state_goes(States state, u8 battler)
{
    switch (state) {
    case STATE_ZOMBIE:
        BattleZombieEnds(battler);
        break;
    case STATE_VANISH:
        BattleStatusVanishCleared(battler);
        break;
    case STATE_IMP:
        BattleStatusImpChanged(battler);
        break;
    case STATE_PETRIFY:
    case STATE_WOUND:
        BattleStatusFallenCleared(battler);
        break;
    case STATE_CONDEMNED:
        BattleStatusCondemnedCleared(battler);
        break;
    case STATE_MUTE:
        BattleStatusMuteChanged(battler);
        break;
    case STATE_MUDDLE:
        BattleMuddleEnds(battler);
        break;
    case STATE_SLEEP:
        BattleStatusSleepCleared(battler);
        break;
    case STATE_SLOW:
    case STATE_HASTE:
        BattleStatusSpeedChanged(battler);
        break;
    case STATE_RAGE:
        BattleStatusEquipmentAnew(battler);
        break;
    case STATE_MORPH:
        BattleStatusMorphChanged(battler);
        break;
    default:
        break;
    }
}

/*
 * @routine C2:447F BattleSumStates
 * WHAT IT DOES: Works out what a battler's states will be: those he has and those to set, less those to clear.
 */
void BattleSumStates(StateChanges *changes)
{
    changes->held = (changes->held | changes->set) & ~changes->clear;
}

/*
 * @routine C2:44FF BattleForgetMarkedStates
 * WHAT IT DOES: Wipes the states marked to be set or cleared on a battler.
 */
void BattleForgetMarkedStates(u8 battler)
{
    fighters[battler].states_to_set = 0;
    fighters[battler].states_to_clear = 0;
}

/*
 * @routine C2:450D BattleGatherStates
 * WHAT IT DOES: Gathers a battler's states and the marked changes, and adds those that follow from his hit points.
 * HOW: Only states he can have are set. Near death comes at an eighth of the most hit points or less and goes above.
 * Petrify is gone through again every time. One who rises as a zombie when he would fall has the wound changed to that,
 * and is not condemned any more. If somebody attacked him in this act, the states he will have are kept for the scripts
 * that answer attacks, before the states that push others out have had their say.
 */
static StateChanges BattleGatherStates(u8 battler)
{
    Fighter *fighter = &fighters[battler];
    bool weak = fighter->hp <= fighter->hp_most / 8;
    StateChanges changes = {
        .held = fighter->states,
        .set = fighter->states_to_set & fighter->open_states,
        .clear = fighter->states_to_clear
    };

    changes.set |= changes.held & STATE_PETRIFY;
    if (weak && !(changes.held & STATE_NEAR_DEATH)) {
        changes.set |= STATE_NEAR_DEATH;
    } else if (!weak && (changes.held & STATE_NEAR_DEATH)) {
        changes.clear |= STATE_NEAR_DEATH;
    }
    if ((changes.set & STATE_WOUND) && fighter->rises_as_zombie) {
        changes.set = (changes.set | STATE_ZOMBIE) & ~STATE_WOUND;
        changes.clear |= STATE_CONDEMNED;
    }
    if (last_hit[battler].in_this_act) {
        StateChanges right_after = changes;

        BattleSumStates(&right_after);
        fighter->states_after_attack = right_after.held;
    }
    return changes;
}

/*
 * @routine C2:4585 BattleStoreStates
 * WHAT IT DOES: Stores a battler's new states. A zombie has some of the others not beside it.
 */
static void BattleStoreStates(u8 battler, States states)
{
    if (states & STATE_ZOMBIE) {
        states &= ~(STATE_DARK | STATE_POISON | STATE_NEAR_DEATH | STATE_BERSERK | STATE_MUDDLE | STATE_SLEEP);
    }
    fighters[battler].states = states;
}

/*
 * @routine C2:4391 BattleSettleStates
 * WHAT IT DOES: Puts all marked states in force, for every battler who is there.
 * HOW: Each state that comes and then each that goes has what belongs to it done: of the first sixteen from the last to
 * the first, then of the other sixteen. A state that comes may add to those that go. States a battler cannot have
 * changed are left out.
 */
void BattleSettleStates(void)
{
    enum { STATES = 32, HALF = 16 };

    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        StateChanges changes;

        if (!(fighter_marks[battler] & MARK_HERE)) {
            continue;
        }
        changes = BattleGatherStates(battler);
        for (int n = 0; n < STATES; n++) {
            States state = (States)1 << (n ^ (HALF - 1));

            if (changes.set & state) {
                state_comes(state, battler, &changes);
            }
        }
        changes.clear &= fighters[battler].open_states;
        for (int n = 0; n < STATES; n++) {
            States state = (States)1 << (n ^ (HALF - 1));

            if (changes.clear & state) {
                state_goes(state, battler);
            }
        }
        BattleSumStates(&changes);
        BattleStoreStates(battler, changes.held);
        BattleForgetMarkedStates(battler);
    }
}

/*
 * @routine C2:44D7 BattleAttackSetsStates
 * WHAT IT DOES: The attack sets the states it has that the target has not.
 */
static void BattleAttackSetsStates(StateChanges *changes)
{
    changes->set = attack.states & ~changes->held;
}

/*
 * @routine C2:44EA BattleAttackClearsStates
 * WHAT IT DOES: The attack clears the states it has that the target has too.
 */
static void BattleAttackClearsStates(StateChanges *changes)
{
    changes->clear = attack.states & changes->held;
}

/*
 * @routine C2:4490 BattleStatesOfAttack
 * @routine C2:44F9 BattleAttackTurnsStates
 * WHAT IT DOES: Works out which states an attack sets and which it clears on a target.
 * HOW: Its flags say how it treats its states: it sets them, clears them, or turns them over, which is both: those the
 * target has are cleared, the others set. With both flags it does neither. Besides, magic makes the vanished seen again
 * and fire thaws the frozen, unless the attack sets that state itself.
 */
void BattleStatesOfAttack(StateChanges *changes)
{
    changes->set = 0;
    changes->clear = 0;
    switch (attack.flags_3 & (ATTACK_CLEARS_STATES | ATTACK_TURNS_STATES)) {
    case 0:
        BattleAttackSetsStates(changes);
        break;
    case ATTACK_CLEARS_STATES:
        BattleAttackClearsStates(changes);
        break;
    case ATTACK_TURNS_STATES:
        BattleAttackSetsStates(changes);
        BattleAttackClearsStates(changes);
        break;
    default:
        break;
    }
    if (!(attack.flags_1 & ATTACK_PHYSICAL)) {
        changes->clear |= changes->held & STATE_VANISH & ~attack.states;
    }
    if (attack.element & ELEMENT_FIRE) {
        changes->clear |= changes->held & STATE_FREEZE & ~attack.states;
    }
}

/*
 * @routine C2:4406 BattleMarkStatesOfAttack
 * WHAT IT DOES: Marks on a target the states the attack sets, clears or turns over.
 * HOW: An attack that finds the vanished does not end Vanish. One that the undead turn round, and that takes wounds or
 * zombies away, kills the undead for certain. If the attack does nothing but deal with states and the target can have
 * none of them changed, it misses.
 */
void BattleMarkStatesOfAttack(u8 target)
{
    Fighter *fighter = &fighters[target];
    StateChanges changes = { .held = fighter->states };

    BattleStatesOfAttack(&changes);
    if (act_switches.finds_the_vanished) {
        changes.clear &= ~STATE_VANISH;
    }
    if ((fighter->nature & NATURE_UNDEAD) && (attack.flags_1 & ATTACK_TURNED_BY_UNDEAD)
        && (attack.flags_3 & ATTACK_CLEARS_STATES) && (attack.states & (STATE_WOUND | STATE_ZOMBIE))) {
        changes.set |= STATE_WOUND;
    }
    BattleStatusGive(changes.set, target);
    fighter->states_to_clear |= changes.clear;

    if ((attack.flags_4 & ATTACK_NEEDS_STATES) && !((changes.set | changes.clear) & fighter->open_states)) {
        target_missed = true;
        targets_missed |= battler_bit(target);
    }
}
