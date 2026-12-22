#!/usr/bin/env python3
"""Find and test the original C++ source-file boundaries in the ROM.

gcc 2.7.2 emits a private copy of a class's inline virtual functions (and of
its inline operator delete) at the end of every source file that needs them.
The base Entity class leaves: empty virtual, empty virtual, destructor,
operator delete. The end of each such group is the end of a source file.

Tests, using only things the compiler makes file-local:
  1. each group's vtable and operator delete are used only from its own file
  2. no jump table or pooled member-pointer literal is used from two files
  3. those tables and literals appear in memory in file order
  4. the string "END2" (the secret-ending movie, used by an inline function in a
     shared header) occurs once at the start of the .sdata of every file from
     the second boundary on, and is used only by the file that owns it

Tests 2 and 3 confirm the order but are loose about the exact cut; tests 1 and 4
and the code shape pin it.

Run from the repo root after a build. Prints the boundaries and any violation.
"""
import bisect, collections, re, struct, subprocess, sys

BASE, OFF = 0x80010000, 0x800
TEXT, TEXT_END = 0x800131F0, 0x80082EE0
GP = 0x800A5954
rom = open('bin/SLES_010.90', 'rb').read()
def w(a): return struct.unpack_from('<I', rom, a - BASE + OFF)[0]

def find_groups():
    """[(first nop, dtor, op delete, end)]: found by code shape, not by name."""
    out = []
    for a in range(TEXT, TEXT_END, 4):
        if [w(a + 4 * k) for k in range(4)] != [0x03E00008, 0, 0x03E00008, 0]: continue
        d = a + 16
        if w(d) != 0x27BDFFE8: continue                       # addiu sp,sp,-0x18
        jal = [k for k in range(16) if w(d + 4 * k) >> 26 == 3]
        if not jal: continue
        target = (w(d + 4 * jal[0]) & 0x3FFFFFF) << 2 | 0x80000000
        end = d
        while w(end) != 0x03E00008: end += 4
        end += 8
        if target != end: continue                            # private operator delete follows
        while w(end) != 0x03E00008: end += 4
        end += 8
        while w(end) == 0: end += 4
        out.append((a, d, target, end))
    return out

def references():
    """Yield (code address, data address) for lui pairs and gp-relative accesses."""
    hi = {}
    for a in range(TEXT, TEXT_END, 4):
        i = w(a); op, rs, rt = i >> 26, i >> 21 & 31, i >> 16 & 31
        s = (i & 0xFFFF) - ((i & 0x8000) << 1)
        if i == 0x03E00008: pass
        if op == 15: hi[rt] = (i & 0xFFFF) << 16; continue
        if op == 9 or op >= 32:
            if rs == 28: yield a, GP + s
            elif rs in hi: yield a, hi[rs] + s
            if op == 9 or op < 40: hi.pop(rt, None)
        elif op == 0:
            rd = i >> 11 & 31
            if i & 63 == 33 and rs in hi and rt != 0 and rd == rs: continue   # indexed: keep base
            hi.pop(rd, None)
        elif op == 13: hi.pop(rt, None)

def check(bounds, refs, tables, literals, verbose=True):
    tu = lambda a: bisect.bisect_right(bounds, a)
    split, order = [], []
    for name, addrs in (('jump table', tables), ('pooled literal', literals)):
        prev = None
        for d in sorted(addrs):
            users = {tu(a) for a in refs[d]}
            if len(users) > 1: split.append((name, d, sorted(hex(a) for a in refs[d])))
            t = min(users)
            if prev is not None and t < prev[1]: order.append((name, prev, (d, t)))
            prev = (d, t)
    return split, order

def main():
    groups = find_groups(); bounds = [g[3] for g in groups]
    refs = collections.defaultdict(list)
    for a, d in references(): refs[d].append(a)
    is_code = lambda v: TEXT <= v < TEXT_END and v % 4 == 0
    # {0, -1, fn} literals loaded by value from .sdata, and jump tables in .rodata
    literals = {d for d in refs if GP <= d < GP + 0x800 and struct.unpack_from('<hh', rom, d - BASE + OFF) == (0, -1)}
    def is_table(d):
        # every entry of a real switch table points near the code that uses it
        return all(is_code(w(d + 4 * k)) and abs(w(d + 4 * k) - refs[d][0]) < 0x1800 for k in range(3))
    tables = {d for d in refs if 0x80010324 <= d < TEXT and d % 4 == 0 and is_table(d)}
    print(f'{len(groups)} boundaries, {len(tables)} jump tables, {len(literals)} pooled literals\n')
    calls = collections.defaultdict(list)
    for a in range(TEXT, TEXT_END, 4):
        if w(a) >> 26 == 3: calls[(w(a) & 0x3FFFFFF) << 2 | 0x80000000].append(a)
    bad = 0; start = TEXT
    for nop, dtor, od, end in groups:
        vt = [d for d in range(0x80010324, TEXT, 4) if w(d) == 0 and w(d + 4) == dtor]
        users = calls[od] + [a for v in vt for a in refs[v - 8]]
        outside = [hex(a) for a in users if not start <= a < end]; bad += len(outside)
        print(f'{start:08X}-{end:08X}  vtable {vt[0] - 8 if vt else 0:08X}  {len(users):3} uses, outside: {outside or "none"}')
        start = end
    split, order = check(bounds, refs, tables, literals)
    print(f'\n1. private copies used from another file: {bad}')
    print(f'2. file-local data shared by two files:   {len(split)}'); [print('    ', s) for s in split]
    print(f'3. file-local data out of file order:     {len(order)}'); [print('    ', o) for o in order]
    markers = [m.start() - OFF + BASE for m in re.finditer(b'END2', rom)]
    tu = lambda a: bisect.bisect_right(bounds, a)
    wrong = []
    lits = sorted(literals)
    for n, m in enumerate(markers):
        f = n + 2                                  # files 0 and 1 have no copy
        if any(tu(a) != f for a in refs[m]): wrong.append((hex(m), 'used from another file'))
        i = bisect.bisect_right(lits, m)
        if i and min(tu(a) for a in refs[lits[i - 1]]) >= f: wrong.append((hex(m), 'after its own file'))
        if i < len(lits) and min(tu(a) for a in refs[lits[i]]) < f: wrong.append((hex(m), 'before an earlier file'))
    if len(markers) != len(bounds) - 1: wrong.append(('count', len(markers), len(bounds) - 1))
    print(f'4. END2 copies: {len(markers)} for {len(bounds) - 1} files, misplaced: {wrong or "none"}')
    if '--compare' in sys.argv:
        import random
        random.seed(1); r = []
        for _ in range(500):
            b = sorted(random.sample(range(TEXT, TEXT_END, 4), len(bounds)))
            s, o = check(b, refs, tables, literals); r.append(len(s) + len(o))
        print(f'\nrandom boundaries: average {sum(r) / len(r):.1f} violations, {r.count(0)} of 500 sets have none')
        shifted = [sum(map(len, check(sorted(set(b + d for b in bounds)), refs, tables, literals))) for d in (-0x800, -0x400, 0x400, 0x800)]
        print(f'all boundaries shifted by -0x800, -0x400, +0x400, +0x800: {shifted} violations')
    return 1 if bad or split or order or wrong else 0

if __name__ == '__main__': sys.exit(main())
