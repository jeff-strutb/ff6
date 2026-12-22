/* host.h: what the checker's parts share: registers, routine facts, the bus. */
#ifndef HOST_H
#define HOST_H
#include "machine.h"

typedef struct {
    u16 a, x, y;
    bool c, z, n, v;
    u16 s[8];           /* what a jumper pushed for this routine to pull */
    u8 under[16];       /* the caller's stack bytes, by their distance at the entry */
    bool drop;          /* it returned past its caller */
} Regs;

enum { PULL_JUNK, PULL_PARAM, PULL_P, PULL_DB, PULL_D };
typedef struct { u8 kind, size; u16 value; } Pull;

typedef struct {
    const char *name;
    u32 entry;          /* CPU address */
    u32 bytes;
    u8 m, x;
    u16 d;
    u8 db;
    u8 inner, outer;    /* bytes of the two return frames */
    u8 can_drop, nunder, npulls;    /* nunder: caller's stack bytes to lay under the frame */
    Pull pulls[8];
    void (*c)(Regs *);  /* the C, or null */
    const char *in, *out;       /* registers: AXY 16 bits, axy 8, czvn flags, D drop, 3 to F stack bytes */
    const u32 *body;    /* offsets of its own instructions */
    u32 nbody;
    const u32 *addrs;   /* places it reads by a fixed address */
    u32 naddrs;
    const u8 *imms;     /* numbers it compares and masks with */
    u32 nimms;
    u8 stand;           /* 1: a stand-in can take its place, 2: likewise, and it never returns */
    u8 back[4];         /* the widths it returns with, m << 1 | x, by those it is entered with; 9: not known */
    s32 dbout, dout;    /* the banks it leaves, -1: as they were */
    const char *in2;    /* in, with hij for registers of which only the high byte counts */
} Routine;

typedef struct { u32 at; const u32 *member; u32 n; bool pointer; } Table;   /* member: CPU address or 0 */

extern const Routine routines[];
extern const u32 nroutines;
extern const Table tables[];
extern const u32 ntables;
extern bool linked;

void call_asm(u32 id, Regs *r);
void poison(Regs *r);
u32 pick(u32 table, u16 key);           /* which member an index or pointer stands for */
#endif
