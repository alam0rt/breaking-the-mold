"""Build a numbered contact sheet of the original scans."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageOps
import sys

files = sorted(Path(sys.argv[1]).rglob("IMG_*.JPG"))
sheet = Image.new("RGB", (7 * 176, ((len(files) + 6) // 7) * 136), "#252525")
draw = ImageDraw.Draw(sheet)
for i, p in enumerate(files):
    x, y = i % 7 * 176, i // 7 * 136
    with Image.open(p) as im:
        im.draft("RGB", (170, 114))
        thumb = ImageOps.exif_transpose(im)
        thumb.thumbnail((170, 114))
        sheet.paste(thumb, (x, y))
    draw.text((x, y + 114), p.stem, fill="white")
sheet.save(sys.argv[2], quality=90)
