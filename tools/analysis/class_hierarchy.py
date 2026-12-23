#!/usr/bin/env python3
"""List every class with virtual functions: file, size, parent and overrides.

Usage: class_hierarchy.py [--json] [--check BUILD]

Works on the PAL executable alone. For each vtable:
  file    index of the original source file that uses it (see tu_boundaries.py)
  parent  the class whose destructor this destructor calls ("destructor"), or
          whose vtable it stores after its own, inlined ("inlined"), or whose
          constructor this constructor calls ("constructor"). A constructor may
          name a closer parent than the destructor; other disagreements are
          printed as conflicts and leave the parent out.
  copy    this table is another file's copy of the class named after "copy of"
  size    the size passed to the allocator just before the constructor call;
          "?" if never allocated that way, a list if callers differ
  slots   virtual functions; "=" marks one shared with the parent

--check BUILD derives the same things from another build (see
compare_releases.py), pairs the classes, and reports disagreements. The builds
share source, so this tests the reading of the binary, not the source model.
Class names are not in the binary; the names shown are our function names.
"""
import argparse
import bisect
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare_releases as cr


def allocations(b, alloc):
    """{constructor: sizes}: allocator calls whose result is the next call's $a0."""
    out = collections.defaultdict(collections.Counter)
    jal = 3 << 26 | (alloc >> 2 & 0x3FFFFFF)
    for a in range(b.text, b.text_end, 4):
        if b.w(a) != jal:
            continue
        size = None
        for x in [a + 4, *range(a - 4, a - 60, -4)]:
            v = b.w(x)
            if v >> 26 == 9 and v >> 16 & 31 == 5:              # li $a1, size
                size = v & 0xFFFF if v >> 21 & 31 == 0 else None
                break
            if x < a and v >> 26 in (2, 3):
                break
        if not size:
            continue
        for x in range(a + 8, a + 120, 4):
            if b.w(x) >> 26 == 3:
                out[(b.w(x) & 0x3FFFFFF) << 2 | 0x80000000][size] += 1
                break
    return out


