#!/usr/bin/env python3
"""Compare the PAL executable with the other builds in disks/.

Usage: compare_releases.py [BUILD...] [--vtables] [--functions] [--strings] [--sprites]
       BUILD: proto n1 n2 slps (default: all present). No option prints a summary.

Functions are paired by content, not by address: every address, jump target and
$gp offset is masked, and a pair counts only if that content is unique on both
sides. Pairs then spread to neighbours: the callees of two paired functions, in
order, the slots of two paired vtables, and equal runs between paired functions. "same" = equal masked content;
"changed" = paired through a caller or a vtable, content differs.

Names are this project's PAL names. An unpaired function is not proven to be
new or cut: a changed function with no paired caller also looks like that.
"""
import argparse
import collections
import os
import re
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASE = 0x80010000
BUILDS = {
    'pal': 'bin/SLES_010.90',
    'proto': 'disks/prototype/ext/SLUS_006.01',
    'n1': 'disks/demo/N1/N1.EXE',
    'n2': 'disks/demo/N2/N2.EXE',
    'slps': 'disks/slps_015.01.bin',
}
JR_RA = 0x03E00008


class Build:
    def __init__(self, name):
        self.name = name
        raw = open(os.path.join(ROOT, BUILDS[name]), 'rb').read()
        self.data = raw[0x800:] if raw.startswith(b'PS-X EXE') else raw
        self.words = struct.unpack(f'<{len(self.data) // 4}I', self.data[:len(self.data) & ~3])
        self.end = BASE + 4 * len(self.words)
        self.find_text()
        self.gp = self.find_gp()
        self.find_functions()
        self.find_refs()
        self.find_vtables()
        self.sig = {f: self.signature(f) for f in self.starts}

    def w(self, a):
        return self.words[(a - BASE) >> 2]

    def find_text(self):
        """Code runs from the first to the last address with calls around it."""
        jr = [BASE + 4 * i for i, v in enumerate(self.words) if v == JR_RA]
        # A few small routines, then the constants, then the game's code: the
        # widest gap between returns near the start is the constants.
        near = [a for a in jr if a < BASE + 0x8000]
        gap = max(range(len(near) - 1), key=lambda i: near[i + 1] - near[i])
        self.text = near[gap + 1]
        # The first function has no stack frame. Step back over it, up to the
        # padding or pointer that ends the constants.
        while self.w(self.text - 4) and self.w(self.text - 4) >> 20 != 0x800:
            self.text -= 4
        self.text_end = jr[-1] + 8

    def find_gp(self):
        for i, v in enumerate(self.words[:-1]):
            if v >> 16 == 0x3C1C and self.words[i + 1] >> 16 == 0x279C:
                lo = self.words[i + 1] & 0xFFFF
                return ((v & 0xFFFF) << 16) + lo - ((lo & 0x8000) << 1)
        return None

    def is_code(self, a):
        return self.text <= a < self.text_end and a % 4 == 0

    def find_functions(self):
        starts = set()
        for a in range(self.text, self.text_end, 4):
            v = self.w(a)
            if v >> 26 == 3:
                t = (v & 0x3FFFFFF) << 2 | 0x80000000
                if self.is_code(t):
                    starts.add(t)
            elif v == JR_RA and a + 8 < self.text_end:
                b = a + 8
                while b < self.text_end and self.w(b) == 0:
                    b += 4
                # A function with several returns continues after one; a frame or
                # a pointer elsewhere marks a start.
                if self.w(b) >> 16 == 0x27BD and self.w(b) & 0x8000:
                    starts.add(b)
        for i, v in enumerate(self.words):  # {0, fn} vtable entries and {0,-1,fn} literals
            if i and self.words[i - 1] in (0, 0xFFFF0000) and self.is_code(v) \
                    and not self.is_code(BASE + 4 * i) and self.w(v - 8) in (JR_RA, 0):
                starts.add(v)
        self.starts = sorted(starts)
        self.index = {f: i for i, f in enumerate(self.starts)}
        self.next = dict(zip(self.starts, self.starts[1:] + [self.text_end]))

    def body(self, f):
        end = self.next[f]
        while end > f + 8 and self.w(end - 4) == 0 and self.w(end - 8) != JR_RA:
            end -= 4
        return range(f, end, 4)

    def signature(self, f):
        """Instruction words with everything that relocation changes removed."""
        out, hi = [], {}
        for a in self.body(f):
            v = self.w(a)
            op, rs, rt = v >> 26, v >> 21 & 31, v >> 16 & 31
            if op in (2, 3):
                v = op << 26
            elif op == 15 and 0x8000 <= (v & 0xFFFF) < 0x8020:
                hi[rt] = True
                v &= ~0xFFFF
            elif (op == 9 or op >= 32) and (rs == 28 or hi.get(rs)):
                v &= ~0xFFFF
                if op == 9 or op < 40:
                    hi.pop(rt, None)
            elif op in (13, 15, 9) or 32 <= op < 40:
                hi.pop(rt, None)
            out.append(v)
        return tuple(out)

    def calls(self, f):
        return [t for a in self.body(f) if self.w(a) >> 26 == 3
                and self.is_code(t := (self.w(a) & 0x3FFFFFF) << 2 | 0x80000000)]

    def find_refs(self):
        self.refs = collections.defaultdict(list)
        self.consts = collections.defaultdict(list)     # 32-bit lui/ori constants
        hi, up = {}, {}
        for a in range(self.text, self.text_end, 4):
            v = self.w(a)
            op, rs, rt, imm = v >> 26, v >> 21 & 31, v >> 16 & 31, v & 0xFFFF
            simm = imm - ((imm & 0x8000) << 1)
            if op == 15:
                hi[rt] = up[rt] = imm << 16
            elif op == 13 and rs in up:
                self.consts[up[rs] | imm].append(a)
                up.pop(rt, None), hi.pop(rt, None)
            elif op == 9 or op >= 32:
                if rs == 28 and self.gp:
                    self.refs[self.gp + simm].append(a)
                elif rs in hi:
                    self.refs[hi[rs] + simm].append(a)
                if op == 9 or op < 40:
                    hi.pop(rt, None), up.pop(rt, None)

    def find_vtables(self):
        self.vtables = {}
        for a in sorted(self.refs):
            if not (BASE + 0x300 <= a < self.text and a % 4 == 0) or self.w(a) or self.w(a + 4):
                continue
            slots, p = [], a + 8
            while p + 8 <= self.text and self.w(p) == 0 and self.is_code(self.w(p + 4)):
                slots.append(self.w(p + 4))
                p += 8
            if slots:
                self.vtables[a] = tuple(slots)

    def private_bases(self):
        """vtables whose virtuals are the empty copies a file keeps for itself."""
        return [a for a, s in self.vtables.items() if len(s) >= 3 and
                list(s) == list(range(s[0], s[0] - 8 * len(s), -8))
                or len(s) >= 3 and all(s[0] - 8 * k == t for k, t in enumerate(reversed(s[1:]), 1))
                and all(self.w(t) == JR_RA for t in s[1:])]

    def strings(self):
        seen = {}
        for m in re.finditer(rb'[\x20-\x7e\n\t]{4,}\0', self.data):
            seen.setdefault(m[0][:-1].decode(), BASE + m.start())
        return seen

    def owner(self, a):
        import bisect
        return self.starts[bisect.bisect_right(self.starts, a) - 1]


