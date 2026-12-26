/* status_changes.c: what else happens to a battler when a state comes to him or leaves him. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

/* How long states last that wear off, in turns of his clock. */
enum { STOP_LASTS = 18, SLEEP_LASTS = 18, REFLECT_LASTS = 26, FREEZE_LASTS = 34 };

u8 monsters_not_drawn;
u8 monsters_fallen;

/*
 * @routine C2:464C BattlePutRightLater
 * WHAT IT DOES: Adds to the list of things to put right for a battler once the act is over.
 */
void BattlePutRightLater(u8 requests, u8 battler)
{
    battler_requests[battler] |= requests;
}

/*
 * @routine C2:469C BattleMonsterStandsAgain
 * WHAT IT DOES: Puts a monster back among those standing. Nothing for a member.
 */
void BattleMonsterStandsAgain(u8 battler)
{
    u8 monster = monsters_of(battler_bit(battler));

    monsters_left |= monster;
    monsters_fallen &= (u8)~monster;
    answer_script[battler].drawn = NOT_DRAWN;
}

/*
 * @routine C2:46A9 BattleNoteFallen
 * WHAT IT DOES: Notes a battler as one that has fallen, for the last act some have.
 */
void BattleNoteFallen(u8 battler)
{
    fell_just_now |= battler_bit(battler);
}

/*
 * @routine C2:45CB BattleStatusVanishSet
 * WHAT IT DOES: A battler vanishes: a monster is noted as one that is not drawn.
 */
void BattleStatusVanishSet(u8 battler)
{
    monsters_not_drawn |= monsters_of(battler_bit(battler));
}

/*
 * @routine C2:45D5 BattleStatusVanishCleared
 * WHAT IT DOES: A battler is seen again.
 */
void BattleStatusVanishCleared(u8 battler)
{
    monsters_not_drawn &= (u8)~monsters_of(battler_bit(battler));
}

/*
 * @routine C2:45E5 BattleStatusEquipmentAnew
 * WHAT IT DOES: Asks for a member's figures to be worked out from what he wears again. The end of a rage does it too.
 */
void BattleStatusEquipmentAnew(u8 battler)
{
    if (battler < MEMBERS) {
        hands_changed[battler] = true;
    }
}

/*
 * @routine C2:45DF BattleStatusImpChanged
 * WHAT IT DOES: A battler becomes an imp or stops being one: his commands and spells are to be judged anew, and what he
 * wears is worth something else.
 */
void BattleStatusImpChanged(u8 battler)
{
    BattlePutRightLater(REQUEST_SPELL_LIST | REQUEST_COMMANDS, battler);
    BattleStatusEquipmentAnew(battler);
}

/*
 * @routine C2:45F2 BattleStatusFallenCleared
 * WHAT IT DOES: Petrify or wound leaves a battler: he stands again, and what he was about to do is called off.
 */
void BattleStatusFallenCleared(u8 battler)
{
    BattleMonsterStandsAgain(battler);
    fighter_marks[battler] |= MARK_ACT_CANCELLED;
    BattlePutRightLater(REQUEST_QUEUE_EMPTIED, battler);
}

/*
 * @routine C2:4626 BattleStatusOutOfAction
 * WHAT IT DOES: What sleep, petrify and wound have in common: his gauge is not full any more, and his acts are dropped.
 */
static void BattleStatusOutOfAction(u8 battler)
{
    fighter_marks[battler] &= (u16)~MARK_GAUGE_FULL;
    BattlePutRightLater(REQUEST_QUEUE_EMPTIED, battler);
}

/*
 * @routine C2:460B BattleStatusPetrifySet
 * WHAT IT DOES: A battler is petrified, or wounded: he is noted as fallen and loses all states that do not outlast
 * that.
 */
void BattleStatusPetrifySet(u8 battler, StateChanges *changes)
{
    const States outlast = STATE_ZOMBIE | STATE_MAGITEK | STATE_IMP | STATE_PETRIFY | STATE_WOUND | STATE_CONDEMNED
        | STATE_LIFE_3 | STATE_HIDDEN | STATE_DOG_BLOCK;

    BattleNoteFallen(battler);
    BattleMeetOpposites(changes, ~outlast);
    fighters[battler].always_loses_hp = false;
    BattleStatusOutOfAction(battler);
}