def classes(b, alloc):
    private = set(b.private_bases())
    groups = sorted(min(b.vtables[v][1:]) for v in private if len(b.vtables[v]) >= 3)
    dtor_of = {s[0]: v for v, s in b.vtables.items() if v not in private}
    root = min(private)                                 # first file's copy
    users = {v: {b.owner(r) for r in b.refs[v]} for v in b.vtables}
    ctors = {v: users[v] - {s[0] for s in b.vtables.values()} for v in b.vtables}
    ctor_of = collections.defaultdict(set)
    for v, fs in ctors.items():
        for f in fs:
            ctor_of[f].add(v)
    sizes = allocations(b, alloc)
    out = {}
    for v, slots in b.vtables.items():
        if len(slots) < 3:
            kind = 'drawable'
        else:
            kind = 'private base' if v in private else 'entity'
        d = slots[0]
        evidence = {}
        if kind != 'private base':
            called = [dtor_of[t] for t in b.calls(d) if t in dtor_of and t != d]
            stored = sorted((min(r for r in b.refs[x] if b.owner(r) == d), x)
                            for x in b.vtables if d in users[x])
            after = [x for _, x in stored if x != v]
            # An inlined parent may itself call the grandparent, so it comes first.
            if after:
                evidence['inlined'] = after[0]
            elif called:
                evidence['destructor'] = called[-1]
            own = [f for f in ctors[v] if ctor_of[f] == {v}]
            via = {next(iter(ctor_of[t])) for f in own for t in b.calls(f)[:1]
                   if len(ctor_of.get(t, ())) == 1 and t != f} - {v}
            if len(via) == 1:
                evidence['constructor'] = via.pop()
        evidence = {k: root if p in private else p for k, p in evidence.items()}
        parents = set(evidence.values())
        got = collections.Counter()
        for f in ctors[v]:
            if ctor_of[f] == {v}:
                got += sizes.get(f, collections.Counter())
        out[v] = dict(kind=kind, slots=slots, file=bisect.bisect_right(groups, min(b.refs[v])),
                      parent=parents.pop() if len(parents) == 1 else None, evidence=evidence,
                      conflict=len(set(evidence.values())) > 1, sizes=sorted(got), ctors=sorted(ctors[v]))
    # A class that adds no destructor code has it inlined, so a child's destructor
    # skips to the grandparent. The constructor then names the closer parent.
    for v, c in out.items():
        near, far = c['evidence'].get('constructor'), c['evidence'].get('destructor', c['evidence'].get('inlined'))
        if c['conflict'] and near and out[near]['parent'] == far:
            c['parent'], c['conflict'] = near, False
    if root in out:
        out[root]['kind'] = 'entity'
    # A class whose virtuals are all inline gets a table in every file that uses
    # it. Such a copy is never constructed: its children call the constructor
    # that stores another file's table.
    for v, c in out.items():
        kids = [k for k, d in out.items() if v in d['evidence'].values()]
        if c['ctors'] or not kids or c['kind'] != 'entity':
            continue
        used = [{q for f in out[k]['ctors'] for t in b.calls(f) for q in ctor_of.get(t, ())
                 if q != v and out[q]['parent'] == c['parent'] and out[q]['file'] != c['file']}
                for k in kids]
        same = set.intersection(*used)
        if len(same) == 1:
            c['copy_of'] = same.pop()
            for k in kids:
                out[k]['parent'], out[k]['conflict'] = v, False
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--check', metavar='BUILD')
    args = ap.parse_args()
    names, pal = cr.pal_names(), cr.Build('pal')
    alloc = next(a for a, n in names.items() if n == 'AllocateFromHeap')
    db = classes(pal, alloc)
    if args.json:
        hexed = lambda x: f'{x:08X}' if isinstance(x, int) and x > 0xFFFF else x
        print(json.dumps({hexed(v): {k: [hexed(i) for i in x] if isinstance(x, (list, tuple)) else
                                     {i: hexed(j) for i, j in x.items()} if isinstance(x, dict) else hexed(x)
                                     for k, x in c.items()} for v, c in db.items()}, indent=1))
        return
    if args.check:
        o = cr.Build(args.check)
        fwd, vt = cr.pair(pal, o)
        other = classes(o, fwd[alloc])
        both = [v for v in db if vt.get(v) in other]
        bad = 0
        for v in both:
            a, b = db[v], other[vt[v]]
            if a['parent'] and b['parent'] and vt.get(a['parent']) != b['parent']:
                bad += 1
                print(f"{v:08X}: parent {a['parent']:08X}, {args.check} says {b['parent']:08X}")
            if a['sizes'] and b['sizes'] and a['sizes'] != b['sizes']:
                bad += 1
                print(f"{v:08X}: size {[hex(x) for x in a['sizes']]}, {args.check} says {[hex(x) for x in b['sizes']]}")
        print(f'{len(both)} of {len(db)} classes paired, {bad} disagreements')
        return
    kids = collections.defaultdict(list)
    for v, c in db.items():
        if c['kind'] != 'private base':
            kids[c['parent']].append(v)

    def show(v, depth):
        c = db[v]
        base = db[c['parent']]['slots'] if c['parent'] else ()
        slots = ' '.join(('=' if i < len(base) and base[i] == s else '') + names.get(s, f'{s:08X}')
                         for i, s in enumerate(c['slots']) if not (i < len(base) and base[i] == s and i in (1, 2)))
        if c.get('copy_of'):
            slots = f"(copy of {c['copy_of']:08X}) " + slots
        size = ','.join(f'{s:#x}' for s in c['sizes']) or '?'
        print(f"{'  ' * depth}{v:08X} file {c['file']:2} size {size:7} [{'+'.join(c['evidence']) or 'no parent found'}] {slots}")
        for k in sorted(kids[v]):
            show(k, depth + 1)
    for v in sorted(kids[None]):
        show(v, 0)
    for v, c in db.items():
        if c['conflict']:
            print(f'conflict {v:08X}:', {k: f'{p:08X}' for k, p in c['evidence'].items()})
    n = collections.Counter(c['kind'] for c in db.values())
    print(f"{len(db)} vtables: {dict(n)}; {sum(bool(c['parent']) for c in db.values())} with a parent, "
          f"{sum(bool(c['sizes']) for c in db.values())} with a size")


if __name__ == '__main__':
    main()
