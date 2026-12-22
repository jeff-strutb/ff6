/*
 * dsp.c: writing the DSP's registers.
 */
#include "driver.h"

/*
 * @routine SPC:0648 WriteDsp
 * WHAT IT DOES: Writes one DSP register.
 * HOW: The register's number, then its value.
 * WAITS: no.
 * Entry: Y the register, A the value. Exit: A, X and Y kept.
 */
void WriteDsp(u8 dsp_register, u8 value)
{
    wr8(DSP_ADDRESS, dsp_register);
    wr8(DSP_DATA, value);
}

/*
 * @routine SPC:0FE8 WriteDspDirect
 * WHAT IT DOES: Command $FD: the S-CPU writes a DSP register itself.
 * HOW: The first parameter is the register, the second the value. A register the driver
 * shadows is overwritten again on the next tick.
 * WAITS: no.
 * Entry: zParam1, zParam2. Exit: nothing kept.
 */
void WriteDspDirect(void)
{
    u8 dsp_register = rd8(zParam1);

    WriteDsp(dsp_register, rd8(zParam2));
}
