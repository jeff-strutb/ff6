/* What else happens to a battler when a status comes to it or leaves it. */
#include "ff6.h"

/*
 * BattleSettleStates calls one of these for each bit that is new or gone. states_to_set_1 and states_to_set_2 are the
 * statuses coming, states_to_clear_1 and states_to_clear_2 those going, states_held_1 and states_held_2 those there already.
 */
enum {
    FIRST_MONSTER = 8,
    ACT_CANCELLED = 0x4000      /* in fighter_marks */
};

/*
 * @routine C2:45CB BattleStatusVanishSet
 * WHAT IT DOES: A battler vanishes: a monster is noted as one that is not drawn.
 * HOW: The battler's bit among the monsters goes on in monsters_not_drawn; a character has none there.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusVanishSet(u8 slot)
{
    u8 monster = rd8(battler_bit + 1 + slot);

    set16(monsters_not_drawn, monster);
}

/*
 * @routine C2:45D5 BattleStatusVanishCleared
 * WHAT IT DOES: A battler is seen again: a monster is taken off the list of those not drawn.
 * HOW: The battler's bit among the monsters goes off in monsters_not_drawn.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusVanishCleared(u8 slot)
{
    u8 monster = rd8(battler_bit + 1 + slot);

    clear16(monsters_not_drawn, monster);
}

/*
 * @routine C2:45DF BattleStatusImpChanged
 * WHAT IT DOES: A battler becomes an imp or stops being one.
 * HOW: Bits $88 of the battler's list of things to put right, and for a character the
 * equipment is worked out anew.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusImpChanged(u8 slot)
{
    BattlePutRightLater_a16(0x0088, slot);
    BattleStatusEquipmentAnew(slot);
}

/*
 * @routine C2:45E5 BattleStatusEquipmentAnew
 * WHAT IT DOES: Asks for a character's figures to be worked out from the equipment again.
 * Also what the end of rage does.
 * HOW: Counts up the character's byte at hands_changed, as 16 bits: from $FF it would carry into
 * the next character's. Monsters are left alone.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusEquipmentAnew(u8 slot)
{
    if (slot < FIRST_MONSTER) {
        inc16(hands_changed + slot / 2);
    }
}

/*
 * @routine C2:45F2 BattleStatusFallenCleared
 * WHAT IT DOES: Petrify or wound leaves a battler: it stands again.
 * HOW: A monster goes back among those standing, whatever the battler was about to do is
 * called off, and bit $40 joins its list of things to put right.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusFallenCleared(u8 slot)
{
    BattleMonsterStandsAgain(slot);
    BattleBattlerFlagsSet(ACT_CANCELLED, slot);
    BattlePutRightLater_a16(0x0040, slot);
}

/*
 * @routine C2:4600 BattleStatusWoundSet
 * WHAT IT DOES: A battler is wounded: the statuses a wound takes away go.
 * HOW: Petrify and condemned ($0140) go first, wound itself is kept from going, and the rest
 * is as for petrify.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusWoundSet(u8 slot)
{
    BattleMeetOpposites(0x0140);
    clear16(states_to_clear_1, 0x0080);
    BattleStatusPetrifySet(slot);
}

/*
 * @routine C2:460B BattleStatusPetrifySet
 * WHAT IT DOES: A battler is petrified, or wounded: it is noted as fallen and loses the
 * statuses that do not outlast that.
 * HOW: Notes it in fell_just_now, takes away $FE15 of the first two bytes of statuses and $9BFF of
 * the other two, those that are there or coming, clears bit $4000 at battler_act_marks and goes on as
 * for sleep.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusPetrifySet(u8 slot)
{
    u16 going;

    BattleNoteFallen(slot);
    BattleMeetOpposites(0xFE15);
    going = rd16(states_held_2);
    going |= rd16(states_to_set_2);
    set16(states_to_clear_2, going & 0x9BFF);
    clear16(battler_act_marks + slot, 0x4000);
    BattleStatusOutOfAction(slot);
}

/*
 * @routine C2:4626 BattleStatusOutOfAction
 * WHAT IT DOES: What sleep, petrify and wound have in common.
 * HOW: Clears bit $80 of the battler's flags at fighter_marks and sets bit $40 of its list of
 * things to put right.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusOutOfAction(u8 slot)
{
    clear16(fighter_marks + slot, 0x0080);
    BattlePutRightLater_a16(0x0040, slot);
}

/*
 * @routine C2:4634 BattleStatusSleepSet
 * WHAT IT DOES: A battler falls asleep.
 * HOW: Winds up the sleep counter to 18.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusSleepSet(u8 slot)
{
    wr8(sleep_timer + slot, 0x12);
    BattleStatusOutOfAction(slot);
}

/*
 * @routine C2:463F BattleStatusCondemnedSet
 * WHAT IT DOES: A battler is condemned.
 * HOW: Bit $20 of its list of things to put right, which starts the count.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusCondemnedSet(u8 slot)
{
    BattlePutRightLater_a16(0x0020, slot);
}

/*
 * @routine C2:4644 BattleStatusCondemnedCleared
 * WHAT IT DOES: A battler is no longer condemned.
 * HOW: Bit $10 of its list of things to put right, which ends the count.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusCondemnedCleared(u8 slot)
{
    BattlePutRightLater_a16(0x0010, slot);
}

/*
 * @routine C2:4649 BattleStatusMuteChanged
 * WHAT IT DOES: A battler loses its voice or finds it again.
 * HOW: Bit $08 of its list of things to put right.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusMuteChanged(u8 slot)
{
    BattlePutRightLater_a16(0x0008, slot);
}

/*
 * @routine C2:464C BattlePutRightLater
 * WHAT IT DOES: Adds to the list of things to put right for a battler once the act is over.
 * HOW: Sets the bits at battler_requests. With a 16-bit A the byte after it, which belongs to the same
 * battler, is written too, with the high byte's bits.
 * WAITS: no.
 * Entry: the bits; the battler's slot. Exit: nothing.
 */
