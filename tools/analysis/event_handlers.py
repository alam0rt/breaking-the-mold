#!/usr/bin/env python3
"""Map each animation frame event to the code that uses it: event -> firing sprites -> functions.

Walks every function in the ROM along its branches, tracking registers that hold constants, and records
where an event id is compared (a handler reacting to it) or passed on (a seek label or loop frame). Following
the control flow matters: compilers share the `lui` half of a constant between the arms of a compare tree, so
pairing `lui`/`ori` by position gives false ids.

A function that both compares and passes an id is listed only as a handler. An id that reaches the code only
through a table in data is not found.

usage: tools/analysis/event_handlers.py [--event NAME|0xID] [--func REGEX]
       tools/analysis/event_handlers.py --header   # rewrite include/Game/anim_frame_events.h
"""
import argparse, bisect, collections, csv, re, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CSV = ROOT / "docs/analysis/asset-identification/frame_event_names.csv"
HEADER = ROOT / "include/Game/anim_frame_events.h"
ROM_BASE, CODE_START, CODE_END = 0x80010000, 0x80013000, 0x8009B000


def calc_hash(name):
    """calcHash (ScummVM Neverhood engine): xor of bits at a running shift."""
    h = shift = 0
    for ch in name.upper():
        if ch.isalpha():
            shift += ord(ch) - ord("A") + 1
        elif ch.isdigit():
            shift += ord(ch) - ord("0") + 6
        else:
            continue
        shift %= 32
        h ^= 1 << shift
    return h


def load_events():
    with open(CSV) as fh:
        return {int(r["id_hex"], 16): r for r in csv.DictReader(fh)}


def load_functions():
    funcs = {}
    for line in open(ROOT / "symbol_addrs.txt"):
        m = re.match(r"(\w+)\s*=\s*0x([0-9a-fA-F]+);", line)
        if m and CODE_START <= int(m[2], 16) < CODE_END:
            funcs.setdefault(int(m[2], 16), m[1])
    for f in (ROOT / "asm/nonmatchings").glob("**/*.s"):
        m = re.search(r"/\* \w+ (8\w{7}) ", f.read_text())
        if m:
            funcs.setdefault(int(m[1], 16), f.stem)
    return funcs


def sext(x):
    return x - 0x10000 if x & 0x8000 else x


