"""Compare HAT alone and with the disc restoration model on native artwork."""

from factory import OUT, HERE, Image, upscale, json


def samples():
    sprites = OUT / "disc/assets/sprites"
    for key in [
        "48204012",
        "93043811",
        "0B290BA2",
        "004A981C",
        "9299C307",
        "C8F90114",
        "B69C8356",
    ]:
        f = next(sprites.glob(key + " */00.png"))
        yield f.parent.name.split(" SPR_")[1].replace("_", " ").title(), f
    yield "Observatory", HERE / "backdrop.png"
    yield "Platform strip", HERE / "platform.png"


if __name__ == "__main__":
    for label, path in samples():
        for restore in (False, True):
            with Image.open(path) as im:
                for recipe in OUT.glob("*/recipe.json"):
                    cfg = json.loads(recipe.read_text())
                    if (
                        cfg.get("mode") != "upscale"
                        or cfg["restore"] != restore
                        or not (recipe.parent / "10x.png").exists()
                    ):
                        continue
                    with Image.open(recipe.parent / "game.png") as src:
                        if (
                            src.size == im.size
                            and src.convert("RGBA").tobytes()
                            == im.convert("RGBA").tobytes()
                        ):
                            break
                else:
                    print(label, restore, upscale(im, 10, restore, label), flush=True)
