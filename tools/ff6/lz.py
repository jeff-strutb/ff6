"""lz.py: the game's compression (a 2 KB ring, eight items to a flag byte).

A stream starts with its own length, two bytes. A flag byte's bits, low
first, say literal (1) or copy (0); a copy is two bytes, the ring place's
low 8 bits, then its high 3 bits and the length less 3 in the low 5 bits.
The ring starts zeroed with its write place at $7DE."""


def unpack(d, o=0):
    n = d[o] | d[o + 1] << 8
    i, end, ring, w, out = o + 2, o + n, bytearray(2048), 0x7DE, bytearray()
    while i < end:
        f = d[i]; i += 1
        for b in range(8):
            if i >= end:
                break
            if f >> b & 1:
                c = d[i]; i += 1
                out.append(c); ring[w] = c; w = (w + 1) & 2047
            else:
                v = d[i] | d[i + 1] << 8; i += 2
                p, k = v & 0x7FF, (v >> 11) + 3
                for _ in range(k):
                    c = ring[p]; p = (p + 1) & 2047
                    out.append(c); ring[w] = c; w = (w + 1) & 2047
    return bytes(out)


def pack(s):
    """The packer's own choices, so that packed code is bit exact: the matches
    of a binary search tree over the ring (the classic LZSS encoder, N = 2048,
    F = 34, threshold 2), which decide between places of equal length."""
    N, F = 2048, 34
    NIL = N
    text = bytearray(N + F - 1)
    lson, rson, dad = [NIL] * (N + 1), [NIL] * (N + 257), [NIL] * (N + 1)
    mpos = mlen = 0

    def insert(r):
        nonlocal mpos, mlen
        cmp, p, mlen = 1, N + 1 + text[r], 0
        rson[r] = lson[r] = NIL
        while True:
            side = rson if cmp >= 0 else lson
            if side[p] == NIL:
                side[p] = r
                dad[r] = p
                return
            p = side[p]
            i = 1
            while i < F:
                cmp = text[r + i] - text[p + i]
                if cmp:
                    break
                i += 1
            if i > mlen:
                mpos, mlen = p, i
                if i >= F:
                    break
        dad[r], lson[r], rson[r] = dad[p], lson[p], rson[p]
        dad[lson[p]] = r
        dad[rson[p]] = r
        if rson[dad[p]] == p:
            rson[dad[p]] = r
        else:
            lson[dad[p]] = r
        dad[p] = NIL

    def delete(p):
        if dad[p] == NIL:
            return
        if rson[p] == NIL:
            q = lson[p]
        elif lson[p] == NIL:
            q = rson[p]
        else:
            q = lson[p]
            if rson[q] != NIL:
                while rson[q] != NIL:
                    q = rson[q]
                rson[dad[q]] = lson[q]
                dad[lson[q]] = dad[q]
                lson[q] = lson[p]
                dad[lson[p]] = q
            rson[q] = rson[p]
            dad[rson[p]] = q
        dad[q] = dad[p]
        if rson[dad[p]] == p:
            rson[dad[p]] = q
        else:
            lson[dad[p]] = q
        dad[p] = NIL

    out, group, flag, mask = bytearray(), bytearray(), 0, 1
    at, sp, r = 0, 0, N - F
    have = min(F, len(s))
    text[r:r + have] = s[:have]
    at = have
    for i in range(1, F + 1):
        insert(r - i)
    insert(r)
    while have > 0:
        mlen = min(mlen, have)
        if mlen <= 2:
            mlen = 1
            flag |= mask
            group.append(text[r])
        else:
            v = mpos | (mlen - 3) << 11
            group += bytes((v & 255, v >> 8))
        mask <<= 1
        if mask == 256:
            out.append(flag)
            out += group
            group, flag, mask = bytearray(), 0, 1
        last, i = mlen, 0
        while i < last and at < len(s):
            delete(sp)
            c = s[at]; at += 1
            text[sp] = c
            if sp < F - 1:
                text[sp + N] = c
            sp = (sp + 1) & (N - 1)
            r = (r + 1) & (N - 1)
            insert(r)
            i += 1
        while i < last:
            i += 1
            delete(sp)
            sp = (sp + 1) & (N - 1)
            r = (r + 1) & (N - 1)
            have -= 1
            if have:
                insert(r)
    if mask > 1:
        out.append(flag)
        out += group
    n = len(out) + 2
    return bytes((n & 255, n >> 8)) + bytes(out)