def scan(words, funcs, wanted):
    """(compared, used): event id -> set of (function, pc)"""
    compared, used = collections.defaultdict(set), collections.defaultdict(set)

    def step(pc, regs, name):
        w = words[(pc - ROM_BASE) // 4]
        op, rs, rt, rd, im = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 0xFFFF
        r = dict(regs)

        def put(reg, val):
            if not reg:
                return
            if val is None:
                r.pop(reg, None)
                return
            r[reg] = val & 0xFFFFFFFF
            if r[reg] in wanted:
                used[r[reg]].add((name, pc))

        if op == 15:
            put(rt, im << 16)
        elif op in (8, 9, 13):
            base = 0 if rs == 0 else r.get(rs)
            put(rt, None if base is None else (base | im if op == 13 else base + sext(im)))
        elif op == 0:
            fn = w & 63
            if fn in (0x21, 0x25) and 0 in (rs, rt):
                put(rd, r.get(rs or rt))
            elif fn not in (8, 0x18, 0x19, 0x1A, 0x1B):
                put(rd, None)
        elif op in (10, 11, 12, 14) or 32 <= op <= 38:
            put(rt, None)
        if op in (4, 5):
            for reg in (rs, rt):
                if r.get(reg) in wanted:
                    compared[r[reg]].add((name, pc))
        return r

    starts = sorted(funcs)
    for start, end in zip(starts, starts[1:] + [CODE_END]):
        name, todo, seen = funcs[start], [(start, {})], set()
        while todo and len(seen) < 60000:
            pc, regs = todo.pop()
            key = (pc, tuple(sorted(regs.items())))
            if key in seen or not start <= pc < end:
                continue
            seen.add(key)
            w = words[(pc - ROM_BASE) // 4]
            op, fn = w >> 26, w & 63
            branch, jump, jal = op in (1, 4, 5, 6, 7), op == 2, op == 3
            jr, jalr = op == 0 and fn == 8, op == 0 and fn == 9
            out = step(pc, regs, name)
            if not (branch or jump or jal or jr or jalr):
                todo.append((pc + 4, out))
                continue
            if pc + 4 < end:
                out = step(pc + 4, out, name)  # delay slot
            if branch:
                todo.append((pc + 4 + sext(w & 0xFFFF) * 4, out))
                if not (op == 4 and w >> 16 & 0x3FF == 0):
                    todo.append((pc + 8, out))
            elif jump:
                todo.append(((w & 0x3FFFFFF) << 2 | 0x80000000, out))
            elif jal or jalr:  # only saved registers survive a call
                todo.append((pc + 8, {k: v for k, v in out.items() if 16 <= k <= 23 or k == 30}))
    return compared, used


def write_header(events):
    rows, unnamed = [], []
    for i, r in sorted(events.items(), key=lambda kv: (kv[1]["name"], kv[0])):
        use = r["example_uses_sprite_frame"].split(";")[0]
        if not r["name"]:
            unnamed.append(f"#define {f'FE_UNK_{i:08X}':<38} 0x{i:08X}u  /* {use} */")
            continue
        if calc_hash(r["name"]) != i:
            sys.exit(f"{r['name']} hashes to {calc_hash(r['name']):#010x}, not {i:#010x}")
        mark = "" if r["status"] == "verified" else "(candidate name) "
        macro = "FE_" + re.sub(r"\W", "_", r["name"])
        rows.append(f"#define {macro:<38} 0x{i:08X}u  /* {mark}{use} */")
    HEADER.write_text("""#ifndef ANIM_FRAME_EVENTS_H
#define ANIM_FRAME_EVENTS_H

/* Animation frame events. GENERATED by tools/analysis/event_handlers.py --header
 * from docs/analysis/asset-identification/frame_event_names.csv; do not edit.
 *
 * A frame's callback_id is the calcHash of a name. UpdateSpriteFrameData sends
 * it to the entity's event slot as (event 1, arg = id) when the frame is shown.
 * The same ids are labels to seek to: SetAnimationFrameCallback starts at the
 * frame carrying the id, SetAnimationLoopFrame loops back to it, and
 * SetAnimationSpriteCallback stops at it.
 *
 * Every named id below hashes back to its value. The comment is one sprite and
 * frame that fires it. */

""" + "\n".join(rows) + "\n\n/* Name not recovered. */\n" + "\n".join(unnamed) + "\n\n#endif /* ANIM_FRAME_EVENTS_H */\n")
    print(f"{HEADER.relative_to(ROOT)}: {len(rows)} named, {len(unnamed)} unnamed")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--event", help="only this event (name or hex id)")
    ap.add_argument("--func", help="only functions matching this regex")
    ap.add_argument("--header", action="store_true", help="rewrite include/Game/anim_frame_events.h")
    a = ap.parse_args()
    events = load_events()
    if a.header:
        return write_header(events)
    rom = (ROOT / "bin/SLES_010.90").read_bytes()[0x800:]
    words = struct.unpack(f"<{len(rom) // 4}I", rom[: len(rom) // 4 * 4])
    compared, used = scan(words, load_functions(), set(events) - {0})
    for i, r in sorted(events.items()):
        if a.event and a.event not in (r["name"], f"{i:#x}", f"0x{i:08x}", f"0x{i:08X}"):
            continue
        cmp_f = {n for n, _ in compared[i]}
        use_f = {n for n, _ in used[i]} - cmp_f
        if a.func:
            cmp_f = {n for n in cmp_f if re.search(a.func, n)}
            use_f = {n for n in use_f if re.search(a.func, n)}
            if not cmp_f | use_f:
                continue
        print(f"0x{i:08X} {r['name'] or '?'} [{r['status']}]")
        print(f"    fired by: {r['example_uses_sprite_frame'][:160]}")
        print(f"    handled:  {', '.join(sorted(cmp_f)) or '-'}")
        print(f"    seek/arg: {', '.join(sorted(use_f)) or '-'}")


if __name__ == "__main__":
    main()
