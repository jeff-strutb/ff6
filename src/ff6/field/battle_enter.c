/* From the field into a battle and back. */
#include "ff6.h"

/*
 * @routine C0:C0EF FieldBattleMosaic
 * WHAT IT DOES: The sound and the picture breaking up into blocks before a battle.
 * HOW: Bit 6 of $078A leaves the sound out, bit 7 the blocks. For 32 frames the mosaic values
 * of the eight table entries at $7E:8233, four bytes apart, are set from the frame
 * counter: the block size climbs 0 to 7 twice, then 0 to 15 once, on all four backgrounds.
 * WAITS: for each frame, until the counter at $46 is 32.
 * Entry: nothing. Exit: nothing.
 */
void FieldBattleMosaic(void)
{
    enum { BATTLE_SOUND = 0xC1, ALL_BACKGROUNDS = 0x0F, ENTRIES = 8 };

    if (!(rd8(battle_enter_flags) & 0x40)) {
        FieldPlayEffect(BATTLE_SOUND);
    }
    if (rd8(battle_enter_flags) & 0x80) {
        return;
    }
    wr8(field_frame_count_2, 0);
    do {
        u8 frame, mosaic;
        u16 i;

        FieldWaitVblank();
        frame = rd8(field_frame_count_2);
        mosaic = (u8)((frame < 0x10 ? frame & 0x07 : frame & 0x0F) << 4 | ALL_BACKGROUNDS);
        for (i = 0; i < ENTRIES; i++) {
            wr8(tilemap_set_map + 4 * i, mosaic);
        }
    } while (rd8(field_frame_count_2) != 0x20);
}

/*
 * @routine C0:C13E FieldEnterBattle
 * WHAT IT DOES: Goes from the field to the battle that was chosen, and makes the field ready to
 * be drawn again after it.
 * HOW: Puts aside the direct page, the objects' state, the leader's object, facing
 * and level, calls the battle program, and takes them back. $58 tells the map
 * opening that the map is the same one. The interrupt hooks in RAM are written again, since the
 * battle has its own.
 * WAITS: for the frames of the mosaic, and as the battle does.
 * Entry: nothing. Exit: the accumulator: the bank of the
 * interrupt hooks, $C0, under the high byte of the objects' restore.
 */
u16 FieldEnterBattle(void)
{
    u16 leader, kept;

    FieldBattleMosaic();
    FieldScreenOff();
    FieldSaveDirectPage();
    (void)ObjectSaveCharacterFlags();
    leader = rd16(leader_object);
    wr16(saved_leader_object, leader);
    wr8(return_facing, rd8(object_facing + leader));
    wr8(arrival_level, rd8(party_level));
    BattleDoorFight();
    FieldScreenOff();
    FieldRestoreDirectPage();
    kept = ObjectLoadCharacterFlags();
    wr8(field_same_map, 1);
    FieldSetInterrupts();
    return W(HI(kept), 0xC0);
}
