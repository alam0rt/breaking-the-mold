"""Build an isolated own-files mod from the port's SLES-01090 export."""

from pathlib import Path
import struct
from PIL import Image

root = Path(__file__).resolve().parents[2]
out = root / "output/concept"
src = out / "disc/assets"
dest = out / "proof/mods/silhouettes"
levels = root / "disks/unpacked/sles-01090/levels"


def first_layer(sheet):
    # own_tiles.c packs tiles in order of first use, beginning with the far layer.
    code, stage = sheet.name.split()[0].split("-")
    folder = next(levels.glob("??_" + code)) / f"stage{stage}_map"
    data = (folder / "200_tilemaps.bin").read_bytes()
    size, offset = struct.unpack_from("<II", data, 8)
    return len(
        {v[0] & 4095 for v in struct.iter_unpack("<H", data[offset : offset + size])}
        - {0}
    )


def build():
    if not (src / "sprites").exists():
        raise SystemExit("Run the port export first")
    for p in src.rglob("*.png"):
        target = dest / p.relative_to(src)
        target.parent.mkdir(exist_ok=True, parents=True)
        with Image.open(p) as source:
            im = source.convert("RGBA")
        flat = Image.new("RGBA", im.size, (16, 16, 24, 255))
        flat.putalpha(im.getchannel("A"))
        if p.parent.name == "tiles":
            rows, cols = divmod(first_layer(p), im.width // 16)
            flat.paste(im.crop((0, 0, im.width, rows * 16)), (0, 0))
            if cols:
                flat.paste(
                    im.crop((0, rows * 16, cols * 16, rows * 16 + 16)), (0, rows * 16)
                )
        flat.save(target)


if __name__ == "__main__":
    build()
