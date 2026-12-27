"""Separate the green cyclorama from blue clay, including green cast shadows."""

from moon import MOON, jobs
from PIL import Image, ImageFilter, ImageChops, ImageDraw
import sys


def cut(name, width):
    d = MOON / name
    im = Image.open(d / "master.png").convert("RGB")
    h, s, v = im.convert("HSV").split()
    green = h.point(lambda p: 255 if 56 <= p <= 124 else 0)
    # Shadows inside the pierced arches are nearly black on the green sweep.
    if name in ("citadel", "causeway", "reef", "vault"):
        green = ImageChops.lighter(green, v.point(lambda z: 255 if z < 13 else 0))
    mask = ImageChops.invert(green).filter(ImageFilter.MedianFilter(5))
    mask = mask.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5))
    mask = mask.filter(ImageFilter.MinFilter(5)).filter(ImageFilter.MaxFilter(5))
    if name == "citadel":
        # Preserve unlit clay above the arches, including the dark window recesses.
        r, g, b = im.split()
        normal = ImageChops.subtract(g, ImageChops.lighter(r, b)).point(
            lambda z: 255 if z < 24 else 0
        )
        protect = Image.new("L", im.size)
        pen = ImageDraw.Draw(protect)
        for points in [
            [(65, 14), (181, 15), (175, 75), (111, 103), (65, 88)],
            [(270, 64), (380, 65), (380, 179), (268, 190)],
            [(263, 198), (354, 162), (373, 175), (252, 220), (222, 217)],
        ]:
            pen.polygon(
                [
                    (int(x * im.width / 430), int(y * im.height / 340))
                    for x, y in points
                ],
                255,
            )
        mask = Image.composite(
            normal.filter(ImageFilter.MedianFilter(5)), mask, protect
        )
    if name == "tower":
        # Protect the reflected green light beneath the slotted room.
        ImageDraw.Draw(mask).polygon(
            [
                (int(x * im.width / 412), int(y * im.height / 340))
                for x, y in [
                    (79, 132),
                    (97, 152),
                    (133, 162),
                    (176, 194),
                    (202, 215),
                    (240, 204),
                    (202, 121),
                ]
            ],
            255,
        )
    r, g, b = im.split()
    im = Image.merge(
        "RGBA", (r, ImageChops.darker(g, ImageChops.lighter(r, b)), b, mask)
    )
    bounds = (
        mask.filter(ImageFilter.MinFilter(7)).filter(ImageFilter.MaxFilter(7)).getbbox()
    )
    im = im.crop(bounds)
    im.save(d / "cutout.png")
    im.resize(
        (width, round(width * im.height / im.width)), Image.Resampling.LANCZOS
    ).save(d / "game.png")


if __name__ == "__main__":
    for name, _, width, _ in jobs:
        if name in (
            sys.argv[1:] or ["citadel", "causeway", "reef", "vault", "needles"]
        ):
            cut(name, width)
