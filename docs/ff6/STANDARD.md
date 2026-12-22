# Final Fantasy VI decomp: the standard

Targets: *Final Fantasy III* (US, Rev 1) and *Final Fantasy VI* (Japan),
Square, 1994, for the Super NES. Both ROMs are pinned by SHA-1 in
`tools/ff6/rom.py`. One C and one assembly source build both.

## 1. Two decompilations

The game was written in assembly, so no C can give its bytes back. Each
routine is decompiled twice.

| | Exact when |
|---|---|
| **ASM: byte exact** | the assembly reassembles to both ROMs, 0 differing bytes (`tools/ff6/build.py`), and is symbolic |
| **C: behaviour exact** | the C does exactly what the assembly does (`tools/ff6/equiv.py`) |

**M1** is the code in routines whose C is written and certified. **M2** is
the part of M1 whose assembly is also byte exact and symbolic. Both are code
bytes over all the code bytes of the game. C that is written but not
certified is counted apart and is never called M1.

**Unreached code is still code.** A routine nothing is known to reach is
decompiled like any other and stays in the count; its header says so.

Where the assembly and the C disagree, the assembly and the ROM are right.

## 2. The assembly

- **Symbolic.** No hexadecimal literal outside an immediate. An address is a
  name; a place inside a table or a record is the name plus a decimal
  offset. `PEA`'s word, a block move's banks and an offset into the stack
  (`,s`) are constants, not addresses.
- **A placeholder is not a name.** `ram_1234`, `rom_CF0000`, `fn_C00019` say
  only where a thing lies. They keep a draft building; a routine that still
  uses one is not finished.
- **Data stays in the ROM.** Tables, graphics, text and music are an
  `incbin` of the user's own copy, never typed in.
- **Both versions from one source.** Where the versions differ, the two
  readings stand side by side under a version condition, with a comment
  that says what the difference does.

## 3. The C

Readable, documented, typed C: arguments, locals, loops, structs and named
RAM. It says what the routine does. It is not written one step per
instruction, and it runs no original code.

What must be the original's:

- every read and write of work RAM, cartridge RAM and the hardware, in the
  assembly's order and number;
- every call, to the callee's C;
- the registers and flags a caller really reads after the return;
- odd results and bugs that are defined. A bug that would wreck the machine
  (a return to a wrong address left on the stack) is documented in the
  header, not reproduced.

**Access order:**

- One access in the assembly is one access in the C. A byte the assembly
  reads three times is read three times: no value is kept in a variable
  across a point where the original reads memory again.
- A wide access is one access of its width. Where the assembly takes a wide
  field a byte at a time, the C does too, in the same order.
- C fixes no order between the operands of `+`, `|`, `==`, `=` or `[]`, nor
  between a call's arguments. Two accesses never stand in one such
  expression: read one into a local first, in the original's order.
- `INC`, `DEC` and the shifts in memory read once, then write once.

The check of section 6 holds every routine to the order of its writes. Reads it
sees only by what they change, and in places the C still keeps in a variable
what the original reads again.

**The stack.** Stack bytes nothing reads are not game state. A register or
flag that is only pushed and pulled back, a return address, and what is left
below the stack pointer need not be carried into the C. A routine that reads
its caller's frame, or drops its return address, does what that does to the
game, and says so in its header. In the C:

- a call is a plain call. The two or three bytes of its return address are
  not written anywhere; the check gives the original a stack of its own and
  does not compare it;
- a register pushed for the routine jumped to is that routine's parameter
  (`s1`, `s2`);
- a byte the caller left on the stack and the routine reads there is a
  parameter named by its distance at the entry (`stack5`); one the routine
  overwrites is part of its result;
- a routine that pulls its caller's return address hands back `drop`, and
  the caller returns at once.

**Two widths.** The 65816 decodes the same bytes differently with 8-bit and
16-bit registers, and some routines are entered both ways. The C then has a
second function under the first (`Name_a16`, `Name_x16`), and the routine is
certified only if every one of them is.

## 4. Every routine's header

The same text in the C and the assembly, directly above the routine:

```
@routine BB:AAAA Name
WHAT IT DOES: its purpose, in game terms
HOW: how it does it
Entry: M, X, DB, D and the inputs.
Exit: the outputs and flags a caller reads, and what it clobbers.
WAITS: no, or what it waits on
```

The address is the US version's. A routine only the Japanese version has is
tagged `@routine_jp` with its Japanese address. What the game means comes
first; an address, an opcode or a register never stands in for it.

## 5. Filing

A routine is filed by its responsibility: what it is for decides its area
and its file. It is never filed by address, bank or the order it was written
in. The areas are the same in `src/ff6` and `asm/ff6`: `field`, `btlgfx`
(battle graphics), `battle` (battle logic), `menu`, `world`, `cutscene`,
`sound`. A file name says what its routines do.

## 6. Certification

The assembly is certified by the build: both images are assembled from
source and compared with the ROMs over their whole length.

The C is certified by running it. For each routine and each version, the
original's code and the C start from the same state, and what they do is
compared: every write to memory and to the hardware, in its order; all of
memory at the end; and the registers and flags a caller reads. Any difference
fails the routine. Reads are not compared one by one: a read that is missing or
out of place shows only when it changes something.

Each routine is checked twice: **alone**, where what it calls is the original's
code, and **linked** (`--linked`), where it is the C. M1 counts the first; the
second shows that the routines fit together.

How the states are found, routine by routine:

1. Numbered random states, with the values the routine compares with and the
   places it reads mixed in.
2. Where instructions are left that no state has run, new states are bred
   from the ones that came furthest: what was read just before a branch not
   yet taken is changed.
3. Where some are still left, **stand-ins** take the place of the routines
   called. Both sides get the same made-up results, so paths open that real
   callees hardly ever lead to, and what each side hands to a callee is
   compared, with all of memory. If the sides differ, the last callee before
   the difference runs for real and the state is run again, because a made-up
   result can be one the real routine never gives. What still differs with
   every callee real is a failure. The report gives the number of callees that
   had to be real.

The report gives the instructions of each routine that ran. A certified
routine with some that never ran is certified for what ran; that number is
part of the result.

- A certificate is for the source as it stands. A changed routine is
  certified again.
- A routine the check cannot run is **untested**, with the reason. Untested
  is not certified, and it is not counted.
- Where a caller reads only the high byte of a register after the return, only
  that byte is compared.
- A routine that never returns, or runs longer than the check allows, is
  compared by its first 3,000 writes, in order.
- Certified in one version is not certified in the other.
- A check that cannot fail proves nothing. Each one must catch a planted
  fault. `equiv.py --plant N` breaks N routines on purpose, one small change
  in each, and lists those it did not notice. Many of these are changes that
  do nothing; the others sit in instructions no state reached, or show only
  in states that random values seldom give. There the listing is what the C
  is held to.
- When the check fails, the listing says why. The C is corrected from the
  assembly, not changed until it passes, and the check is never loosened to
  let a routine through.

## 7. What is never committed

- **The ROMs, or any byte of their data:** no ROM image, no extracted table,
  picture, text or music, no unpacked program. `references/` and `build/`
  are not tracked.
- **Generated files under `build/`.** They come back from `setup.sh` and the
  tools.
- **Claims the tools did not make.** A number in the README comes from
  `tools/ff6/progress.py`.
- **Provenance.** Repository text and commit messages say what was found,
  what changed and why, and nothing else.

`.githooks/` holds commits to this: `tools/common/provcheck.py` for the text
and `tools/common/filing.py` for headers, filing, raw addresses and ROM
data.