def pal_names():
    names = {}
    for m in re.finditer(r'^(\w+) = (0x[0-9A-Fa-f]+);', open(os.path.join(ROOT, 'symbol_addrs.txt')).read(), re.M):
        names[int(m[2], 16)] = m[1]
    return names


def pair(p, o):
    """{PAL function: other function}, {PAL vtable: other vtable}."""
    fwd, back = {}, {}

    def add(a, b):
        if a in fwd or b in back:
            return False
        fwd[a], back[b] = b, a
        return True
    by = lambda b: collections.Counter(b.sig.values())
    pc, oc = by(p), by(o)
    where = {s: f for f, s in o.sig.items() if oc[s] == 1}
    for f, s in p.sig.items():
        if len(s) >= 6 and pc[s] == 1 and s in where:
            add(f, where[s])
    vt = {}
    vt_users = lambda b, v: [b.owner(a) for a in b.refs[v]]
    todo = list(fwd)
    while todo:
        f = todo.pop()
        g = fwd[f]
        a, b = p.calls(f), o.calls(g)
        if len(a) == len(b):
            todo += [x for x, y in zip(a, b) if x in p.sig and y in o.sig and add(x, y)]
        va = [d for d in p.vtables if f in vt_users(p, d)] if not todo else []
        if not todo:
            # vtables used by exactly paired functions, in order of use
            for v in p.vtables:
                if v in vt:
                    continue
                votes = collections.Counter()
                for u in set(vt_users(p, v)) & fwd.keys():
                    cand = [x for x in o.vtables if fwd[u] in vt_users(o, x)]
                    mine = [x for x in p.vtables if u in vt_users(p, x)]
                    if len(cand) == len(mine):
                        order = lambda b, fn, l: sorted(l, key=lambda x: min(r for r in b.refs[x] if b.owner(r) == fn))
                        votes[dict(zip(order(p, u, mine), order(o, fwd[u], cand)))[v]] += 1
                if votes:
                    best = votes.most_common(1)[0][0]
                    if best not in vt.values():
                        vt[v] = best
                        s, t = p.vtables[v], o.vtables[best]
                        # slot counts differ between builds; the destructor is first
                        pairs = zip(s, t) if len(s) == len(t) else [(s[0], t[0]), (s[-1], t[-1])]
                        todo += [x for x, y in pairs if x in p.sig and y in o.sig and add(x, y)]
        if not todo:
            # Files keep their order, so an equal run between two pairs is the
            # same run; otherwise take the content that is unique within it.
            known = [f for f in p.starts if f in fwd]
            for a, b in zip(known, known[1:]):
                mine = [f for f in p.starts[p.index[a] + 1:p.index[b]]]
                if not mine or fwd[b] <= fwd[a]:
                    continue
                other = o.starts[o.index[fwd[a]] + 1:o.index[fwd[b]]]
                if any(f in back for f in other):
                    continue
                if len(mine) == len(other) and all(
                        p.sig[x] == o.sig[y] or len(p.sig[x]) > 12 for x, y in zip(mine, other)):
                    todo += [x for x, y in zip(mine, other) if add(x, y)]
                    continue
                at = 0
                for x in mine:
                    hit = next((k for k in range(at, len(other)) if o.sig[other[k]] == p.sig[x]), None)
                    if hit is not None:
                        todo += [x] if add(x, other[hit]) else []
                        at = hit + 1
    return fwd, vt


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('builds', nargs='*')
    for opt in ('vtables', 'functions', 'strings', 'sprites'):
        ap.add_argument('--' + opt, action='store_true')
    args = ap.parse_args()
    names, pal = pal_names(), Build('pal')
    picked = args.builds or [b for b in BUILDS if b != 'pal' and os.path.exists(os.path.join(ROOT, BUILDS[b]))]
    show = lambda b, note='': print(
        f'{b.name:6} text {b.text:08X}-{b.text_end:08X} gp {b.gp or 0:08X}  {len(b.starts)} functions, '
        f'{len(b.vtables)} vtables, slots {dict(sorted(collections.Counter(map(len, b.vtables.values())).items()))}, '
        f'{len(b.private_bases())} private bases, {b.data.count(b"END2")} END2{note}')
    show(pal)
    for key in picked:
        o = Build(key)
        fwd, vt = pair(pal, o)
        same = sum(pal.sig[a] == o.sig[b] for a, b in fwd.items())
        back, vback = {b: a for a, b in fwd.items()}, {b: a for a, b in vt.items()}
        show(o)
        print(f'       paired with PAL: {len(fwd)} functions ({same} same, {len(fwd) - same} changed), {len(vt)} vtables')
        label = lambda f: names.get(back[f], f'{back[f]:08X}') if f in back else '?'
        if args.vtables:
            print(f'  vtables only in {key}:')
            for v, s in o.vtables.items():
                if v not in vback:
                    print(f'    {v:08X}', *(f'{f:08X}={label(f)}' for f in s))
            print('  vtables only in PAL:')
            for v, s in pal.vtables.items():
                if v not in vt:
                    print(f'    {v:08X}', *(names.get(f, f'{f:08X}') for f in s))
        if args.functions:
            print(f'  changed:')
            for a, b in sorted(fwd.items()):
                if pal.sig[a] != o.sig[b]:
                    print(f'    {a:08X} {b:08X} {names.get(a, "?")}: {len(pal.sig[a])} -> {len(o.sig[b])} words')
            for title, build, got in ((f'only in {key}', o, back), ('only in PAL', pal, fwd)):
                print(f'  {title}:')
                for f in build.starts:
                    if f not in got:
                        print(f'    {f:08X} {len(build.sig[f])} words {names.get(f, "") if build is pal else ""}')
        if args.strings:
            a, b = pal.strings(), o.strings()
            print(f'  strings only in {key} that code refers to:')
            for s, at in sorted(b.items(), key=lambda x: x[1]):
                if s not in a and o.refs.get(at):
                    print(f'    {at:08X} {s!r} used by', *sorted({f'{o.owner(r):08X}={label(o.owner(r))}' for r in o.refs[at]}))
        if args.sprites:
            ids = {int(m[2], 16): m[1] for m in re.finditer(
                r'#define\s+(\w+)\s+(0x[0-9a-fA-F]+)', open(os.path.join(ROOT, 'include/Game/asset_ids.h')).read())}
            big = lambda b: {c for c in b.consts if bin(c).count('1') > 3 and c >> 24} | \
                {v for v in b.words[(b.text_end - BASE) >> 2:] if v in ids}
            only = big(o) - big(pal)
            print(f'  32-bit constants in code only in {key}: {len(only)}')
            for c in sorted(only, key=lambda c: min(o.consts.get(c, [0]))):
                print(f'    {c:08X} {ids.get(c, ""):36}', *sorted({f'{o.owner(r):08X}={label(o.owner(r))}' for r in o.consts.get(c, [])}))


if __name__ == '__main__':
    main()
