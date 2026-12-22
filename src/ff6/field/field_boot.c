/* The head of the program: the doors other banks use, power on, and the clearing and
   saving of the memory everything else stands on. */
#include "ff6.h"

/* The first page of work RAM is put aside here while a menu, a battle or the world map runs. */
enum { DIRECT_PAGE_SIZE = 0x0100 };

/*
 * @routine C0:0000 FieldDoorLeaderPicture
 * WHAT IT DOES: Door for the world map to the routine that sends one pose of the party
 * leader's picture to video RAM.
 * HOW: A far entry that makes the near call.
 * WAITS: no.
 * Entry: the number of the pose, and where in video RAM it goes. Exit: nothing.
 */
void FieldDoorLeaderPicture(u8 pose, u16 vram)
{
    ObjectSendOnePose(pose, vram);
}

/*
 * @routine C0:0008 FieldDoorWorldEncounter
 * WHAT IT DOES: Door for the world map to the field's check for a random battle there.
 * HOW: A jump.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: what that routine answers.
 */
u8 FieldDoorWorldEncounter(void)
{
    return FieldWorldEncounter();
}

/*
 * @routine C0:000B FieldDoorStepEffects
 * WHAT IT DOES: Door for the world map to what a step does to the party: poison takes hit points,
 * a healing relic gives some.
 * HOW: A jump; what the routine leaves in the accumulator is not used.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDoorStepEffects(void)
{
    (void)FieldStepPoisonAndHeal();
}

/*
 * @routine C0:000E FieldDoorUnused
 * WHAT IT DOES: Room for two more doors, never used.
 * HOW: Seven empty instructions, which run on into the door behind them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDoorUnused(void)
{
    FieldDoorTimers();
}

/*
 * @routine C0:0015 FieldDoorTimers
 * WHAT IT DOES: Door for battle and menu to the countdown of the four event timers, which run on there.
 * HOW: A far entry that makes the near call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDoorTimers(void)
{
    FieldTimersElsewhere();
}

/*
 * @routine C0:0019 FieldPowerOn
 * WHAT IT DOES: Starts the game: the processor, memory, the sound program, the title screen and
 * save menu, then a new game's first values, and goes into the field's main loop.
 * HOW: Turns interrupts, transfers and the screen off, clears the lower work RAM, and sets the
 * two words the field code uses as constants ($0000 zero, $0002 all ones). The first map
 * and the party's place on it are the four bytes at C0:0004.
 * WAITS: as the title and save menu do.
 * Entry: nothing; this is the reset. Exit: none, it goes into the main loop.
 */
void FieldPowerOn(void)
{
    u16 left;
    u8 start;

    wr8(MEMSEL, 0x01);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    FieldClearLowRam();
    wr16(zero_word, 0x0000);
    wr16(all_ones_word, 0xFFFF);
    FieldSetInterrupts();
    SoundDoorStart();
    MenuDoorButtonsSetup();
    start = rd8(power_on_place);
    wr8(arrival_tile_x, start);
    start = rd8(power_on_place + 1);
    wr8(arrival_tile_y, start);
    wr16(map_next, rd16(power_on_map));
    wr8(power_on_unused_bytes + 1, 0);
    wr8(power_on_unused_bytes, 0);
    wr8(map_open_flags, 0x40);
    left = FieldNewGameInit();
    FieldStartMap(left);
}

/*
 * @routine C0:0299 FieldCheckRom
 * WHAT IT DOES: Adds up all the bytes of the cartridge and stops the machine if the sum is not
 * the one in the cartridge's header. Nothing calls it.
 * HOW: A 24-bit pointer at $2A goes through banks $C0 to $EF, 64 KB each; the 16-bit sum is at $1E.
 * WAITS: for ever, if the sum is wrong.
 * Entry: nothing. Exit: only when the sum is right.
 */
void FieldCheckRom(void)
{
    enum { FIRST_BANK = 0xC0, END_BANK = 0xF0 };
    u8 bank, want, have;

    wr16(field_scratch_3, 0);
    wr16(field_scratch_pointer, 0);
    wr8(field_scratch_pointer + 2, FIRST_BANK);
    do {
        u16 at = 0;
        do {
            bool carry = false;
            u32 from = rd24(field_scratch_pointer);
            u8 byte = rd8(from + at);
            wr8(field_scratch_3, add8(byte, rd8(field_scratch_3), &carry));
            wr8(field_scratch_3 + 1, add8(0, rd8(field_scratch_3 + 1), &carry));
            at++;
        } while (at != 0);
        bank = (u8)(rd8(field_scratch_pointer + 2) + 1);
        wr8(field_scratch_pointer + 2, bank);
    } while (bank != END_BANK);

    want = rd8(header_checksum + 1);
    have = rd8(field_scratch_3 + 1);
    if (want == have) {
        want = rd8(header_checksum);
        have = rd8(field_scratch_3);
        if (want == have) {
            return;
        }
    }
    for (;;) {
    }
}

/*
 * @routine C0:04F8 FieldClearDirectPage
 * WHAT IT DOES: Clears the first 256 bytes of work RAM. Nothing calls it.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearDirectPage(void)
{
    for (u16 i = 0; i != DIRECT_PAGE_SIZE; i++) {
        wr8(zero_word + i, 0);
    }
}

/*
 * @routine C0:0505 FieldSaveDirectPage
 * WHAT IT DOES: Puts the field's first 256 bytes of work RAM aside, before another part of the
 * game that uses the same bytes is called.
 * HOW: Copies $0000 to $00FF to $1200.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSaveDirectPage(void)
{
    for (u16 i = 0; i != DIRECT_PAGE_SIZE; i++) {
        wr8(direct_page_kept + i, rd8(zero_word + i));
    }
}

/*
 * @routine C0:0515 FieldRestoreDirectPage
 * WHAT IT DOES: Brings the field's first 256 bytes of work RAM back.
 * HOW: Copies $1200 to $12FF to $0000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldRestoreDirectPage(void)
{
    for (u16 i = 0; i != DIRECT_PAGE_SIZE; i++) {
        wr8(zero_word + i, rd8(direct_page_kept + i));
    }
}

/*
 * @routine C0:0525 FieldClearLowRam
 * WHAT IT DOES: Clears work RAM from $0000 to $11FF at power on.
 * HOW: Writes zeros through the work RAM port, 288 rounds of sixteen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearLowRam(void)
{
    enum { ROUNDS = 0x0120, A_ROUND = 16 };

    wr16(WMADDL, 0);
    wr8(WMADDH, 0);
    for (u16 i = 0; i < ROUNDS * A_ROUND; i++) {
        wr8(WMDATA, 0);
    }
}

/*
 * @routine C0:0573 FieldSetInterrupts
 * WHAT IT DOES: Makes the field's two interrupt routines the ones that run.
 * HOW: The cartridge's vectors lead to $1500 (vertical blank) and $1504 (screen timer) in work
 * RAM; a long jump to the field's own routine is written at each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSetInterrupts(void)
{
    enum { JUMP_LONG = 0x5C, VBLANK_AT = 0xC00182, TIMER_AT = 0xC00262 };

    wr8(vblank_jump, JUMP_LONG);
    wr8(timer_jump, JUMP_LONG);
    wr16(vblank_jump + 1, PTR(VBLANK_AT));
    wr8(vblank_jump + 3, BANK(VBLANK_AT));
    wr16(timer_jump + 1, PTR(TIMER_AT));
    wr8(timer_jump + 3, BANK(TIMER_AT));
}
