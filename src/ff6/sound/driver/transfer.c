/*
 * transfer.c: taking songs, samples and tables from the S-CPU while the
 * driver runs.
 *
 * The S-CPU sends blocks. A block opens with a kind in port 1 and an address
 * in ports 2 and 3, and each step after it brings one to three bytes. Port 0
 * counts the steps, never 0, and the driver answers each with the same count. $F0
 * in port 0 ends a block; $F0 in port 1 then ends the transfer.
 */
#include "driver.h"

enum {
    BLOCK_END = 0xF0, TRANSFER_END = 0xF0, RESET_WORD = 0xF0FF,
    MODE_RESET = 0xF0,
    LOWEST_PAGE = 0x1A,             /* InstrumentTuning; below it lie the driver and its tables */
    END_PAGE = 0xF5                 /* the echo buffer's last page */
};

/* A count that is not the last one, read until two reads agree. */
static u8 wait_step(u8 count)
{
    while (rd8(PORT0) == count)
        ;
    do {
        count = rd8(PORT0);
    } while (rd8(PORT0) != count);
    return count;
}

/* Port 0 at $FF with $F0 in port 1: the S-CPU was reset and wants the boot
   program. SetDriverMode does not come back from this. */
static void give_up(void)
{
    wr8(zParam1, MODE_RESET);
    SetDriverMode();
}

/* Waits for the next step; false at the end of the block. */
static bool next_step(u8 *count)
{
    *count = wait_step(*count);
    if (rd8(PORT0) == BLOCK_END)
        return false;
    if (rd16(PORT0) == RESET_WORD)
        give_up();
    return true;
}

/*
 * @routine SPC:0E38 ReceiveTransfer
 * WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
 * S-CPU into memory.
 * HOW: Waits until port 0 holds a count, read twice the same. Port 1 is the block's
 * kind, answered in port 1: $F0 ends the transfer, else its low three bits pick from
 * TransferModes: 1 to 3 for that many bytes a step, 7 for moves within memory, the rest
 * skip. An address below $1A00 or from $F500 up is skipped too, to protect the driver
 * and the per-track words. The kind's routine is entered by RET once the S-CPU has
 * moved on, and jumps back to the next block at $0E40.
 * WAITS: for the S-CPU, at every step.
 * Entry: nothing. Exit: nothing kept; the ports cleared.
 */
void ReceiveTransfer(void)
{
    u8 count;

    do {
        do {
            count = rd8(PORT0);
        } while (count == 0);
    } while (rd8(PORT0) != count);

    for (;;) {
        u8 kind = rd8(PORT1);
        u16 to;

        if (kind == TRANSFER_END)
            break;
        wr8(PORT1, kind);
        kind &= 7;
        to = rd16(PORT2);
        wr16(zPointer, to);
        if (high_byte(to) < LOWEST_PAGE || high_byte(to) >= END_PAGE)
            kind = 0;
        wr8(PORT0, count);
        (void)rd16_high_first(TransferModes + 2 * kind);
        count = wait_step(count);
        switch (kind) {
        case 1: ReceiveBytes(&count); break;
        case 2: ReceiveWords(&count); break;
        case 3: ReceiveTriples(&count); break;
        case 7: MoveBlocks(&count); break;
        default: SkipTransfer(&count); break;
        }
    }
    wr8(PORT0, count);
    ClearPorts();
}

/*
 * @routine SPC:0E76 ReceiveTriples
 * WHAT IT DOES: Takes a block of three bytes a step: samples.
 * HOW: Ports 1 to 3 go to zPointer on; the answer goes out after the first is safe,
 * since the S-CPU writes port 1 last. Reaching page $F5 skips the rest.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zPointer the address. Exit: to the next block
 * at $0E40, X the last count.
 */
