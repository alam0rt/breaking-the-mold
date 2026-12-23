#!/usr/bin/env python3
"""Rank repeated R3000 instruction runs in the PAL game, not the SDK.

Run from the repo root. Examples:
  python3 tools/analysis/inline_candidates.py --asm
  python3 tools/analysis/inline_candidates.py --relax --length 8 --sites 0

TU numbers are zero-based, as in tu_boundaries. Exclude its known private
base-class tails. Preserve register aliasing, shift counts, field offsets,
branch displacements and callees. --relax additionally looks for variants
with changed literals, RAM references or field origins (same stride per
base register). These are hypotheses, not equivalent code. Even identical
bytes can be ABI idioms, macros, or hand-duplicated code rather than inlines.
"""
import argparse
from bisect import bisect_right
from collections import defaultdict
from math import log2

from event_handlers import load_functions
from tu_boundaries import TEXT, TEXT_END, find_groups, w


def decode(word):
    """(fixed bits, registers, optional parameter type/value), or a barrier."""
    op, rs, rt = word >> 26, word >> 21 & 31, word >> 16 & 31
    imm = word & 0xffff
    signed = imm - ((imm & 0x8000) << 1)
    param = None
    if op == 0:
        rd, fn = word >> 11 & 31, word & 63
        if fn in (8, 12, 13):  # jr (incl. returns), syscall, break
            return None
        key, regs = word & 0x7ff, (rs, rt, rd)
    elif op == 3:
        return word, (), None  # jal: target identity matters
    elif op in (1, 6, 7):
        key, regs = word & ~(31 << 21), (rs,)  # rt selects branch type
    elif op in (4, 5):
        key, regs = op << 26 | imm, (rs, rt)
    elif 8 <= op <= 15:
        key, regs = op << 26, (rs, rt)
        if op == 15 and 0x8000 <= imm <= 0x8020:
            param = ('ram-hi', imm)
        elif rs == 28 and op == 9:
            param = ('gp', signed)
        elif imm not in (0, 1, 0xffff):
            param = ('literal', imm)
        else:
            key |= imm
    elif 32 <= op <= 38 or op in (40, 41, 42, 43, 46):
        key, regs = op << 26, (rs, rt)
        param = ('gp' if rs == 28 else 'offset', signed)
    else:
        return None  # absolute jumps, coprocessor and unsupported instructions
    if 29 in regs or (31 in regs and not (op == 0 and word & 63 == 9)):
        return None  # stack frames, saves and restores (keep jalr ra,...)
    return key, regs, param


def signature(run, relax):
    # One bijection over the whole run; pin zero, gp and ra.
    names = {0: 0, 28: 1, 31: 2}
    params = {}
    origins = {}
    out = []
    for key, regs, param in run:
        for reg in regs:
            key = key << 5 | names.setdefault(reg, len(names))
        if relax and param:
            kind, value = param
            if kind == 'offset':
                param = (kind, value - origins.setdefault(regs[0], value))
            else:
                param = (kind, params.setdefault(param, len(params)))
        out.append((len(regs), key, param))
    return tuple(out)


def runs(starts, tails, funcs):
    """Do not join two functions, return delay slots or compiler tails."""
    for tu, (start, end) in enumerate(zip(starts, tails)):
        block = []
        skip_slot = False
        for pc in range(start, end, 4):
            word = w(pc)
            ins = None if skip_slot else decode(word)
            skip_slot = word >> 26 == 2 or word & 0xfc00003f == 8
            if block and (pc in funcs or ins is None):
                yield tu, pc - 4 * len(block), block
                block = []
            if ins is not None:
                block.append(ins)
        if block:
            yield tu, end - 4 * len(block), block


def dispatch(run):
    """Demote common GCC member-pointer lowering, not a source-level helper."""
    # Index an eight-byte vtable slot and fetch the pair at -8 and -4,
    # or sign-extend its adjustment conditional on the member index.
    ops = [ins[0] for ins in run]
    for j, op in enumerate(ops):
        if op == 3 << 6 and ops[j+1:j+4] == [33, 35 << 26, 35 << 26]:
            if run[j+2][2] == ('offset', -8) and run[j+3][2] == ('offset', -4):
                return True
        if op == 16 << 6 and j + 1 < len(ops) and ops[j+1] >> 26 == 6:
            if (16 << 6 | 3) in ops[j+2:j+5]:
                return True
    return False


