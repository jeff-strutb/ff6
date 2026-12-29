#!/usr/bin/env python3
"""check_payload.py: prove that what the builder ships carries none of the cartridge's data.

    check_payload.py [--data FILE]... [--rom FILE]... PATH...

The payload is the native game built without its data; the data comes from the player's ROM. This takes each ROM and
the game's own form of its data (game.dat) in windows of 32 bytes, keeps those with enough different bytes to mean
anything, and looks for each at every place in every file of each PATH: folders are gone through, and zips (an .apk, an
.ipa) are looked into. A window of plain text is counted and does not fail.

It also fails on a file named as the game's data or its movies are (game.dat, opening.str, ending.str), and on the name of the home folder of whoever builds it.
"""
import hashlib
import io
import os
import re
import sys
import zipfile

WIN = 32
STEP = 32
KINDS = 12              # different bytes a window has at least


def name_grid(first_y):
    """where the hand stands on the screen for names: ten columns by seven rows, 16 dots apart, 8 more after the fifth.
    The game's C works it out (MenuNameHandPlace), and some compilers keep the result as a table"""
    return bytes(b for row in range(10) for column in range(10)
                 for b in (0x38 + 16 * column + (8 if column >= 5 else 0), first_y + 16 * row & 0xFF))


WORKED_OUT = name_grid(0x38)            # (the US version begins two rows further down)


def windows(path, into):
    data = open(path, 'rb').read()
    for o in range(0, len(data) - WIN + 1, STEP):
        w = data[o:o + WIN]
        if len(set(w)) >= KINDS and not counts_up(w) and w not in WORKED_OUT:
            into.setdefault(w, '%s at 0x%X' % (os.path.basename(path), o))


def counts_up(w):
    """numbers in a row, of one byte or two, which are nobody's: any program may hold them"""
    return any(len({(w[i + size] - w[i]) & 0xFF for i in range(0, WIN - size, size)}) == 1 for size in (1, 2))


def files(path):
    if os.path.isdir(path):
        for d, _, names in sorted(os.walk(path)):
            for n in sorted(names):
                if not os.path.islink(os.path.join(d, n)):
                    yield from files(os.path.join(d, n))
        return
    yield from inside(path, open(path, 'rb').read())


def inside(name, body):
    yield name, body
    if body[:4] == b'PK\3\4':
        with zipfile.ZipFile(io.BytesIO(body)) as z:
            for n in z.namelist():
                yield from inside(name + '!' + n, z.read(n))


def is_text(w):
    return all(32 <= b < 127 or b in (0, 9, 10, 13) for b in w)


def places(body, heads):
    """where a window may begin: most places are done with after 4 bytes"""
    for i in range(len(body) - WIN + 1):
        if body[i:i + 4] in heads:
            yield i


def main():
    look, paths, args = {}, [], sys.argv[1:]
    sources = 0
    while args:
        a = args.pop(0)
        if a in ('--data', '--rom') and args:
            windows(args.pop(0), look)
            sources += 1
        else:
            paths.append(a)
    if not sources or not paths:
        sys.exit(__doc__)
    heads = {w[:4] for w in look}
    home = os.path.expanduser('~').encode()
    bad = count = 0
    seen = set()
    for path in paths:
        for name, body in files(path):
            count += 1
            if re.split('[/!]', name)[-1] in ('game.dat', 'opening.str', 'ending.str'):
                print('%s: the game\'s data itself' % name)
                bad += 1
            digest = hashlib.md5(body).digest()
            if digest in seen:
                continue
            seen.add(digest)
            hits = text = 0
            for i in places(body, heads):
                w = body[i:i + WIN]
                if w in look:
                    if is_text(w):
                        text += 1
                        continue
                    hits += 1
                    if hits <= 5:
                        print('%s: at 0x%X, %s' % (name, i, look[w]))
            if hits or text:
                print('%s: %d windows of the game\'s data (and %d of text)' % (name, hits, text))
            if home in body:
                print('%s: names the folder %s' % (name, home.decode()))
                hits += 1
            bad += hits
    if bad:
        sys.exit('check_payload: the payload holds what it must not')
    print('check_payload: %d files hold none of %d windows of the game\'s data' % (count, len(look)))


if __name__ == '__main__':
    main()
