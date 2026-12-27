from factory import OUT, render
from audition import base

parts = [
    (
        "rim",
        [20, 440, 1336, 698],
        432,
        "One extremely long single thin slightly wavy horizontal walkable rim like a strip of rolled clay. Tiny egg clusters underneath. Two fine bent roots hang down under it. No other ledges.",
    ),
    (
        "bridge",
        [16, 280, 1339, 1000],
        432,
        "A single very long thin horizontal clay bridge across the entire width, with one small raised shelf on its right half. Dangling angular wire roots, little knobs, small clusters of clay eggs stuck under the ledge. Ignore the faint vertical pencil lines, tornado and pot in the background.",
    ),
    (
        "shelf",
        [875, 14, 1266, 348],
        112,
        "One small flat thin platform, round clay egg clusters underneath. Two fine zigzag dark wire stems meet at a knob below.",
    ),
    (
        "vent",
        [926, 706, 1216, 1081],
        80,
        "One isolated floating pointed hanging earthen wasp nest with a wide flat raised ring on top like a volcano. Pitted surface with a handful of tiny round clay bubbles rising above it.",
    ),
]
if __name__ == "__main__":
    for name, crop, width, subject in parts:
        pointer = OUT / f"ledge-{name}.txt"
        if pointer.exists():
            continue
        cfg = dict(
            mode="platform",
            scan="IMG_6351",
            crop=crop,
            width=width,
            seed=92,
            key_ratio=1.25,
            key_slope=18,
            key=16,
            prompt=base
            + subject
            + " Exactly side-on orthographic video game platform. Narrow gently uneven horizontal top lip of dusty pale ochre clay over dark umber and charcoal underside, warm light from above, fine mottled worn texture, retain skinny silhouette. Isolated floating object centered surrounded by solid flat bright pure green chroma key, including gaps. No cast shadows, floor or scenery.",
        )
        pointer.write_text(render(cfg))
