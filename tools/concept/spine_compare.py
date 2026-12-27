"""Prepare the three clay studies for the 81 x 71 platform slot."""

from spines import D, source, OUT, Image, ImageChops, ImageFilter, json
from PIL import ImageDraw, ImageFont
import time, uuid


def isolate(im):
    r, g, b = im.convert("RGB").split()
    excess = ImageChops.subtract(b, ImageChops.lighter(r, g))
    a = excess.point(lambda p: 255 - (p - 6) * 4).filter(ImageFilter.MedianFilter(3))
    rgb = Image.merge("RGBA", (r, g, ImageChops.darker(b, ImageChops.lighter(r, g)), a))
    box = (
        a.point(lambda p: 255 if p > 140 else 0)
        .filter(ImageFilter.MinFilter(5))
        .getbbox()
    )
    return rgb.crop(
        (
            max(0, box[0] - 3),
            max(0, box[1] - 3),
            min(im.width, box[2] + 3),
            min(im.height, box[3] + 3),
        )
    )


def glaze(im, root):
    # The embedded roots remain opaque. Let about 5% through the tips.
    weight = Image.new("L", (1, im.height))
    weight.putdata(
        [
            round(255 - 14 * min(1, max(0, (y / im.height - root) / 0.54)))
            for y in range(im.height)
        ]
    )
    im.putalpha(ImageChops.multiply(im.getchannel("A"), weight.resize(im.size)))
    return im


def build():
    pointer = D / "run.txt"
    if not pointer.exists():
        pointer.write_text(time.strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:5])
    dest = OUT / pointer.read_text()
    dest.mkdir(exist_ok=True)
    old = OUT / "20261226-162935-c28e7/4x.png"
    before = Image.open(old).convert("RGBA")
    images = [before]
    for i in range(3):
        f = D / str(i) / "master.png"
        if not f.exists():
            continue
        cut = isolate(Image.open(f))
        made = glaze(cut.resize((324, 284), Image.Resampling.LANCZOS), 0.3)
        made.save(dest / f"{i+1}-4x.png")
        made.resize((81, 71), Image.Resampling.LANCZOS).save(dest / f"{i+1}-native.png")
        images.append(made)
    board = Image.new("RGB", (4 * 352, 752), "#1b1b20")
    draw = ImageDraw.Draw(board)
    for j, im in enumerate(images):
        x = 352 * j
        draw.text(
            (x + 14, 13),
            [
                "Before   /   Restore + HAT",
                "01   /   Ochre knot",
                "02   /   Amber bundle",
                "03   /   Olive knot",
            ][j],
            fill="#f4dbac",
            font=ImageFont.load_default(size=19),
        )
        for y, bg in [(50, "#203147"), (349, "#c2aa8e")]:
            draw.rectangle((x + 6, y, x + 345, y + 294), fill=bg)
            board.paste(im, (x + 14, y + 5), im)
        native = im.resize((81, 71), Image.Resampling.LANCZOS)
        board.paste(native, (x + 135, 662), native)
    board.save(dest / "compare.png")
    print(dest)


if __name__ == "__main__":
    build()
