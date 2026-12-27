"""Index the port gallery and show unique screen-sized layers."""

from pathlib import Path
from PIL import Image, ImageDraw
import json, hashlib

root = Path(__file__).resolve().parents[2]
gallery = root.parent / "evil-engine-new/build/asset-gallery"
out = root / "output/concept"
out.mkdir(exist_ok=True, parents=True)
items = json.JSONDecoder().raw_decode(
    (gallery / "index.js").read_text().split("assets=", 1)[1]
)[0]
layers = [x for x in items if x["k"] == "Layers"]
unique = {}
for layer in layers:
    p = gallery / layer["p"]
    if (layer["w"], layer["h"]) == (320, 256) and p.is_file():
        unique.setdefault(hashlib.sha256(p.read_bytes()).hexdigest(), layer)
(out / "layers.json").write_text(json.dumps(layers, indent=1))
print(len(layers), len(unique))
sheet = Image.new("RGB", (960, 120 * ((len(unique) + 7) // 8)), "#555555")
draw = ImageDraw.Draw(sheet)
for i, layer in enumerate(unique.values()):
    x, y = i % 8 * 120, i // 8 * 120
    im = Image.open(gallery / layer["p"]).convert("RGBA").resize((120, 96))
    sheet.paste(im, (x, y), im)
    draw.text((x, y + 96), layer["n"])
sheet.save(out / "references.png")
