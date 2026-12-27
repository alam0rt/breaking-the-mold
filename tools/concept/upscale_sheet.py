"""Produce an offline sheet using equal-scale detail crops for large images."""

from factory import OUT, comparisons, Image
from PIL import ImageDraw, ImageFont
from upscale_samples import samples


def build():
    groups = {g["label"]: g for g in comparisons()}
    items = [(label, groups[label]) for label, _ in samples() if label in groups]
    board = Image.new("RGB", (1224, 82 + len(items) * 310), "#171a19")
    draw = ImageDraw.Draw(board)

    def label(x, y, title):
        draw.text((x, y), title, font=ImageFont.load_default(size=20), fill="#f2dfca")

    for i, name in enumerate(["Original · nearest", "HAT 4x", "Restore + HAT 4x"]):
        label(22 + i * 404, 20, name)
    for row, (name, g) in enumerate(items):
        y = 66 + 310 * row
        w, h = g["width"], g["height"]
        cx, cy = (290, 46) if name == "Platform strip" else (w // 2, h // 2)
        factor = 4
        cw, ch = min(96, w), min(64, h)
        left, top = cx - cw // 2, cy - ch // 2
        label(
            22,
            y,
            f"{name}   /   {w} x {h}"
            + ("    ·    detail" if (cw, ch) != (w, h) else ""),
        )
        for col, k in enumerate(["source", "hat4", "restore4"]):
            raw = k == "source"
            id = g["id"] if raw else g["variants"].get(k)
            if not id:
                continue
            scale = 1 if raw else 4
            with Image.open(OUT / id / ("game.png" if raw else "4x.png")) as im:
                piece = im.crop(
                    tuple(v * scale for v in (left, top, left + cw, top + ch))
                ).convert("RGBA")
            piece = piece.resize((cw * factor, ch * factor), Image.Resampling.NEAREST)
            x = 12 + col * 404
            draw.rectangle((x, y + 30, x + 392, y + 293), fill="#525855")
            board.paste(
                piece, (x + 196 - piece.width // 2, y + 162 - piece.height // 2), piece
            )
    board.save(OUT / "upscales.png")


if __name__ == "__main__":
    build()
