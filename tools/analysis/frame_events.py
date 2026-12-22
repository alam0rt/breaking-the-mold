#!/usr/bin/env python3
"""List every animation-frame callback id in GAME.BLB with the sprite, animation and frame that fires it.

A frame's callback_id (frame metadata +0x00, docs/systems/sprites.md) is a calcHash: either a sound to
play or an event sent to the entity. The owning sprite is direct evidence for what the id means.

usage: tools/analysis/frame_events.py [blb] [--ids 0x40e9a362,...]
"""
import argparse, collections, csv, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/level_editor"))
from blb import Blb  # noqa: E402


def names():
    out = {}
    for f in ("frame_event_names.csv", "cracked_names.csv"):
        with open(ROOT / "docs/analysis/asset-identification" / f) as fh:
            out.update({int(r["id_hex"], 16): r["name"] for r in csv.DictReader(fh) if r["name"]})
    return out


def events(path):
    """{callback_id: {(sprite, anim_id, frame, frame_count): set(levels)}}"""
    blb = Blb.open(path)
    out = collections.defaultdict(lambda: collections.defaultdict(set))
    for lv in blb.levels:
        segs = [blb.shared_segment(lv)]
        for s in range(lv.stage_count):
            segs += [blb.tileset_segment(lv, s), blb.map_segment(lv, s)]
        for seg in segs:
            c = seg.get(600)
            if not c:
                continue
            for i in range(struct.unpack_from("<I", c, 0)[0]):
                sid, _size, off = struct.unpack_from("<III", c, 4 + i * 12)
                nanim, meta = struct.unpack_from("<HH", c, off)
                for a in range(nanim):
                    # `first` is a byte offset into the frame table, not a frame index
                    aid, nf, first = struct.unpack_from("<IHH", c, off + 12 + a * 12)
                    for k in range(nf):
                        cb = struct.unpack_from("<I", c, off + meta + first + k * 36)[0]
                        if cb:
                            out[cb][(sid, aid, k, nf)].add(lv.id)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("blb", nargs="?", default=str(ROOT / "disks/blb/sles-01090.blb"))
    ap.add_argument("--ids", help="only these callback ids (comma separated hex)")
    a = ap.parse_args()
    nm = names()
    want = {int(x, 16) for x in a.ids.split(",")} if a.ids else None
    for cb, uses in sorted(events(a.blb).items()):
        if want and cb not in want:
            continue
        print(f"{cb:#010x} {nm.get(cb, '?')}")
        for (sid, aid, k, nf), lvs in sorted(uses.items()):
            anim = "" if aid == sid else f" anim {nm.get(aid, hex(aid))}"
            print(f"    {nm.get(sid, hex(sid))}{anim} frame {k}/{nf} ({len(lvs)} levels)")


if __name__ == "__main__":
    main()
