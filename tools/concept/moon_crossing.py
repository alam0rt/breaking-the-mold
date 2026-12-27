"""Moonrise crossing. Place the walking surface between the rear and front of the tower."""

import moon_stage as stage
from moon_stage import Image, MOON, art, front, mid, far, pack, route, resize, haze
import sys

# The SNOW-1 foreground starts four columns and three rows after the terrain.
near = Image.new("RGBA", (48 * 16, 14 * 16))


def chamber(name, x, floor, lip, post, ceiling):
    tower = art(name)
    y = floor - lip
    front.alpha_composite(tower, (x, y))
    # Occlude the player only with the narrow front mullion and bottom face.
    a, b = post
    near.alpha_composite(
        tower.crop((a, ceiling, b, lip + 5)), (x + a - 64, y + ceiling - 48)
    )
    near.alpha_composite(
        tower.crop((0, lip + 5, tower.width, lip + 20)), (x - 64, floor + 5 - 48)
    )
    route(x // 16, [floor + 1] * (tower.width // 16))


def backdrop(sky):
    for x, y, w in [(20, 110, 54), (302, 116, 56), (403, 130, 50)]:
        far.alpha_composite(
            resize(haze(art("needles"), "#172247", "#455886"), w), (x, y)
        )
    # Move the old, smaller carved city behind the player.
    for x, y, w, n in [(0, 168, 155, "citadel"), (202, 176, 193, "reef")]:
        mid.alpha_composite(resize(haze(art(n), "#101330", "#524572"), w), (x, y))
    pack(0, art(sky), 2)
    pack(1, far, 3)
    pack(2, mid, 1)


def crossing(sky="eclipse"):
    stage.lines[1] = "start 12 20"
    # Keep the path thin. Each bank occupies ten tiles, the broken rims are visual.
    bank = art("shards").resize((160, 13), Image.Resampling.LANCZOS)
    for x, y in [(16, 239), (295, 239), (579, 239)]:
        front.alpha_composite(bank, (x, y))
    route(1, [241] * 45)
    chamber("gate", 160, 240, 302, (66, 81), 204)
    chamber("watch", 448, 240, 266, (80, 98), 179)
    backdrop(sky)
    pack(4, front, 0)
    pack(5, near, 0)
    stage.finish(overlay=True)


if __name__ == "__main__":
    crossing(sys.argv[1] if len(sys.argv) > 1 else "eclipse")