/*
 * @routine C2:4600 BattleStatusWoundSet
 * WHAT IT DOES: A battler is wounded: besides what petrify does, petrify itself and the doom go. A wound that was to go
 * in the same act stays.
 */
void BattleStatusWoundSet(u8 battler, StateChanges *changes)
{
    BattleMeetOpposites(changes, STATE_PETRIFY | STATE_CONDEMNED);
    changes->clear &= ~STATE_WOUND;
    BattleStatusPetrifySet(battler, changes);
}

/*
 * @routine C2:4634 BattleStatusSleepSet
 * WHAT IT DOES: A battler falls asleep.
 */
void BattleStatusSleepSet(u8 battler)
{
    fighters[battler].timers.sleep = SLEEP_LASTS;
    BattleStatusOutOfAction(battler);
}

/*
 * @routine C2:4653 BattleStatusSleepCleared
 * WHAT IT DOES: A battler wakes: whatever he was about to do is called off.
 */
void BattleStatusSleepCleared(u8 battler)
{
    fighter_marks[battler] |= MARK_ACT_CANCELLED;
}

/*
 * @routine C2:463F BattleStatusCondemnedSet
 * WHAT IT DOES: A battler is condemned: his count is to begin.
 */
void BattleStatusCondemnedSet(u8 battler)
{
    BattlePutRightLater(REQUEST_CONDEMNED_BEGINS, battler);
}

/*
 * @routine C2:4644 BattleStatusCondemnedCleared
 * WHAT IT DOES: A battler is no longer condemned: his count is to end.
 */
void BattleStatusCondemnedCleared(u8 battler)
{
    BattlePutRightLater(REQUEST_CONDEMNED_ENDS, battler);
}

/*
 * @routine C2:4649 BattleStatusMuteChanged
 * WHAT IT DOES: A battler loses his voice or finds it again: his commands are to be judged anew.
 */
void BattleStatusMuteChanged(u8 battler)
{
    BattlePutRightLater(REQUEST_COMMANDS, battler);
}

/*
 * @routine C2:465D BattleStatusSeizureSet
 * WHAT IT DOES: Seizure ends regen.
 */
void BattleStatusSeizureSet(StateChanges *changes)
{
    changes->clear |= STATE_REGEN;
}

/*
 * @routine C2:4663 BattleStatusRegenSet
 * WHAT IT DOES: Regen ends seizure.
 */
void BattleStatusRegenSet(StateChanges *changes)
{
    changes->clear |= STATE_SEIZURE;
}

/*
 * @routine C2:4673 BattleStatusSpeedChanged
 * WHAT IT DOES: Slow or haste came or went: his gauge is to run at another speed.
 */
void BattleStatusSpeedChanged(u8 battler)
{
    BattlePutRightLater(REQUEST_GAUGE_SPEED, battler);
}

/*
 * @routine C2:4669 BattleStatusSlowSet
 * WHAT IT DOES: Slow ends haste.
 */
void BattleStatusSlowSet(u8 battler, StateChanges *changes)
{
    changes->clear |= STATE_HASTE;
    BattleStatusSpeedChanged(battler);
}

/*
 * @routine C2:466E BattleStatusHasteSet
 * WHAT IT DOES: Haste ends slow.
 */
void BattleStatusHasteSet(u8 battler, StateChanges *changes)
{
    changes->clear |= STATE_SLOW;
    BattleStatusSpeedChanged(battler);
}

/*
 * @routine C2:4678 BattleStatusMorphChanged
 * WHAT IT DOES: A battler morphs or turns back.
 */
void BattleStatusMorphChanged(u8 battler)
{
    BattlePutRightLater(REQUEST_MORPH, battler);
}

/*
 * @routine C2:467D BattleStatusStopSet
 * WHAT IT DOES: A battler is stopped.
 */
void BattleStatusStopSet(u8 battler)
{
    fighters[battler].timers.stop = STOP_LASTS;
}

/*
 * @routine C2:4687 BattleStatusReflectSet
 * WHAT IT DOES: A battler reflects spells.
 */
void BattleStatusReflectSet(u8 battler)
{
    fighters[battler].timers.reflect = REFLECT_LASTS;
}

/*
 * @routine C2:4691 BattleStatusFrozenSet
 * WHAT IT DOES: A battler is frozen.
 */
void BattleStatusFrozenSet(u8 battler)
{
    fighters[battler].timers.freeze = FREEZE_LASTS;
}
