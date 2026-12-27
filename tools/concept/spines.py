"""Material studies for Platform Variant D. Preserve its native canvas and top edge."""

from factory import (
    OUT,
    Image,
    ImageOps,
    ImageChops,
    ImageFilter,
    graph,
    upload,
    api,
    request,
    parse,
    URL,
    time,
    json,
)
import sys

D = OUT / "spines"
D.mkdir(exist_ok=True)
source = next((OUT / "disc/assets/sprites").glob("9299C307 */00.png"))
variants = [
    "The platform is the cut end of a rough twisted knot of ochre and dark olive modelling clay. Short squat thick sides, little creases, irregular folds pressed with a thumb. Underneath a tight fan of long pale straw cactus spines, dark amber at the embedded roots, tapering to translucent ivory tips.",
    "A stubby compressed knot of coarse dark reddish brown plasticine with a flat warm sandy ochre top. Dense bundles of slender translucent amber cactus needles sprout downward and outward in little groups. Hair fine frosted ivory points glowing with transmitted light.",
    "A short lump of knotted mossy green and umber clay with deep kneaded fissures on its side. Flat buff coloured cut surface. Closely clustered stiff pale honey cactus thorns under the clay, gently curved needle tips, individual translucent shafts with a hairline of backlight.",
]


def render(i):
    d = D / str(i)
    d.mkdir(exist_ok=True)
    if (d / "id").exists():
        return
    im = Image.open(source).convert("RGBA")
    bg = Image.new("RGB", im.size, "#152db3")
    bg.paste(im, mask=im.getchannel("A"))
    ref = ImageOps.expand(bg, 12, "#152db3").resize(
        (840, 760), Image.Resampling.LANCZOS
    )
    ref.save(d / "ref.png")
    g = graph("platform")
    for k in ["2", "11", "12", "13", "22", "23", "24"]:
        del g[k]
    g["15"]["inputs"]["conditioning"] = ["10", 0]
    g["1"]["inputs"]["image"] = upload(ref)
    g["8"]["inputs"]["text"] = (
        "Restore this low resolution photograph as a sharply focused macro photograph of the same handmade stop motion clay miniature. Match the outline, orientation, spacing and relative proportions exactly. "
        + variants[i]
        + " All needles emerge from underneath, each distinct with clear blue gaps, whole tips visible. Keep the clay cap in the upper quarter. Single isolated prop on absolutely uniform solid saturated royal blue chroma key background visible between the spikes. Warm raking light, soft occlusion at roots. No floor, shadow, outline, extra objects or text."
    )
    g["14"]["inputs"]["noise_seed"] = 742 + i
    g["21"]["inputs"]["filename_prefix"] = "btm/spines"
    (d / "prompt.json").write_text(json.dumps(g, indent=2))
    (d / "id").write_text(api("prompt", {"prompt": g})["prompt_id"])


def collect(i):
    d = D / str(i)
    if (d / "master.png").exists():
        return
    pid = (d / "id").read_text()
    while not (h := api("history/" + pid).get(pid)):
        time.sleep(2)
    f = h["outputs"]["21"]["images"][0]
    with request.urlopen(
        URL
        + "/view?"
        + parse.urlencode({k: f[k] for k in ("filename", "subfolder", "type")}),
        timeout=90,
    ) as r:
        (d / "master.png").write_bytes(r.read())
    print(i, "ready", flush=True)


if __name__ == "__main__":
    for i in range(3):
        render(i)
    for i in range(3):
        collect(i)
