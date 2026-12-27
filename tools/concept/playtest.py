"""Pack foreground pieces into a private SLES-01090 EGGS-1 test room."""

from factory import OUT, Image, json
import struct, sys
from statistics import median

root = OUT.parents[1]
sys.path.insert(0, str(root / "tools/level_editor"))
from stage import parse_layers, parse_header100

data = root / "disks/unpacked/sles-01090/levels/14_EGGS/stage1_map"
files = {int(p.name[:3]): p.read_bytes() for p in data.glob("*.bin")}
layers = parse_layers(files[201], files[200])
header = parse_header100(files[100])
test = OUT / "playtest"
mod = test / "mods/egg-ledges"
for folder in ("tiles", "stages"):
    (mod / folder).mkdir(parents=True, exist_ok=True)
sheet = next((OUT / "disc/assets/tiles").glob("EGGS-1 9D0351DE.png"))
atlas = Image.open(sheet).convert("RGBA")
slots = {}
for layer in layers:
    for (v,) in struct.iter_unpack("<H", layer["tiles"]):
        tile = v & 4095
        if tile and tile not in slots:
            slots[tile] = (len(slots), layer["index"])
# Reserve the parallax art. Only reuse opaque-format foreground slots.
pool = []
for tile, (slot, layer) in slots.items():
    if layer >= 8 and tile <= header["tiles_8bpp"]:
        pos = slot % 16 * 16, slot // 16 * 16
        atlas.paste((0, 0, 0, 0), (*pos, pos[0] + 16, pos[1] + 16))
        pool.append((tile, pos))
scene = Image.new("RGBA", (32 * 16, 22 * 16))
ground = [[0] * 32 for _ in range(22)]
placements = []


def place(name, x, y, start, end, search):
    im = Image.open(OUT / (OUT / f"ledge-{name}.txt").read_text() / "game.png").convert(
        "RGBA"
    )
    scene.alpha_composite(im, (x * 16, y * 16))
    im.save(test / f"{name}.png")
    heights = []
    for col in range(start, end):
        heights_at_x = []
        for px in range(col * 16, (col + 1) * 16):
            for py in range(search):
                if im.getpixel((px, py))[3] > 160:
                    heights_at_x.append(py)
                    break
        if not heights_at_x:
            raise ValueError((name, col))
        h = int(median(heights_at_x)) + 2
        ground[y + h // 16][x + col] = 2 + h % 16
        heights.append(h)
    placements.append(
        dict(name=name, x=x * 16, y=y * 16, first_column=start, heights=heights)
    )


place("rim", 2, 12, 0, 27, 23)
place("shelf", 13, 8, 0, 5, 25)
place("shelf", 20, 4, 0, 5, 25)
place("vent", 22, 15, 1, 4, 26)
scene.save(test / "layout.png")
# Fit one shared foreground palette before the engine packs each tile.
scene = scene.quantize(colors=96, method=Image.Quantize.FASTOCTREE).convert("RGBA")
(test / "platforms.json").write_text(json.dumps(placements, indent=2))
lines = ["stage EGGS 1", "start 7 38"]


def row(cmd, values):
    lines.append(cmd + " : " + " ".join(format(v, "x") for v in values))


for l in layers[8:]:
    for y in range(l["h"]):
        row(f"tiles {l['index']} 0 {y}", [0] * min(l["w"], 64))
for i in range(len(files[501]) // 24):
    lines.append(f"remove {i}")
used = 0
for y in range(22):
    cells = []
    for x in range(32):
        tile = scene.crop((x * 16, y * 16, x * 16 + 16, y * 16 + 16))
        if tile.getchannel("A").getextrema()[1] < 128:
            cells.append(0)
            continue
        n, pos = pool[used]
        used += 1
        tile.putalpha(tile.getchannel("A").point(lambda a: 255 if a >= 128 else 0))
        atlas.paste(tile, pos)
        cells.append(n)
    row(f'tiles 8 0 {y+31-layers[8]["y"]}', cells)
    row(f"kinds 0 {y+31}", [0x65] + ground[y][1:31] + [0x65])
row("kinds 1 53", [0x5B] * 30)
atlas.save(mod / "tiles" / sheet.name)
(mod / "stages/EGGS-1.txt").write_text("\n".join(lines) + "\n")
print(used, len(pool), placements)
