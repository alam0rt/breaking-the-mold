"""Format offscreen gameplay captures for feedback."""

from PIL import Image
from factory import OUT

p = OUT / "playtest"
frames = []
for n in range(150, 351, 5):
    with Image.open(p / f"{n:04}.ppm") as im:
        if n in (150, 200, 240, 270, 350):
            im.save(p / f"{n:04}.png")
        frames.append(im.copy())
frames[0].save(
    p / "play.gif",
    save_all=True,
    append_images=frames[1:],
    loop=0,
    duration=[600] + [100] * (len(frames) - 2) + [900],
)
proof = Image.new("RGB", (1280, 960))
for i, n in enumerate([150, 200, 240, 350]):
    proof.paste(frames[(n - 150) // 5], (640 * (i % 2), 480 * (i // 2)))
proof.save(p / "proof.png")