def candidates(blocks, length, relax):
    """Seed with short windows; extend while *all* sites agree."""
    seeds = defaultdict(list)
    for tu, base, block in blocks:
        for i in range(len(block) - length + 1):
            window = block[i:i + length]
            if window[0] == (0, (0, 0, 0), None):
                continue  # leading nop
            if len({ins[0] for ins in window}) < 3:
                continue  # padding, unrolled copies and zero-fills
            seeds[signature(window, relax)].append((tu, base + 4 * i, block, i))
    for sites in seeds.values():
        tus = frozenset(s[0] for s in sites)
        if len(tus) < 2:
            continue
        n = length
        while n < 32:
            keys = set()
            for _, _, block, i in sites:
                if i + n >= len(block):
                    break
                keys.add(signature(block[i:i + n + 1], relax))
                if len(keys) > 1:
                    break
            else:
                n += 1
                continue
            break
        if relax and len({signature(b[i:i + n], False) for _, _, b, i in sites}) == 1:
            continue  # already covered by the strict pass
        # Prefer reach across files over repetition inside a single file.
        _, _, block, i = sites[0]
        run = block[i:i + n]
        useful = sum(ins != (0, (0, 0, 0), None) for ins in run)
        score = useful * len(tus) * log2(1 + len(sites))
        if dispatch(run):
            score *= 0.1
        yield score, n, tus, [pc for _, pc, _, _ in sites]


def ranked(blocks, args):
    covered = set()
    for score, n, tus, pcs in sorted(candidates(blocks, args.length, args.relax),
                                     key=lambda row: -row[0]):
        words = {pc + 4 * j for pc in pcs for j in range(n)}
        if len(words & covered) * 2 >= len(words):
            continue  # avoid reporting the same run shifted by a word
        covered.update(words)
        yield n, tus, pcs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--length', type=int, default=6, help='seed words (4..32, default 6)')
    ap.add_argument('--top', type=int, default=12, help='number of ranked forms')
    ap.add_argument('--sites', type=int, default=4, help='example PCs per form (0: all)')
    ap.add_argument('--relax', action='store_true', help='show speculative parameterized forms only')
    ap.add_argument('--asm', action='store_true', help='disassemble the first example of each form')
    args = ap.parse_args()
    if not 4 <= args.length <= 32 or args.top < 1 or args.sites < 0:
        ap.error('expected length 4..32, positive top and nonnegative sites')
    if args.asm:
        from rabbitizer import Instruction
    groups = find_groups()
    starts = [TEXT] + [end for _, _, _, end in groups if end < TEXT_END]
    tails = [first for first, _, _, _ in groups]
    if len(tails) < len(starts):
        tails.append(TEXT_END)
    funcs = load_functions()
    labels = sorted(set(funcs) | set(starts))
    print('TU starts:', ' '.join(f'{i}:{pc:08X}' for i, pc in enumerate(starts)))
    print('Speculative variants' if args.relax else 'Verified repeats (bytes or register renaming only)')
    footprints = []
    for rank, (n, tus, pcs) in enumerate(ranked(runs(starts, tails, funcs), args), 1):
        cohort = ','.join(map(str, sorted(tus)))
        footprints.append(tus)
        variants = {tuple(w(pc + 4 * j) for j in range(n)) for pc in pcs}
        kind = 'parameterized' if args.relax else 'bytes' if len(variants) == 1 else 'registers'
        print(f'#{rank} {kind}: {n} words, {len(pcs)} sites, {len(variants)} encodings, TUs {cohort}')
        if args.relax:
            for j in range(n):
                values = {v[j] & 0xffff for v in variants}
                if len(values) > 1 and w(pcs[0] + 4 * j) >> 26:
                    sample = ' '.join(f'{v:04X}' for v in sorted(values)[:5])
                    print(f'  +0x{4*j:X}: {len(values)} immediates ({sample}{" ..." if len(values) > 5 else ""})')
        if args.sites:
            # One example per file before showing more from the same file.
            first = {}
            for pc in pcs:
                first.setdefault(bisect_right(starts, pc), pc)
            pcs = list(dict.fromkeys([*first.values(), *pcs]))[:args.sites]
        for pc in pcs:
            fn = labels[bisect_right(labels, pc) - 1]
            print(f'  {pc:08X} TU{bisect_right(starts, pc)-1} {funcs.get(fn, "TU start")}+0x{pc-fn:X}')
        if args.asm:
            for pc in range(pcs[0], pcs[0] + 4 * n, 4):
                word = w(pc)
                name = funcs.get(0x80000000 | ((word & 0x3ffffff) << 2)) if word >> 26 == 3 else None
                print(f'    {pc:08X}  {Instruction(word, pc)}' + (f'  # {name}' if name else ''))
        if rank == args.top:
            break
    print('Possible shared headers (TU overlap / union among displayed forms, not proof):')
    pairs = []
    for i, a in enumerate(footprints):
        for j in range(i):
            b = footprints[j]
            shared = a & b
            union = len(a | b)
            if len(shared) >= 3 and len(shared) / union >= 0.75:
                pairs.append((len(shared) / union, len(shared), union, j+1, i+1, shared))
    for _, count, union, i, j, shared in sorted(pairs, reverse=True)[:5]:
        print(f'  #{i} + #{j}: {count}/{union} TUs', ','.join(map(str, sorted(shared))))
    if not pairs:
        print('  No pairs with >=3 shared TUs and >=75% overlap.')


if __name__ == '__main__':
    main()
