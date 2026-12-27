"""Walk-through tower studies at the scale of the supplied bridge screenshot."""

from factory import FILES
from moon import MOON, Image, ImageOps, graph, api, upload, json, collect, time, sys


def queue(ref):
    shots = [
        (
            "gate",
            (560, 0, 1033, 1024),
            144,
            "One very tall narrow freestanding carved clay guard tower. Keep the exact proportions of image 1. A deep hollow open arcade at walking height across the middle, with a slender off-centre vertical post. Tall pointed fluted broken crown, irregular vertical slot windows. Long tapered base.",
        ),
        (
            "watch",
            (560, 0, 1033, 1024),
            160,
            "A tall thin watchtower cut from a single tapering piece of rock, two big rectangular door holes right through the middle, separated by a single pencil thin clay pillar. The upper carved turret is long and asymmetrical with deep slits as in sketch 2. Thin broken shards on top. Long tapering bottom.",
        ),
        (
            "shards",
            (1270, 606, 1820, 711),
            160,
            "A single horizontal thin broken path of six very thin chips of dark grey clay like flat roughly cut slate stepping stones in a slightly uneven horizontal row, with small gaps.",
        ),
        (
            "needle-gate",
            (560, 0, 1033, 1024),
            128,
            "A thin towering spire carved from a single wafer of pale fired clay, with very long pointed fins at the top, with a huge square walk-through archway and thin angular supports above a narrow walking lip in the middle.",
        ),
    ]
    for i, (name, box, width, what) in enumerate(shots):
        d = MOON / name
        d.mkdir(parents=True, exist_ok=True)
        if (d / "id").exists():
            continue
        a = ImageOps.expand(
            Image.open(ref).convert("RGB").crop(box), border=40, fill=(194, 167, 136)
        )
        b = Image.open(FILES["IMG_6332"]).crop((395, 31, 958, 475)).convert("RGB")
        g = graph("platform")
        for k in ("22", "23", "24"):
            del g[k]
        for k, im in [("1", a), ("2", b)]:
            im.save(d / f"{k}.png")
            g[k]["inputs"]["image"] = upload(im)
        prompt = (
            what
            + " Use image 1 as the main geometry and surface reference. Image 2 only suggests the shapes of the carvings. Real handmade stop motion game miniature. Sharp thin angular knife-cut edges, scratched matte plasticine, cool dusty lavender and grey ochre Moon rock, warm directional highlights, deep maroon shadows. Straight side view. Remove the puppet, people, animals, markings, sky and landscape. Isolate the object on perfectly flat pure chroma green including through every doorway, complete object with narrow green margins on every side."
        )
        g["8"]["inputs"]["text"] = prompt
        g["14"]["inputs"]["noise_seed"] = 907 + i
        g["11"]["inputs"]["megapixels"] = 0.2
        g["21"]["inputs"]["filename_prefix"] = "btm/moon/" + name
        (d / "recipe.json").write_text(
            json.dumps(
                dict(
                    mode="platform",
                    width=width,
                    key=15,
                    key_ratio=1.22,
                    prompt=prompt,
                    seed=907 + i,
                ),
                indent=2,
            )
        )
        (d / "prompt.json").write_text(json.dumps(g, indent=2))
        (d / "id").write_text(api("prompt", {"prompt": g})["prompt_id"])
        print(name, flush=True)
    for name, *_ in shots:
        while not collect(MOON / name):
            time.sleep(3)


if __name__ == "__main__":
    queue(sys.argv[1])
