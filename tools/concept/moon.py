"""Queue and collect independent moon level passes. Resume from local job receipts."""

from factory import (
    OUT,
    URL,
    api,
    graph,
    upload,
    prepare,
    export,
    Image,
    ImageOps,
    json,
    parse,
    request,
    time,
)
import sys

MOON = OUT / "moon"
REF = (
    OUT.parents[1]
    / "disks/unpacked/sles-01090/previews/levels/13_WEED/stage1_layer0.png"
)
style = "Photographed handmade stop motion plasticine miniature, 1990s analogue film grain. Dented soft tool marks and rubbed pigments. Dim cool blue side light, deep violet occlusion, thin warm ochre highlights along upper edges. "
clay = "Follow the shape of sketch 1. Image 2 is only a clay material sample. One continuous mass of weathered smoky grey lavender moon clay. The buttresses, archways, paths and lookout are all carved out of that same lump. Smooth flowing joins, thick pinched lips, thumb impressions, uneven knife cuts and small pits. No bricks, machinery, separate buildings, characters, labels or lines. "
key = " Straight orthographic side view. Entire isolated prop centered with margins on perfectly uniform bright pure green screen including inside every opening. No ground, horizon or cast shadows."
tower = "A bulbous slotted lookout cut straight into the summit of a flaring rock arch, two long black vertical slits, hollow arch legs, flat walkable shelf at its base."
jobs = [
    ("tower", (370, 33, 975, 520), 192, tower),
    (
        "eclipse",
        None,
        320,
        "An enormous cratered moon drifts in the upper right of an indigo night sky behind gauzy cobalt cloud streaks. Sparse pinhole stars. Blue violet mist fades into deep navy below.",
    ),
    (
        "causeway",
        (39, 783, 1530, 1138),
        448,
        "One long, thin, gently undulating horizontal walkable stone surface over a row of great irregular empty arch holes and spindly buttresses.",
    ),
    (
        "needles",
        (997, 84, 1248, 383),
        112,
        "Two crooked tapering needle spires with tiny level funnel shaped tops. Elongate into distant slim outcrops in dark slate blue.",
    ),
    (
        "citadel",
        (203, 29, 1544, 1124),
        448,
        "A single spectacular perforated lunar rock. Three overlapping walkable lanes connected by huge irregular arch holes. Two slit window towers carved from the same rock on top.",
    ),
    (
        "satellite",
        (1094, 346, 1447, 652),
        128,
        "Smaller squat hollow lookout pod with two narrow diagonal openings, one pointed tail blending into a flat shelf.",
    ),
    (
        "umbra",
        None,
        320,
        "A tiny crescent moon and a distant dim ringed planet in a deep black plum firmament. Wispy violet and petrol blue nebula dust, just a few tiny points of starlight.",
    ),
    (
        "reef",
        (206, 394, 1516, 1119),
        352,
        "A distant low lacework of very dark dusty blue eroded lunar ridges with large holes through their sides. Soft focus, quiet silhouette.",
    ),
    (
        "step",
        (990, 243, 1112, 585),
        64,
        "One small flat saucer shaped landing platform with a long thin zigzag tapered stem dangling underneath.",
    ),
    (
        "spire",
        (382, 22, 975, 518),
        208,
        tower
        + " Low heavy asymmetrical roof and enormous eroded openings. Blue black basalt clay.",
    ),
    (
        "vault",
        (258, 546, 1416, 844),
        336,
        "One long walkable rising ramp ending in a lip at the right, two hollow arches underneath, no figures.",
    ),
    (
        "nocturne",
        None,
        320,
        "Immense close cratered blue grey clay planet cropped by the top left edge, thin cold turquoise light on its horizon, a tiny distant orange moon, delicate sparse starfield and streaky hand painted deep navy clouds.",
    ),
    (
        "islet",
        (1094, 346, 1447, 652),
        112,
        "A floating small flat-topped eroded piece of pumice with a wide walkable top and two pierced hollows tapering below.",
    ),
    (
        "panorama",
        (223, 26, 1550, 1127),
        320,
        "Full bleed miniature lunar landscape. Rebuild the perforated arch city from sketch 1 as a continuous clay sculpture with the towers carved from it, against image 2 midnight moon and stars. No characters.",
    ),
]


def queue(i, job):
    name, crop, width, subject = job
    d = MOON / name
    d.mkdir(exist_ok=True, parents=True)
    if (d / "id").exists():
        return
    bg = not crop or name == "panorama"
    cfg = dict(
        mode="backdrop" if bg else "platform",
        scan="IMG_6332",
        crop=crop,
        width=width,
        key=14,
        key_ratio=1.27,
        key_slope=18,
        seed=3320 + i,
        grade=0.3,
    )
    if name == "tower":
        cfg.update(key=20, key_ratio=1.035, key_slope=36)
    g = graph(cfg["mode"])
    for k in ("22", "23", "24"):
        del g[k]
    a, b = prepare(cfg)
    if bg:
        b = Image.open(REF).convert("RGB")
    if not crop:
        a = b
        for k in ["2", "11", "12", "13"]:
            del g[k]
        g["15"]["inputs"]["conditioning"] = ["10", 0]
        prompt = (
            style
            + "Repaint this as a full bleed empty space sky backdrop, no ground, mountains, silhouettes, buildings, lettering or foreground. "
            + subject
        )
    else:
        prompt = style + clay + subject + ("" if bg else key)
    for n, im in [("1", a), ("2", b)]:
        im.save(d / f"{n}.png")
        if n in g:
            g[n]["inputs"]["image"] = upload(im)
    g["8"]["inputs"]["text"] = cfg["prompt"] = prompt
    g["14"]["inputs"]["noise_seed"] = cfg["seed"]
    if crop:
        g["11"]["inputs"]["megapixels"] = 0.28 if not bg else 0.45
    g["21"]["inputs"]["filename_prefix"] = "btm/moon/" + name
    (d / "recipe.json").write_text(json.dumps(cfg, indent=2))
    (d / "prompt.json").write_text(json.dumps(g, indent=2))
    pid = api("prompt", {"prompt": g})["prompt_id"]
    (d / "id").write_text(pid)
    print(name, pid, flush=True)


def collect(d):
    if (d / "game.png").exists():
        return True
    pid = (d / "id").read_text()
    h = api("history/" + pid).get(pid)
    if not h:
        return False
    if h["status"]["status_str"] != "success":
        raise RuntimeError(str(h["status"])[-600:])
    f = h["outputs"]["21"]["images"][0]
    with request.urlopen(
        URL
        + "/view?"
        + parse.urlencode({k: f[k] for k in ("filename", "subfolder", "type")}),
        timeout=90,
    ) as r:
        (d / "master.png").write_bytes(r.read())
    export(d, json.loads((d / "recipe.json").read_text()))
    print("ready", d.name, flush=True)
    return True


if __name__ == "__main__":
    if "collect" not in sys.argv:
        for i, j in enumerate(jobs):
            queue(i, j)
    for name, *_ in jobs:
        d = MOON / name
        if (d / "id").exists():
            while not collect(d):
                time.sleep(3)
