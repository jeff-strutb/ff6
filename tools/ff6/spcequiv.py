#!/usr/bin/env python3
"""spcequiv.py: the sound driver's C against the driver's own bytes.

    spcequiv.py               every routine, 1000 states each
    spcequiv.py --states N    N states each
    spcequiv.py --plant       change one constant in a copy of the C, show that the
                              check catches it, then check the real C

Each routine's C (src/ff6/sound/driver) runs against its original bytes in
an SPC700 interpreter on the same made-up states: see spccore.py for what
is compared. The registers that count at the end are the routine's results
in config/ff6/spc/routines.csv; spcmap.py proves that no caller reads any
other. Routines that never return are run for 12000 accesses. A
code byte is proven when an instruction holding it ran in a state in which
its routine's C agreed, and the routine agreed in every state. The result goes to
build/ff6/spc/equiv.json, with the assembly's from the last spcbuild.py.
"""
import glob, json, os, re, shutil, subprocess, sys, time

import rom, spccore, spcmap

SOURCES = os.path.join(rom.ROOT, 'src', 'ff6', 'sound', 'driver')
WORK = os.path.join(spcmap.BUILD, 'equiv')
PLANT = ('voices.c', 'return sum > 0xFF ? (u8)sum : 0;', 'return sum > 0xFF ? (u8)sum : 1;')
# Code that no state can reach, and why.
DEAD = {0x0C13: 2}      # PlaySystemSound: a free voice was seen to be there, so the search never runs out;
                        # its states go through every set of taken voices
ENDS = {'': 0, 'main': 'END_MAIN', '0E40': 'END_BLOCK', 'never': 0}


def entries(m):
    """The entry addresses the state maker and the runner know."""
    at = {r['name']: r['address'] for r in m.routines}
    names = 'StartLoop MoveBlocks NextTransferWord PollCommand TickTracks MainLoop PlaySystemSound'.split()
    return 'enum { NextBlockAt = 0x0E40, %s };' % ', '.join('%sAt = 0x%04X' % (n, at[n]) for n in names)


def glue(m):
    """The C between the runner's registers and each routine's parameters."""
    out = []
    table = []
    for r in m.routines:
        args = []
        for w in r['args'].split():
            reg = w.split('.')[0]
            args.append('&count' if reg == '&x' else 'in->' + reg)
        body, out_regs, call = [], '', '%s(%s)' % (r['name'], ', '.join(args))
        if '&count' in args:
            body.append('u8 count = in->x;')
            out_regs = 'x'
        end = 'return %s;' % (ENDS[r['ends']] or 'END_RETURN')
        ret = r['returns']
        if ret == '':
            body.append(call + ';')
        elif ret == 'a':
            body.append('out->a = %s;' % call)
            out_regs += 'a'
        elif ret == 'ya':
            body += ['u16 ya_out = %s;' % call, 'out->a = (u8)ya_out; out->y = (u8)(ya_out >> 8);']
            out_regs += 'ay'
        elif ret == 'c':
            body.append('out->c = %s;' % call)
            out_regs += 'c'
        else:
            end = 'return %s ? %s : END_RETURN;' % (call, 'END_MAIN' if ret == 'restart' else 'END_OUTER')
        if '&count' in args:
            body.append('out->x = count;')
        if r['ends'] == 'never':
            end = ''
        out.append('static int call_%04X(Cpu *in, Cpu *out)\n{\n    (void)in; (void)out;\n    %s\n}\n' % (
            r['address'], '\n    '.join(body + ([end] if end else []))))
        table.append('    { 0x%04X, %d, "%s", call_%04X, "%s", "%s", "%s", %s, %d },' % (
            r['address'], r['size'], r['name'], r['address'], r['args'], out_regs, r['keeps'].replace(' ', ''),
            '-END_OUTER' if ret == 'noeffect' else ENDS[r['ends']], r['ends'] == 'never'))
    return '\n'.join(out) + '\nstatic const Routine routines[] = {\n%s\n};\n' % '\n'.join(table)


