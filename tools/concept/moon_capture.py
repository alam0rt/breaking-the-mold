"""Make the assembled level proof from frames rendered by the port."""

from moon import MOON, Image
from moon_review import build

frames = []
for tick in range(150, 451, 5):
    with Image.open(MOON / f"{tick:04}.ppm") as im:
        frames.append(im.copy())
proof = Image.new("RGB", (960, 480))
for i, tick in enumerate((205, 210, 215, 305, 310, 315)):
    proof.paste(
        frames[(tick - 150) // 5].resize((320, 240)), (i % 3 * 320, i // 3 * 240)
    )
proof.save(MOON / "proof.png")
frames[0].save(
    MOON / "play.gif",
    save_all=True,
    append_images=frames[1:],
    duration=[500] + [100] * (len(frames) - 2) + [550],
    loop=0,
)
build()
