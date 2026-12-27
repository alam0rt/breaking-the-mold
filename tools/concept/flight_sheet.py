from flight import frames, D
from spine_compare import isolate
from factory import OUT, Image
from PIL import ImageDraw, ImageFont

dest = OUT / (OUT / "spines/run.txt").read_text()
board = Image.new("RGB", (1000, 684), "#1b1b20")
draw = ImageDraw.Draw(board)
for j, name in enumerate(("Original enlarged", "Restore + HAT", "Guided study")):
    draw.text(
        (j * 330 + 16, 12), name, fill="#f4dbac", font=ImageFont.load_default(size=18)
    )
for row, i in enumerate((0, 2)):
    src = Image.open(frames[i]).convert("RGBA")
    if not (D / str(i) / "master.png").is_file():
        continue
    size = tuple(v * 4 for v in src.size)
    guided = isolate(Image.open(D / str(i) / "master.png")).resize(
        size, Image.Resampling.LANCZOS
    )
    guided.save(dest / f"flight-{i}.png")
    hat = Image.open(OUT / "20261226-162931-602df/4x.png") if i == 0 else Image.open(D / "2/hat.png")
    for j, img in enumerate((src.resize(size, Image.Resampling.NEAREST), hat, guided)):
        x = 330 * j + 8
        y = 46 + row * 246
        draw.rectangle((x, y, x + 322, y + 238), fill="#6c7681")
        board.paste(img, (x + 161 - img.width // 2, y + 119 - img.height // 2), img)
for i, p in enumerate(frames):
    im = Image.open(p).convert("RGBA")
    im = im.resize((im.width * 2, im.height * 2), Image.Resampling.NEAREST)
    board.paste(im, (i * 165 + 80 - im.width // 2, 587 - im.height // 2), im)
draw.text(
    (12, 645),
    "Original flight cycle    /    00 to 05",
    fill="#f4dbac",
    font=ImageFont.load_default(size=16),
)
board.save(dest / "flight.png")
