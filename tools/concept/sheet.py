"""Lay out a review board from finished factory runs, without rerendering."""

from PIL import Image, ImageDraw, ImageFont, ImageOps
from audition import jobs, OUT
from pathlib import Path
import shutil

review = OUT / "review"
review.mkdir(exist_ok=True)
paper = "#181b1b"
ink = "#eee9dc"
copper = "#f4ab78"
board = Image.new("RGB", (1440, 1560), paper)
draw = ImageDraw.Draw(board)


def label(x, y, s, size, color=ink):
    draw.text((x, y), s, font=ImageFont.load_default(size=size), fill=color)


label(30, 20, "Clayworks    /    01", 33)
label(1004, 33, "CONCEPT     /     GAME SIZE     /     MATERIAL", 16, copper)
cards = []
for i, (scan, title, crop, ref, subject) in enumerate(jobs):
    key = OUT / f"review-{scan}.txt"
    if not key.exists():
        continue
    path = OUT / key.read_text().strip()
    code = ("B" if ref else "S") + str(i % 4 + 1)
    x = 28 + 700 * (i % 2)
    y = 86 + 360 * (i // 2)
    draw.rounded_rectangle((x, y, x + 682, y + 342), radius=12, fill="#262a29")
    label(x + 18, y + 12, code, 24, copper)
    label(x + 79, y + 12, title, 24)
    label(x + 552, y + 18, "IMG_" + str(scan), 15, "#c1beb1")

    def place(name, box, nearest=False):
        image = Image.open(path / name).convert("RGBA")
        left, top, w, h = box
        image = ImageOps.contain(
            image,
            (w, h),
            method=Image.Resampling.NEAREST if nearest else Image.Resampling.LANCZOS,
        )
        board.paste(
            image,
            (x + left + (w - image.width) // 2, y + top + (h - image.height) // 2),
            image,
        )

    place("1.png", (18, 55, 236, 177))
    place("2.png", (19, 245, 110, 80))
    label(x + 140, y + 263, "Lighting", 14)
    label(x + 140, y + 282, "reference", 14)
    if ref:
        place("game.png", (272, 48, 390, 286))
    else:
        draw.rounded_rectangle(
            (x + 270, y + 50, x + 665, y + 329), radius=6, fill="#84837b"
        )
        place("game.png", (272, 50, 390, 280), True)
    for name, target in [
        ("1.png", "sketch"),
        ("2.png", "reference"),
        ("game.png", "game"),
        ("master.png" if ref else "cutout.png", "detail"),
    ]:
        shutil.copyfile(path / name, review / f"{code}-{target}.png")
    shutil.copyfile(path / "recipe.json", review / f"{code}.json")
    cards.append(
        f"""<article id="{code}"><h2><b>{code}</b> {title} <small>IMG_{scan}</small></h2>
 <div class="images"><div><img src="{code}-sketch.png"><img class="ref" src="{code}-reference.png" title="Lighting reference"></div>
 <a href="{code}-detail.png" target="_blank"><img class="render" src="{code}-game.png"></a></div>
 <footer><select aria-label="{code} decision"><option>Undecided</option><option>Keep</option><option>Adjust</option><option>Reject</option></select>
 <input aria-label="{code} notes" placeholder="Colour, shape, texture…"><a href="{code}-game.png" download>PNG</a><a href="{code}.json">Recipe</a></footer></article>"""
    )
label(
    34,
    1532,
    "B   BACKDROPS       /       S   SPRITES                    Reference images at lower left. Sprites shown on grey.",
    15,
)
board.save(review / "sheet.png")
template = Path(__file__).with_name("review.html").read_text()
(review / "index.html").write_text(template.replace("<!--cards-->", "".join(cards)))
print(len(cards), "finished")