void ReceiveTriples(u8 *count)
{
    do {
        u8 value = rd8(PORT1);

        wr8(rd16(zPointer), value);
        wr8(PORT0, *count);
        value = rd8(PORT2);
        wr8((u16)(rd16(zPointer) + 1), value);
        value = rd8(PORT3);
        wr8((u16)(rd16(zPointer) + 2), value);
        value = rd8(zPointer);
        wr8(zPointer, value + 3);
        wr8(zPointer + 1, rd8(zPointer + 1) + (value + 3 > 0xFF));
        if (rd8(zPointer + 1) == END_PAGE) {
            SkipTransfer(count);
            return;
        }
    } while (next_step(count));
}

/*
 * @routine SPC:0EB2 ReceiveWords
 * WHAT IT DOES: Takes a block of two bytes a step: sequences and tables.
 * HOW: As ReceiveTriples, from ports 2 and 3.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zPointer the address. Exit: to the next block
 * at $0E40, X the last count.
 */
void ReceiveWords(u8 *count)
{
    do {
        u8 value = rd8(PORT2);

        wr8(rd16(zPointer), value);
        wr8(PORT0, *count);
        value = rd8(PORT3);
        wr8((u16)(rd16(zPointer) + 1), value);
        (void)increase16(zPointer);
        (void)increase16(zPointer);
        if (rd8(zPointer + 1) == END_PAGE) {
            SkipTransfer(count);
            return;
        }
    } while (next_step(count));
}

/*
 * @routine SPC:0EE6 ReceiveBytes
 * WHAT IT DOES: Takes a block of one byte a step.
 * HOW: As ReceiveWords, from port 3, but the answer goes out before the port is read,
 * so the S-CPU may already have changed it.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zPointer the address. Exit: to the next block
 * at $0E40, X the last count.
 */
void ReceiveBytes(u8 *count)
{
    do {
        u8 value;

        wr8(PORT0, *count);
        value = rd8(PORT3);
        wr8(rd16(zPointer), value);
        (void)increase16(zPointer);
        if (rd8(zPointer + 1) == END_PAGE) {
            SkipTransfer(count);
            return;
        }
    } while (next_step(count));
}

/*
 * @routine SPC:0F13 SkipTransfer
 * WHAT IT DOES: Lets a block pass that must not be stored.
 * HOW: Follows the counts to the block's end. It does not answer them, so an S-CPU that
 * waits for its answer waits for ever.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the last count. Exit: to the next block at $0E40, X the count then.
 */
void SkipTransfer(u8 *count)
{
    while (next_step(count))
        ;
}

/*
 * @routine SPC:0F31 MoveBlocks
 * WHAT IT DOES: Moves blocks within the memory, to close the gaps between samples a new
 * song does not need.
 * HOW: Three steps a move: the address to move from (the block's own), the one to move
 * to, and the length, each in ports 2 and 3. A forward copy; length 0 would copy all 64
 * KB. The next move's first step follows, or the block's end.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step; zPointer the address to move from. Exit: to the
 * next block at $0E40, X the last count.
 */
void MoveBlocks(u8 *count)
{
    for (;;) {
        u8 at = 0;

        wr16(zPointer2, rd16(PORT2));
        wr8(PORT0, *count);
        (void)NextTransferWord(count);
        wr16(zTemp, rd16(PORT2));
        wr8(PORT0, *count);
        do {
            u8 value = rd8((u16)(rd16(zPointer) + at));

            wr8((u16)(rd16(zPointer2) + at), value);
            if (++at == 0) {
                (void)increase(zPointer + 1);
                (void)increase(zPointer2 + 1);
            }
        } while (decrease16(zTemp) != 0);
        if (NextTransferWord(count))
            return;
        wr16(zPointer, rd16(PORT2));
        wr8(PORT0, *count);
        (void)NextTransferWord(count);
    }
}

/*
 * @routine SPC:0F64 NextTransferWord
 * WHAT IT DOES: Waits for the next step of a move.
 * HOW: The count changed and read twice the same. The carry is set for the block's end;
 * for a step it is cleared by a CLRC that hides in the operand of a MOV.
 * WAITS: for the S-CPU.
 * Entry: X the last count. Exit: X the count now, C set at the block's end.
 */
bool NextTransferWord(u8 *count)
{
    return !next_step(count);
}
