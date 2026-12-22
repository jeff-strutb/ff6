/* From the field into a battle and back. */
#include "battle/battle.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/*
 * @routine C0:C0EF FieldBattleMosaic
 * WHAT IT DOES: The sound, and the picture breaking up into blocks before a battle; an event can leave out either.
 * HOW: For 32 frames the blocks grow from 1 dot to 8, twice, and then to 16.
 */
static Flow FieldBattleMosaic(void)
{
    enum { START, BREAKS_UP };
    enum { BATTLE_SOUND = 0xC1, FRAMES = 32 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        if (!(battle_enter_flags & BATTLE_WITHOUT_SOUND)) {
            FieldPlayEffect(BATTLE_SOUND);
        }
        if (battle_enter_flags & BATTLE_WITHOUT_MOSAIC) {
            return flow_done();
        }
        field_frame_count_2 = 0;
        step->at = BREAKS_UP;
        return flow_wait();
    }
    map_mosaic = (u8)((field_frame_count_2 < 16 ? field_frame_count_2 % 8 : field_frame_count_2 % 16) + 1);
    FieldScrollUpdate();
    FieldLayerLines();
    return field_frame_count_2 == FRAMES ? flow_done() : flow_wait();
}

/*
 * @routine C0:C13E FieldEnterBattle
 * WHAT IT DOES: Goes from the field to the battle that was chosen, and makes the field ready to be shown again after
 * it, with the same map.
 */
Flow FieldEnterBattle(void)
{
    enum { BREAKS_UP, FIGHTS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BREAKS_UP:
        if (FieldBattleMosaic() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        FieldScreenOff();
        ObjectSaveCharacterFlags();
        FieldNoteLeader();
        step->at = FIGHTS;
        // fall through
    case FIGHTS:
        if (BattleDoorFight() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        FieldScreenOff();
        ObjectLoadCharacterFlags();
        field_same_map = true;
    }
    return flow_done();
}
