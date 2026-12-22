"""What a routine reads or writes in the stack bytes its caller left there.

LDA $05,S right after a JSR reads past the return address: the byte the calling
routine pushed before the call. In the C such a byte is a parameter called
stack5 (the distance the routine sees at its entry), and one the routine
writes is part of its result under the same name. A routine reached by a jump
sees the bytes of the one that jumped, so the jumper takes and hands back the
same ones, at its own distance.
"""
import os
import csv
import rom as R

PUSH = {'pha': 'm', 'phx': 'x', 'phy': 'x', 'php': 1, 'phb': 1, 'phk': 1, 'phd': 2, 'pea': 2, 'pei': 2, 'per': 2}
PULL = {'pla': 'm', 'plx': 'x', 'ply': 'x', 'plp': 1, 'plb': 1, 'pld': 2}


def arguments():
    """config/ff6/stack_args.csv: {version: {entry: bytes}}."""
    out = {'us': {}, 'jp': {}}
    with open(os.path.join(R.ROOT, 'config', 'ff6', 'stack_args.csv')) as f:
        for r in csv.DictReader(f):
            for v in out:
                out[v][int(r[v], 16) - 0xC00000] = int(r['bytes'])
    return out


def walk(c, e, args):
    """(reads, writes, exits): reads and writes as {(distance, size)}, exits as
    [(the distances written by then, the routine jumped to or None, depth)]."""
    reads, writes, exits = set(), set(), set()
    seen, work = set(), [(e, 0, frozenset())]
    while work:
        st = work.pop()
        if st in seen or len(seen) > 20000:
            continue
        seen.add(st)
        o, d, wr = st
        mn, mode, v, n, m, x = c.text(o)
        w = {'m': 2 - m, 'x': 2 - x}
        if mode in ('sr', 'sriy') and v > d:
            k = (v - d, 2 if mode == 'sriy' else 2 - m)
            if mn == 'sta' and mode == 'sr':
                writes.add(k)
                wr |= {k[0]}
            elif k[0] not in wr:
                reads.add(k)
        if mn in PUSH:
            d += w.get(PUSH[mn], PUSH[mn])
        elif mn in PULL:
            d = max(0, d - w.get(PULL[mn], PULL[mn]))
        elif mn == 'jsr' and mode == 'abs':
            d -= args.get(o & ~0xFFFF | v, 0)
        if mn in ('rts', 'rtl', 'rti'):
            exits.add((wr, None, 0))
        for t in c.succ[o]:
            if t in c.input and c.own[t] == t and c.own[t] != c.own[o]:
                exits.add((wr, t, d))
            elif c.own[t] == c.own[o]:
                work.append((t, d, wr))
    return reads, writes, exits


def find(c, args):
    """{entry: (in {distance: size}, out {distance: size})} of one version."""
    peek = {o for o in c.ins if c.text(o)[1] in ('sr', 'sriy')}
    want = {c.own[o] for o in peek}
    ways = {e: walk(c, e, args) for e in want}
    for e in args:
        ways[e] = ({k for k in ways[e][0] if k[0] > 2}, set(), set())
    I = {e: {k: s for k, s in w[0] if k > 2} for e, w in ways.items()}
    O = {e: {k: s for k, s in w[1] if k > 2} for e, w in ways.items()}
    # Those that jump to one of these see the same bytes.
    new = {e for e in ways if I[e] or O[e]}
    while new:
        more = set()
        for t in new:
            for o in c.jumps.get(t, ()):
                j = c.own[o]
                if j not in ways:
                    ways[j] = walk(c, j, args)
                    I[j], O[j] = {}, {}
                for wr, q, d in ways[j][2]:
                    if q == t:
                        for k, s in I[t].items():
                            if k > d + 2 and k - d not in wr and k - d not in I[j]:
                                I[j][k - d] = s
                                more.add(j)
                        for k, s in O[t].items():
                            if k > d + 2 and k - d not in O[j]:
                                O[j][k - d] = s
                                more.add(j)
        new = more
    # A byte written on some ways only must come in as well.
    change = True
    while change:
        change = False
        for e, (_, _, exits) in ways.items():
            for k, s in O.get(e, {}).items():
                if k in I[e]:
                    continue
                for wr, q, d in exits:
                    if k not in wr and (q is None or k + d not in O.get(q, {}) or k + d in I.get(q, {})):
                        I[e][k] = s
                        change = True
                        break
    return {e: (I[e], O[e]) for e in ways if I[e] or O[e]}