def build(m, plant=False):
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    for f in glob.glob(os.path.join(SOURCES, '*.[ch]')):
        s = open(f).read()
        if plant and os.path.basename(f) == PLANT[0]:
            if s.count(PLANT[1]) != 1:
                raise SystemExit('spcequiv.py: nothing to plant in %s' % PLANT[0])
            s = s.replace(PLANT[1], PLANT[2])
        open(os.path.join(WORK, os.path.basename(f)), 'w').write(s)
    open(os.path.join(WORK, 'runner.c'), 'w').write(spccore.SOURCE.replace('@ENTRIES@', entries(m)).replace('@ROUTINES@', glue(m)))
    open(os.path.join(WORK, 'driver.bin'), 'wb').write(m.bytes)
    exe = os.path.join(WORK, 'runner')
    p = subprocess.run(['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Wno-unused-parameter', '-I', WORK, '-o', exe]
                       + sorted(glob.glob(os.path.join(WORK, '*.c'))), capture_output=True, text=True)
    if p.returncode or p.stderr:
        print(p.stderr)
    if p.returncode:
        raise SystemExit('spcequiv.py: the C does not compile')
    return exe


def run(m, states, plant=False):
    exe = build(m, plant)
    p = subprocess.run([exe, os.path.join(WORK, 'driver.bin'), str(states)], capture_output=True, text=True)
    if p.returncode not in (0, 1):
        raise SystemExit('spcequiv.py: the runner stopped (%d)\n%s%s' % (p.returncode, p.stdout[-2000:], p.stderr))
    return p.stdout.splitlines()


def main(argv):
    states = int(argv[argv.index('--states') + 1]) if '--states' in argv else 1000
    m = spcmap.Map()
    bad_map = m.problems() + ['%04X %s: callers read %s' % x for x in spcmap.undeclared(m)]
    for b in bad_map:
        print('map: ' + b)
    if '--plant' in argv:
        print('planted in a copy of %s: %s' % (PLANT[0], PLANT[2]))
        caught = [l for l in run(m, states, True) if l.startswith('FAIL')]
        print('\n'.join('  caught: ' + l for l in caught) if caught else '  not caught')
        if not caught:
            return 1
        print('without it:')
    t = time.time()
    lines = run(m, states)
    ok, failed, code_ok, used = 0, [], 0, []
    names = {r['address']: r['name'] for r in m.routines}
    for l in lines:
        w = l.split()
        if w[0] == 'FAIL':
            print(l)
        elif w[0] == 'ROUTINE':
            used.append((int(w[3]), names[int(w[1], 16)]))
            if w[2] == '1':
                ok += 1
                code_ok += int(w[4])
            else:
                failed.append(names[int(w[1], 16)])
    unrun = [int(l.split()[1], 16) for l in lines if l.startswith('UNRUN')]
    inner = m.table['TransferModes']
    unrun = [a for a in unrun if not inner['address'] <= a < inner['address'] + inner['size']]
    code = sum(r['size'] for r in m.routines)
    dead = [a for a in unrun if any(d <= a < d + n for d, n in DEAD.items())]
    unrun = [a for a in unrun if a not in dead]
    if dead:
        print('code bytes no state can run: ' + ' '.join('$%04X' % a for a in dead))
    if unrun:
        print('code bytes never run in a passing state: ' + ' '.join('$%04X' % a for a in unrun))
    for l in lines:
        if l.startswith('ONEWAY'):
            _, a, how = l.split(None, 2)
            print('branch at $%s in %s: %s' % (a, m.owner(int(a, 16))['name'], how))
    print('states used: %d, the fewest %d (%s)' % (sum(n for n, _ in used), *min(used)))
    print('routines proven: %d of %d; code bytes proven: %d of %d (%.1f s)' % (
        ok, len(m.routines), code_ok, code, time.time() - t))
    asm = {'asm_bytes': 0, 'asm_diff': spcmap.IMAGE_SIZE}
    path = os.path.join(spcmap.BUILD, 'asm.json')
    if os.path.exists(path):
        asm = json.load(open(path))
    json.dump({'routines': len(m.routines), 'routines_ok': ok, 'code_bytes': code, 'code_bytes_ok': code_ok,
               'code_bytes_dead': len(dead),               'failed': failed, 'asm_bytes': asm['asm_bytes'], 'asm_diff': asm['asm_diff']},
              open(os.path.join(spcmap.BUILD, 'equiv.json'), 'w'), indent=1)
    return 1 if failed or bad_map or unrun else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
