#!/usr/bin/env python3
"""Pack every sprite animation in GAME.BLB into picture sheets and a list, for index.html to show.

usage: tools/anim_browser/build.py [--blb FILE] [--out DIR]

Writes DIR/index.html, DIR/anims.json (one animation per line) and DIR/sheet-NN.webp.
The page fetches its data, so look at it through a web server: python3 -m http.server -d DIR

A sprite id can hold different pictures in different levels. Each distinct one is a variant here.
"""
import argparse, collections, csv, json, shutil, struct, sys
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools/level_editor"))
from blb import Blb  # noqa: E402

SIDE = 2048
# The game's own level names are cut to 20 letters; these are the ones that lost some.
FULL = {"FINN": "The Amazing Drivey Finn", "FOOD": "Skullmonkey Brand Hot Dogs", "RUNN": "The Incredible Drivey Runn",
        "BRG1": "Elevated Structure of Terror", "CSTL": "Castle De Los Muertos"}
KINDS = [  # the first that fits, by the start of the name
    ("Klaymen", "SQ_KLAY SQ_SUB_"), ("Bosses", "SQ_BOSS SQ_WIZARD"),
    ("Skullmonkeys", "SQ_SKULL"), ("Ynts", "SQ_YNT"), ("Other creatures", "SQ_BAD_DOG SQ_SMALL_BIRD"),
    ("Platforms", "SQ_SHUTTLE SQ_CHAIN"), ("Menu", "SQ_OPTION SQ_CURSOR SQ_LOADING"),
    ("Projectiles", "SQ_PROJECTILE SQ_ELECTRO SQ_MINE"),
    ("Effects", "SQ_FX SQ_FLARE SQ_SMALL_EXPLODE SQ_GUN_SMOKE"),
    ("Scenery", "SQ_FLUFF SQ_POLY SQ_TILE"), ("Objects", "SQ_")]


def catalogue(name):
    with open(ROOT / "docs/analysis/asset-identification" / name) as f:
        return {int(r["id_hex"], 16): r for r in csv.DictReader(f) if r["name"]}


def kind(name):
    for k, starts in KINDS:
        if name and name.startswith(tuple(starts.split())):
            return k
    return "Unnamed"


def sprites(blb):
    """{sprite id: {bytes: [places it is stored]}}"""
    out = collections.defaultdict(dict)
    for lv in blb.levels:
        segs = [(lv.id, blb.shared_segment(lv))]
        for s in range(lv.stage_count):
            segs += [(f"{lv.id}:{s}", blb.tileset_segment(lv, s)), (f"{lv.id}:{s}", blb.map_segment(lv, s))]
        for place, seg in segs:
            c = seg.get(600)
            for i in range(struct.unpack_from("<I", c, 0)[0] if c else 0):
                sid, size, off = struct.unpack_from("<III", c, 4 + i * 12)
                places = out[sid].setdefault(bytes(c[off:off + size]), [])
                if place not in places:
                    places.append(place)
    return out


def picture(d, at, w, h, colours):
    """One frame. at: a count, that many u16 runs (15: new line, 14-8: skip, 7-0: copy), then the dots."""
    n = struct.unpack_from("<H", d, at)[0]
    src = at + 2 + n * 2
    dots = bytearray(w * h)
    x = y = 0
    for run in struct.unpack_from(f"<{n}H", d, at + 2):
        if run & 0x8000:
            x, y = 0, y + 1
        x += run >> 8 & 0x7F
        c = run & 0xFF
        if c:
            assert y < h and src + c <= len(d), "run leaves the frame"
            seen = min(c, w - x)  # the last line of some large frames is a dot or two too long
            dots[y * w + x:y * w + x + seen] = d[src:src + seen]
        x += c
        src += c
    return Image.frombytes("RGBA", (w, h), b"".join([colours[i] for i in dots]))