void BattlePutRightLater(u8 bits, u8 slot)
{
    set8(battler_requests + slot, bits);
}

void BattlePutRightLater_a16(u16 bits, u8 slot)
{
    set16(battler_requests + slot, bits);
}

/*
 * @routine C2:4653 BattleStatusSleepCleared
 * WHAT IT DOES: A battler wakes: whatever it was about to do is called off.
 * HOW: Bit $4000 of its flags.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusSleepCleared(u8 slot)
{
    BattleBattlerFlagsSet(ACT_CANCELLED, slot);
}

/*
 * @routine C2:4656 BattleBattlerFlagsSet
 * WHAT IT DOES: Sets bits among a battler's flags.
 * HOW: Both bytes at fighter_marks.
 * WAITS: no.
 * Entry: the bits; the battler's slot. Exit: nothing.
 */
void BattleBattlerFlagsSet(u16 bits, u8 slot)
{
    set16(fighter_marks + slot, bits);
}

/*
 * @routine C2:465D BattleStatusSeizureSet
 * WHAT IT DOES: Seizure ends regen.
 * HOW: Regen joins the statuses that go.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStatusSeizureSet(void)
{
    set16(states_to_clear_2, 0x0002);
}

/*
 * @routine C2:4663 BattleStatusRegenSet
 * WHAT IT DOES: Regen ends seizure.
 * HOW: Seizure joins the statuses that go.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStatusRegenSet(void)
{
    set16(states_to_clear_1, 0x4000);
}

/*
 * @routine C2:4669 BattleStatusSlowSet
 * WHAT IT DOES: Slow ends haste.
 * HOW: Haste is the status to go; the rest is shared.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusSlowSet(u8 slot)
{
    BattleStatusSpeedReplaced(0x0008, slot);
}

/*
 * @routine C2:466E BattleStatusHasteSet
 * WHAT IT DOES: Haste ends slow.
 * HOW: Slow is the status to go; the rest is shared.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusHasteSet(u8 slot)
{
    BattleStatusSpeedReplaced(0x0004, slot);
}

/*
 * @routine C2:4671 BattleStatusSpeedReplaced
 * WHAT IT DOES: The one of slow and haste that was there goes, and the speed is set anew.
 * HOW: Joins it to the statuses that go.
 * WAITS: no.
 * Entry: the status to go; the battler's slot. Exit: nothing.
 */
void BattleStatusSpeedReplaced(u16 going, u8 slot)
{
    set16(states_to_clear_2, going);
    BattleStatusSpeedChanged(slot);
}

/*
 * @routine C2:4673 BattleStatusSpeedChanged
 * WHAT IT DOES: Slow or haste came or went.
 * HOW: Bit $04 of the battler's list of things to put right.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusSpeedChanged(u8 slot)
{
    BattlePutRightLater_a16(0x0004, slot);
}

/*
 * @routine C2:4678 BattleStatusMorphChanged
 * WHAT IT DOES: A battler morphs or turns back.
 * HOW: Bit $02 of its list of things to put right.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusMorphChanged(u8 slot)
{
    BattlePutRightLater_a16(0x0002, slot);
}

/*
 * @routine C2:467D BattleStatusStopSet
 * WHAT IT DOES: A battler is stopped.
 * HOW: Winds up the stop counter to 18.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusStopSet(u8 slot)
{
    wr8(stop_timer + slot, 0x12);
}

/*
 * @routine C2:4687 BattleStatusReflectSet
 * WHAT IT DOES: A battler reflects spells.
 * HOW: Winds up the reflect counter to 26.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusReflectSet(u8 slot)
{
    wr8(reflect_timer + slot, 0x1A);
}

/*
 * @routine C2:4691 BattleStatusFrozenSet
 * WHAT IT DOES: A battler is frozen.
 * HOW: Winds up the freeze counter to 34.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleStatusFrozenSet(u8 slot)
{
    wr8(freeze_timer + slot, 0x22);
}

/*
 * @routine C2:469B BattleStatusNothingMore
 * WHAT IT DOES: Nothing: most statuses have no more to them than their bit.
 * HOW: A bare return, for the tables.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleStatusNothingMore(void)
{
}

/*
 * @routine C2:469C BattleMonsterStandsAgain
 * WHAT IT DOES: Puts a monster back among those standing.
 * HOW: Its bit goes on in enemies_left and off in monsters_fallen, the fallen. A character's is 0.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleMonsterStandsAgain(u8 slot)
{
    u8 monster = rd8(battler_bit + 1 + slot);

    set16(enemies_left, monster);
    clear16(monsters_fallen, monster);
}

/*
 * @routine C2:46A9 BattleNoteFallen
 * WHAT IT DOES: Notes a battler as one that has fallen, for the last act some have.
 * HOW: Its bit goes on in fell_just_now.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleNoteFallen(u8 slot)
{
    u16 battler = rd16(battler_bit + slot);

    set16(fell_just_now, battler);
}
