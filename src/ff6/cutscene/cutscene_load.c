/* Bringing in the cutscene program, which is packed in ROM and runs from work RAM. */
#include "ff6.h"

/* The four doors at the head of the bank are far calls from the field code. */

/*
 * @routine C2:6800 CutsceneDoorSecond
 * WHAT IT DOES: Door to the cutscene program's second entry.
 * HOW: A jump, so that the caller's address does not depend on what follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneDoorSecond(void)
{
    CutsceneRunSecond();
}

/*
 * @routine C2:6803 CutsceneDoorFirst
 * WHAT IT DOES: Door to the cutscene program's first entry.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneDoorFirst(void)
{
    CutsceneRunFirst();
}

/*
 * @routine C2:6806 CutsceneDoorThird
 * WHAT IT DOES: Door to the cutscene program's third entry.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneDoorThird(void)
{
    CutsceneRunThird();
}

/*
 * @routine C2:6809 CutsceneDoorFourth
 * WHAT IT DOES: Door to the cutscene program's fourth entry.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneDoorFourth(void)
{
    CutsceneRunFourth();
}

/*
 * @routine C2:680C CutsceneRunFirst
 * WHAT IT DOES: Unpacks the cutscene program and starts it at its first entry.
 * HOW: Loads it, then jumps to $7E:5000; the program returns to the field code itself.
 * WAITS: as the cutscene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneRunFirst(void)
{
    CutsceneUnpackProgram();
    CutsceneEntryFirst();
}

/*
 * @routine C2:6813 CutsceneRunSecond
 * WHAT IT DOES: Unpacks the cutscene program and starts it at its second entry.
 * HOW: Loads it, then jumps to $7E:5003.
 * WAITS: as the cutscene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneRunSecond(void)
{
    CutsceneUnpackProgram();
    CutsceneEntrySecond();
}

/*
 * @routine C2:681A CutsceneRunThird
 * WHAT IT DOES: Unpacks the cutscene program and starts it at its third entry.
 * HOW: Loads it, then jumps to $7E:5006.
 * WAITS: as the cutscene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneRunThird(void)
{
    CutsceneUnpackProgram();
    CutsceneEntryThird();
}

/*
 * @routine C2:6821 CutsceneRunFourth
 * WHAT IT DOES: Unpacks the cutscene program and starts it at its fourth entry.
 * HOW: Loads it, then jumps to $7E:5009.
 * WAITS: as the cutscene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneRunFourth(void)
{
    CutsceneUnpackProgram();
    CutsceneEntryFourth();
}

/*
 * @routine C2:6828 CutsceneUnpackProgram
 * WHAT IT DOES: Unpacks the cutscene program from C2:686C to $7E:5000, where it runs.
 * HOW: Hands the unpacker its two 24-bit pointers, the source at $F3 and the
 * destination at $F6, with the direct page and the zero word at its start put
 * in order first. Every register, the data bank and the direct page are saved
 * and put back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneUnpackProgram(void)
{
    enum { PACKED = 0xC2686C, RUNS_AT = 0x7E5000 };

    wr16(zero_word, 0);
    wr8(WMADDH, 0x7E);
    wr16(cutscene_unpack_from, PTR(PACKED));
    wr8(cutscene_unpack_from + 2, BANK(PACKED));
    wr16(cutscene_unpack_to, PTR(RUNS_AT));
    wr8(cutscene_unpack_to + 2, BANK(RUNS_AT));
    (void)BattleGfxUnpack();
}