class Sheets:
    """Rows of frames, left to right."""
    def __init__(self):
        self.done = []
        self.new()

    def new(self):
        self.im = Image.new("RGBA", (SIDE, SIDE))
        self.x = self.y = self.row = 0
        self.seen = {}

    def close(self):
        self.done.append(self.im.crop((0, 0, SIDE, self.y + self.row)))
        self.new()

    def room(self, ims):
        """Whether all these would fit on this sheet."""
        x, y, row = self.x, self.y, self.row
        for im in ims:
            if x + im.width > SIDE:
                x, y, row = 0, y + row, 0
            x, row = x + im.width + 1, max(row, im.height + 1)
        return y + row <= SIDE

    def put(self, im):
        key = im.size, im.tobytes()
        if key not in self.seen:
            if self.x + im.width > SIDE:
                self.x, self.y, self.row = 0, self.y + self.row, 0
            if self.y + im.height > SIDE:
                self.close()
            self.im.paste(im, (self.x, self.y))
            self.seen[key] = len(self.done), self.x, self.y
            self.x, self.row = self.x + im.width + 1, max(self.row, im.height + 1)
        return self.seen[key]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--blb", default=ROOT / "disks/blb/sles-01090.blb")
    ap.add_argument("--out", type=Path, default=ROOT / "output/anim_browser")
    a = ap.parse_args()
    blb = Blb.open(str(a.blb))
    names, events = catalogue("cracked_names.csv"), catalogue("frame_event_names.csv")
    called = lambda i: (events.get(i) or names.get(i) or {}).get("name", f"{i:#010x}")
    order = [k for k, _ in KINDS] + ["Unnamed"]
    name = lambda i: names.get(i, {}).get("name", "")
    # Sprites that belong together each hold the whole set of animations, so the same one turns up under
    # several sprite ids. Collect by what it is: its id, its frames and their pictures.
    found = collections.defaultdict(dict)  # {animation id: {frames: [places, sprite ids]}}
    for sid, versions in sprites(blb).items():
        for d, places in versions.items():
            count, meta, dots, pal = struct.unpack_from("<HHII", d, 0)
            colours = [bytes(4)]
            for c in struct.unpack_from("<256H", d, pal)[1:]:
                colours.append(bytes([(c >> s & 31) * 255 // 31 for s in (0, 5, 10)] + [255]))
            for n in range(count):
                aid, nf, first = struct.unpack_from("<IHH", d, 12 + n * 12)
                recs = [struct.unpack_from("<IH2h2H4h3H2I", d, meta + first + k * 36) for k in range(nf)]
                ims = [picture(d, dots + r[14], r[4], r[5], colours) if r[4] and r[5] else None for r in recs]
                key = tuple((r[:8], im and im.tobytes()) for r, im in zip(recs, ims))
                ps, ids, _ = found[aid].setdefault(key, ([], [], (recs, ims)))
                ps += [p for p in places if p not in ps]
                ids += [sid] if sid not in ids else []
    sheets, rows, frames = Sheets(), [], 0
    for aid in sorted(found, key=lambda i: (order.index(kind(name(i))), name(i), i)):
        for v, (places, ids, (recs, ims)) in enumerate(found[aid].values()):
            if not sheets.room([i for i in ims if i]):
                sheets.close()
            out = []
            for r, im in zip(recs, ims):
                s = sheets.put(im) if im else (0, 0, 0)
                # sheet, x, y, w, h, origin x, origin y, ticks, moves x, moves y, event
                out.append([*s, r[4], r[5], r[2], r[3], r[1], r[6], r[7], called(r[0]) if r[0] else 0])
            frames += len(out)
            rows.append({"id": f"{aid:08x}", "name": name(aid), "sure": names.get(aid, {}).get("status") == "verified",
                         "kind": kind(name(aid)), "variant": v + 1, "variants": len(found[aid]), "places": places,
                         "sprites": [called(i) for i in ids if i != aid], "frames": out})
    sheets.close()
    a.out.mkdir(parents=True, exist_ok=True)
    for old in a.out.glob("sheet-*.webp"):
        old.unlink()
    for i, im in enumerate(sheets.done):
        im.save(a.out / f"sheet-{i:02}.webp", lossless=True, quality=80, method=4)
    levels = [{"level": lv.id, "title": FULL.get(lv.id, lv.name)} for lv in blb.levels]
    (a.out / "anims.json").write_text("[\n" + ",\n".join(json.dumps(r, separators=(",", ":")) for r in levels + rows) + "\n]\n")
    if (HERE / "index.html").exists():
        shutil.copy(HERE / "index.html", a.out)
    size = sum(f.stat().st_size for f in a.out.iterdir())
    print(f"{len(found)} animations, {len(rows)} with variants, {frames} frames, {len(sheets.done)} sheets, {size / 1e6:.1f} MB -> {a.out}")


if __name__ == "__main__":
    main()
