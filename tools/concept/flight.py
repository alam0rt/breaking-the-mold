"""Pose-specific concept passes for the original flying monkey frames."""

from factory import Image, OUT, graph, api, upload, json, request, parse, URL, time

D = OUT / "flight"
frames = sorted((OUT / "disc/assets/sprites").glob("004A981C */*.png"))
prompt = "Restore the tiny image as a sharply focused photograph of an actual handmade 1990s stop motion puppet. Keep EXACTLY its bent pose, the original silhouette, colors, scale, placement and proportions. A hunched dark brown clay monkey flying by flapping TWO yellow ping pong paddles, one in each hand. Two separate thin wooden handles ending in flat oval yellow bats. It wears a small snug yellow cap on its ivory skull face with two huge empty black eye sockets. Hunched back with a salmon pink strap and tiny white stripes, long muscular bent brown arms, tiny dangling thin brown legs with three toes. Uneven rough real plasticine, warm side lighting and deep shadows. Single complete figure with both paddles and feet visible, isolated against uniform bright blue screen with no shadows, text or scenery. "


def submit(i):
    d = D / str(i)
    d.mkdir(exist_ok=True, parents=True)
    if (d / "id").exists():
        return
    im = Image.open(frames[i]).convert("RGBA")
    bg = Image.new("RGB", (im.width + 12, im.height + 12), "#2540d5")
    bg.paste(im, (6, 6), im)
    ref = bg.resize((bg.width * 12, bg.height * 12), Image.Resampling.LANCZOS)
    ref.save(d / "ref.png")
    g = graph("platform")
    for k in ["2", "11", "12", "13", "22", "23", "24"]:
        del g[k]
    g["15"]["inputs"]["conditioning"] = ["10", 0]
    g["1"]["inputs"]["image"] = upload(ref)
    g["8"]["inputs"]["text"] = prompt + (
        "Both forearms point up like a U, the bats are nearly edge-on, at the far top left and far top right."
        if i == 0
        else "Three-quarter side view facing left, left foot kicks out, both arms spread out wide with yellow paddle blades clearly seen on either side."
    )
    g["14"]["inputs"]["noise_seed"] = 621
    g["21"]["inputs"]["filename_prefix"] = "btm/flight"
    (d / "prompt.json").write_text(json.dumps(g, indent=2))
    (d / "id").write_text(api("prompt", {"prompt": g})["prompt_id"])


if __name__ == "__main__":
    for i in [0, 2]:
        submit(i)
    for i in [0, 2]:
        d = D / str(i)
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
