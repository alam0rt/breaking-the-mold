"""Pack a private moon room using SNOW-1's 1/4 and 1/2 speed tile layers."""

from moon import MOON, OUT
from PIL import Image, ImageOps
import json, struct, sys
from statistics import median

root = OUT.parents[1]
sys.path.insert(0, str(root / "tools/level_editor"))
from stage import parse_layers

level = root / "disks/unpacked/sles-01090/levels/07_SNOW"
files = {int(p.name[:3]): p.read_bytes() for p in (level / "stage1_map").glob("*.bin")}
layers = parse_layers(files[201], files[200])
palettes = (level / "stage1_tileset/301_tile_palettes.bin").read_bytes()
sheet = OUT / "disc/assets/tiles/SNOW-1 AB8C878A.png"
with Image.open(sheet) as original:
    atlas = Image.new("RGBA", original.size)
slots = {}
for layer in layers:
    for (cell,) in struct.iter_unpack("<H", layer["tiles"]):
        tile = cell & 4095
        if tile:
            slots.setdefault(tile, len(slots))
assert len(slots) == 1335
mod = MOON / "mods/moonrise"
for folder in ("tiles", "stages"):
    (mod / folder).mkdir(exist_ok=True, parents=True)
lines = ["stage SNOW 1", "start 12 26"]


def row(command, values):
    lines.append(command + " : " + " ".join(format(v, "x") for v in values))


used_slots = set()


def pack(index, source, palette):
    layer = layers[index]
    w, h = source.size
    assert w % 16 == h % 16 == 0 and w <= layer["w"] * 16 and h <= layer["h"] * 16
    source.save(MOON / f"layer-{index}.png")
    image = source.convert("RGBA")
    image.putalpha(image.getchannel("A").point(lambda a: 255 if a >= 128 else 0))
    image = image.quantize(colors=200, method=Image.Quantize.FASTOCTREE).convert("RGBA")
    pool = [t for t in slots if palettes[t - 1] == palette and t not in used_slots]
    unique = {}
    for y in range(layer["h"]):
        cells = []
        for x in range(w // 16):
            patch = image.crop((x * 16, y * 16, x * 16 + 16, y * 16 + 16))
            if not patch.getbbox():
                cells.append(0)
                continue
            key = patch.tobytes()
            if key not in unique:
                if len(unique) >= len(pool):
                    raise ValueError(f"Layer {index} exceeded {len(pool)} slots")
                n = pool[len(unique)]
                used_slots.add(n)
                unique[key] = n
                pos = slots[n]
                atlas.paste(patch, (pos % 16 * 16, pos // 16 * 16))
            cells.append(unique[key])
        if index in (4, 5):
            cells.extend([0] * 40)
        row(f"tiles {index} 0 {y}", cells)
    print(index, len(unique), "of", len(pool))


def art(name):
    return Image.open(MOON / name / "game.png").convert("RGBA")


def haze(im, shadow, light):
    toned = ImageOps.colorize(im.convert("L"), shadow, light)
    toned.putalpha(im.getchannel("A"))
    return toned


def finish(overlay=False):
    for i in ((3,) if overlay else (3, 5)):
        for y in range(layers[i]["h"]):
            row(f"tiles {i} 0 {y}", [0] * min(layers[i]["w"], 70))
    for i in range(len(files[501]) // 24):
        lines.append(f"remove {i}")
    for y in range(38):
        row(f"kinds 8 {y}", [0x65] + ground[y] + [0x65])
    atlas.save(mod / "tiles" / sheet.name)
    (mod / "stages/SNOW-1.txt").write_text("\n".join(lines) + "\n")
    (MOON / "collision.json").write_text(json.dumps(ground))


def walk(x0, x1, guess, radius=6):
    """Fit a collision height in each tile column to the visible walking lip."""
    alpha = front.getchannel("A")
    for x in range(x0, x1):
        top = guess(x) if callable(guess) else guess
        heights = []
        for u in range(x * 16, (x + 1) * 16):
            for v in range(top - radius, top + radius + 1):
                if alpha.getpixel((u, v)) >= 128:
                    heights.append(v)
                    break
        if not heights:
            raise ValueError(f"No lip at {x}, {top}")
        height = int(median(heights)) + 2
        ground[9 + height // 16][x - 1] = 2 + height % 16


def resize(im, width):
    return im.resize(
        (width, round(im.height * width / im.width)), Image.Resampling.LANCZOS
    )


front = Image.new("RGBA", (48 * 16, 29 * 16))
ground = [[0] * 46 for _ in range(38)]
ground[36] = [0x5B] * 46
far = Image.new("RGBA", (31 * 16, 34 * 16))
mid = Image.new("RGBA", (28 * 16, 29 * 16))


def route(start, heights):
    for x, h in enumerate(heights, start):
        ground[9 + h // 16][x - 1] = 2 + h % 16


def compose(sky):
    # Use the whole carved mesh as one level piece. Match each route to its rim.
    block = art("citadel")
    front.alpha_composite(block, (16, 64))
    route(
        1,
        [
            64 + y
            for y in [
                266,
                265,
                269,
                272,
                272,
                272,
                268,
                262,
                257,
                251,
                252,
                257,
                264,
                266,
                261,
                255,
                249,
                248,
                248,
                251,
                252,
                253,
                252,
                252,
                250,
                246,
                240,
                237,
            ]
        ],
    )
    route(
        3,
        [
            64 + y
            for y in [
                235,
                227,
                220,
                214,
                209,
                205,
                202,
                201,
                202,
                202,
                204,
                204,
                203,
                201,
                198,
                196,
                195,
                193,
                190,
                185,
                180,
                174,
            ]
        ],
    )
    route(
        1,
        [
            64 + y
            for y in [
                134,
                133,
                133,
                132,
                131,
                130,
                131,
                133,
                134,
                132,
                131,
                130,
                128,
                129,
                133,
                137,
                142,
                150,
                158,
                167,
            ]
        ],
    )
    route(21, [64 + v for v in (109, 105, 104, 106)])
    route(18, [135, 134])
    route(20, [83, 82])
    route(7, [67, 66, 66, 66, 67])
    # Continue the lower path out along an eroded causeway.
    extension = resize(art("causeway"), 304)
    front.alpha_composite(extension, (440, 291))
    walk(29, 46, 14 + 291, 14)
    # A second path reaches the hanging island above the causeway.
    front.alpha_composite(art("step"), (496, 226))
    walk(31, 35, 232, 6)
    front.alpha_composite(art("islet"), (592, 159))
    walk(37, 43, 167, 8)
    # Thin distant silhouettes and larger intermediate forms move independently.
    for x, y, w in [(12, 108, 58), (300, 114, 61), (394, 121, 54)]:
        far.alpha_composite(
            resize(haze(art("needles"), "#172247", "#445486"), w), (x, y)
        )
    for x, y, w, n in [
        (0, 144, 93, "tower"),
        (94, 174, 180, "reef"),
        (283, 149, 113, "tower"),
    ]:
        mid.alpha_composite(resize(haze(art(n), "#0a0c25", "#45345c"), w), (x, y))
    pack(0, art(sky), 2)
    pack(1, far, 3)
    pack(2, mid, 1)
    pack(4, front, 0)
    finish()


if __name__ == "__main__":
    compose(sys.argv[1] if len(sys.argv) > 1 else "eclipse")
