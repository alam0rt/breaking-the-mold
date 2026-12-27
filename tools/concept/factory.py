"""Local concept art workbench. Requires Pillow and a running ComfyUI."""

import base64, io, json, os, time, uuid
from pathlib import Path
from urllib import request, parse, error
from PIL import Image, ImageOps, ImageChops, ImageFilter
import shutil

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[1] / "output/concept"
SOURCE = Path(os.getenv("BTM_ART", Path.home() / "Downloads/Skullmonkeys + Boombots"))
FILES = {p.stem: p for p in SOURCE.rglob("IMG_*.JPG")}
URL = os.getenv("COMFY_URL", "http://127.0.0.1:8188").rstrip("/")


def graph(mode):
    return json.loads((HERE / f"{mode}.api.json").read_text())


def api(path, body=None):
    try:
        with request.urlopen(
            request.Request(
                URL + "/" + path,
                None if body is None else json.dumps(body).encode(),
                {"Content-Type": "application/json"},
            ),
            timeout=90,
        ) as r:
            return json.load(r)
    except error.HTTPError as e:
        raise RuntimeError(e.read().decode()[:1200]) from e


def upload(im):
    b = io.BytesIO()
    im.save(b, "PNG")
    key = uuid.uuid4().hex
    data = (
        (
            f'--{key}\r\nContent-Disposition: form-data; name="image"; filename="btm-{key}.png"\r\nContent-Type: image/png\r\n\r\n'
        ).encode()
        + b.getvalue()
        + f"\r\n--{key}--\r\n".encode()
    )
    with request.urlopen(
        request.Request(
            URL + "/upload/image",
            data,
            {"Content-Type": "multipart/form-data; boundary=" + key},
        ),
        timeout=90,
    ) as r:
        return json.load(r)["name"]


def prepare(cfg):
    mode = cfg["mode"]
    im = Image.open(FILES[cfg["scan"]]).convert("RGB")
    if cfg.get("crop"):
        im = im.crop(cfg["crop"])
    if mode == "backdrop":
        im = ImageOps.pad(im, (1280, 1024), color="white")
    else:
        im = ImageOps.expand(im, border=max(12, im.width // 24), fill="white")
    if cfg.get("style"):
        ref = Image.open(
            io.BytesIO(base64.b64decode(cfg["style"].split(",")[1]))
        ).convert("RGBA")
        ref.thumbnail((1200, 1200))
    else:
        ref = Image.open(HERE / f"{mode}.png").convert("RGBA")
        if mode == "platform":
            ref = ref.crop((196, 0, 396, 96))
    bg = Image.new("RGB", ref.size, "#777777")
    bg.paste(ref, mask=ref.getchannel("A"))
    return im, bg


def render(cfg):
    mode = cfg["mode"]
    assert mode in ("platform", "backdrop")
    folder = OUT / (time.strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:5])
    folder.mkdir(parents=True)
    a, b = prepare(cfg)
    g = graph(mode)
    for n, im in [("1", a), ("2", b)]:
        im.save(folder / f"{n}.png")
        g[n]["inputs"]["image"] = upload(im)
    g["8"]["inputs"]["text"] = cfg["prompt"]
    g["14"]["inputs"]["noise_seed"] = cfg["seed"]
    if not cfg.get("hd"):
        for k in ("22", "23", "24"):
            del g[k]
    (folder / "recipe.json").write_text(
        json.dumps({k: v for k, v in cfg.items() if k != "style"}, indent=2)
    )
    execute(folder, g, [("21", "master"), ("24", "4x")])
    export(folder, cfg)
    return folder.name


def comparisons():
    """Join completed runs by the identical original PNG, including alpha."""
    import hashlib

    groups = {}
    for recipe in sorted(OUT.glob("*/recipe.json"), reverse=True):
        path = recipe.parent
        if not (path / "4x.png").exists():
            continue
        cfg = json.loads(recipe.read_text())
        if cfg.get("mode") != "upscale":
            continue
        original = path / "game.png"
        key = hashlib.sha256(original.read_bytes()).hexdigest()
        with Image.open(original) as source:
            group = groups.setdefault(
                key,
                dict(
                    id=path.name,
                    label="",
                    width=source.width,
                    height=source.height,
                    variants={},
                ),
            )
        if not group["label"]:
            group["label"] = cfg.get("label", "")
        for scale in (4, 10):
            if (path / f"{scale}x.png").exists():
                group["variants"].setdefault(
                    ("restore" if cfg["restore"] else "hat") + str(scale), path.name
                )
    return list(groups.values())


def upscale(source, scale=10, restore=False, label=""):
    """Run HAT once. Scale coverage independently of RGB and retain canvas offsets."""
    if scale not in (4, 10) or source.width * source.height * scale**2 > 64000000:
        raise ValueError("Choose 4× or 10× with at most 64 megapixels of output")
    folder = OUT / (time.strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:5])
    folder.mkdir(parents=True)
    source = source.convert("RGBA")
    source.save(folder / "game.png")
    alpha = source.getchannel("A")
    rgb = source.convert("RGB")
    # Extend nearby colours into clear pixels to avoid a black/white matte.
    if alpha.getextrema()[0] < 255:
        fill = (
            source.convert("RGBa").filter(ImageFilter.GaussianBlur(2)).convert("RGBA")
        )
        rgb.paste(fill.convert("RGB"), mask=ImageOps.invert(alpha))
    g = {k: v for k, v in graph("platform").items() if k in ("1", "22", "23", "24")}
    g["1"]["inputs"]["image"] = upload(rgb)
    if restore:
        g["2"] = dict(
            class_type="UpscaleModelLoader",
            inputs=dict(model_name="1xSkullmonkeys-restore-art.pth"),
        )
        g["3"] = dict(
            class_type="ImageUpscaleWithModel",
            inputs=dict(upscale_model=["2", 0], image=["1", 0]),
        )
    g["23"]["inputs"]["image"] = ["3" if restore else "1", 0]
    g["24"]["inputs"]["filename_prefix"] = "btm/upscale"
    (folder / "recipe.json").write_text(
        json.dumps(
            dict(mode="upscale", scale=scale, restore=restore, label=label), indent=2
        )
    )
    execute(folder, g, [("24", "rgb")])
    high = Image.open(folder / "rgb.png").convert("RGB")
    if high.size != (4 * source.width, 4 * source.height):
        raise ValueError("Unexpected HAT output dimensions")
    for factor in (4, 10) if scale == 10 else (4,):
        size = (source.width * factor, source.height * factor)
        result = high.resize(size, Image.Resampling.LANCZOS)
        if alpha.getextrema()[0] < 255:
            result.putalpha(alpha.resize(size, Image.Resampling.BICUBIC))
        result.save(folder / f"{factor}x.png")
    (folder / "rgb.png").unlink()
    return folder.name


def execute(folder, g, outputs):
    (folder / "prompt.json").write_text(json.dumps(g, indent=2))
    job = api("prompt", {"prompt": g})["prompt_id"]
    print(folder, job, flush=True)
    for _ in range(900):
        h = api("history/" + job).get(job)
        if h:
            if h["status"]["status_str"] != "success":
                raise RuntimeError(str(h["status"])[-900:])
            for node, name in outputs:
                if node not in g:
                    continue
                f = h["outputs"][node]["images"][0]
                with request.urlopen(
                    URL
                    + "/view?"
                    + parse.urlencode(
                        {k: f[k] for k in ("filename", "subfolder", "type")}
                    ),
                    timeout=120,
                ) as r:
                    (folder / f"{name}.png").write_bytes(r.read())
            return
        time.sleep(1)
    raise TimeoutError(job)


def export(folder, cfg):
    im = Image.open(folder / "master.png").convert("RGB")
    if cfg["mode"] == "backdrop":
        size = (320, 256)
        game = ImageOps.fit(im, size, Image.Resampling.LANCZOS)
        game.save(folder / "ungraded.png")
        # Match the distribution of light in each channel, keeping the master intact.
        reference = Image.open(folder / "2.png").convert("RGB").resize(size)
        graded = []
        for channel, target in zip(game.split(), reference.split()):
            hist = target.histogram()
            j = 0
            total = hist[0]
            seen = 0
            lut = []
            for count in channel.histogram():
                while j < 255 and total < seen + count / 2:
                    j += 1
                    total += hist[j]
                lut.append(j)
                seen += count
            graded.append(channel.point(lut))
        Image.blend(game, Image.merge("RGB", graded), cfg.get("grade", 0.85)).save(
            folder / "game.png"
        )
        return
    r, g, b = im.split()
    # A green screen is much more saturated than green glass in the model.
    neutral = ImageChops.lighter(r, b)
    excess = ImageChops.subtract(
        g, neutral.point(lambda v: v * cfg.get("key_ratio", 1.75))
    )
    key = cfg.get("key", 32)
    alpha = excess.point(lambda v: 255 - ((v - key) * cfg.get("key_slope", 8))).filter(
        ImageFilter.MedianFilter(3)
    )

    def despill(green, base):
        return ImageChops.darker(green, base.point(lambda v: v * 1.18))

    im = Image.merge("RGBA", (r, despill(g, neutral), b, alpha))
    solid = alpha.point(lambda v: 255 if v > 128 else 0)
    box = (
        solid.filter(ImageFilter.MinFilter(5))
        .filter(ImageFilter.MaxFilter(5))
        .getbbox()
        or solid.getbbox()
    )
    if not box:
        raise ValueError("No opaque subject found")
    if (folder / "4x.png").exists():
        high = Image.open(folder / "4x.png").convert("RGB")
        high = high.crop(tuple(i * 4 for i in box))
        hr, hg, hb = high.split()
        high = Image.merge(
            "RGBA",
            (
                hr,
                despill(hg, ImageChops.lighter(hr, hb)),
                hb,
                alpha.crop(box).resize(high.size, Image.Resampling.LANCZOS),
            ),
        )
        high.save(folder / "cutout-4x.png")
    im = im.crop(box)
    im.save(folder / "cutout.png")
    width = cfg.get("width", 176)
    sprite = im.resize(
        (width, max(1, round(width * im.height / im.width))), Image.Resampling.LANCZOS
    )
    sprite.save(folder / "game.png")
    animate(sprite, folder, cfg.get("motion", "bob"), cfg.get("ms", 100))


def animate(sprite, folder, motion, ms):
    w, h = sprite.size
    frames = []
    for i, y in enumerate([2, 1, 0, 1, 2, 3, 4, 3]):
        frame = Image.new("RGBA", (w, h + 4))
        part = sprite.copy()
        if motion == "blink":
            y = 2
            if i in (3, 5):
                part.putalpha(part.getchannel("A").point(lambda x: x // 2))
            if i == 4:
                part.putalpha(0)
        frame.paste(part, (0, y))
        frames.append(frame)
    sheet = Image.new("RGBA", (8 * w, h + 4))
    gif = []
    for i, frame in enumerate(frames):
        sheet.paste(frame, (i * w, 0))
        p = frame.convert("RGB").quantize(colors=255)
        p.paste(255, mask=frame.getchannel("A").point(lambda x: 255 if x < 128 else 0))
        gif.append(p)
    sheet.save(folder / "sheet.png")
    gif[0].save(
        folder / "preview.gif",
        save_all=True,
        append_images=gif[1:],
        duration=ms,
        loop=0,
        transparency=255,
        disposal=2,
        optimize=False,
    )
    (folder / "frames.json").write_text(
        json.dumps(
            dict(width=w, height=h + 4, count=8, frame_ms=ms, motion=motion), indent=2
        )
    )


from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import mimetypes, re, threading

lock = threading.Lock()


class Handler(BaseHTTPRequestHandler):
    def send(self, data, kind="application/json", status=200):
        if not isinstance(data, bytes):
            data = json.dumps(data).encode()
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split("?")[0]
        if path == "/":
            return self.send(
                (HERE / "index.html").read_bytes(), "text/html; charset=utf-8"
            )
        if path in ("/review", "/review/"):
            if path == "/review":
                self.send_response(302)
                self.send_header("Location", "/review/")
                self.end_headers()
                return
            path = "/review/index.html"
        if re.fullmatch(
            r"/review/(index\.html|sheet\.png|[BS][1-4](?:\.json|-(?:detail|game|sketch|reference)\.png))",
            path,
        ):
            file = OUT / path[1:]
            if not file.is_file():
                return self.send_error(404)
            return self.send(file.read_bytes(), mimetypes.guess_type(file.name)[0])
        if path in {
            "/playtest/" + n
            for n in (
                "play.gif",
                "proof.png",
                "rim.png",
                "shelf.png",
                "vent.png",
                "layout.png",
                "platforms.json",
            )
        }:
            file = OUT / path[1:]
            if not file.is_file():
                return self.send_error(404)
            return self.send(file.read_bytes(), mimetypes.guess_type(file.name)[0])
        if path == "/moon/":
            path = "/moon/index.html"
        if re.fullmatch(
            r"/moon/(?:[a-z]+/)?[a-z0-9-]+\.(?:png|jpg|gif|html|json)", path
        ):
            file = OUT / path[1:]
            if not file.is_file():
                return self.send_error(404)
            return self.send(file.read_bytes(), mimetypes.guess_type(file.name)[0])
        if path == "/compare":
            return self.send(
                (HERE / "compare.html").read_bytes(), "text/html; charset=utf-8"
            )
        if path == "/sample-ready":
            return self.send((OUT / "upscales.png").is_file())
        if path == "/comparisons":
            return self.send(comparisons())
        if path == "/upscales.png" and (OUT / "upscales.png").exists():
            return self.send((OUT / "upscales.png").read_bytes(), "image/png")
        if path == "/data":
            return self.send(
                dict(
                    scans=sorted(FILES),
                    prompts={
                        m: graph(m)["8"]["inputs"]["text"]
                        for m in ["platform", "backdrop"]
                    },
                    runs={
                        f.parent.name: sorted(p.name for p in f.parent.iterdir())
                        for f in sorted(OUT.glob("*/game.png"), reverse=True)
                    },
                )
            )
        if (
            path.startswith(("/scan/", "/thumb/"))
            and path[7 if path.startswith("/thumb/") else 6 :] in FILES
        ):
            p = FILES[path.split("/")[-1]]
            if path.startswith("/thumb/"):
                with Image.open(p) as im:
                    im.thumbnail((190, 135))
                    buf = io.BytesIO()
                    im.convert("RGB").save(buf, "JPEG")
                    return self.send(buf.getvalue(), "image/jpeg")
        elif re.fullmatch(
            r"/out/[0-9]{8}-[0-9]{6}-[a-f0-9]{5}/[\w-]+\.(png|gif|json)", path
        ):
            p = OUT / path[5:]
        else:
            return self.send_error(404)
        if not p.is_file():
            return self.send_error(404)
        self.send(p.read_bytes(), mimetypes.guess_type(p.name)[0])

    def do_POST(self):
        if (
            self.path not in ("/render", "/export", "/upscale")
            or self.headers.get("Origin") != "http://127.0.0.1:8765"
            or self.headers.get("Content-Type") != "application/json"
        ):
            return self.send_error(403)
        try:
            size = int(self.headers["Content-Length"])
            if size > 16000000:
                raise ValueError("Reference too large")
            cfg = json.loads(self.rfile.read(size))
            if self.path == "/upscale":
                with lock:
                    if "source" in cfg:
                        if not re.fullmatch(
                            r"[0-9]{8}-[0-9]{6}-[a-f0-9]{5}", cfg["source"]
                        ):
                            raise ValueError("Invalid run")
                        src = OUT / cfg["source"] / "game.png"
                    else:
                        src = io.BytesIO(base64.b64decode(cfg["image"].split(",")[1]))
                    with Image.open(src) as im:
                        if getattr(im, "n_frames", 1) > 1:
                            raise ValueError("Use a single image or a PNG sprite sheet")
                        result = upscale(
                            im, cfg["scale"], cfg["restore"], cfg.get("label", "")
                        )
                return self.send(result)
            if not 16 <= cfg["width"] <= 1024 or not 20 <= cfg["ms"] <= 2000:
                raise ValueError("Check width and frame time")
            if cfg["crop"]:
                x, y, X, Y = cfg["crop"]
                with Image.open(FILES[cfg["scan"]]) as source:
                    if not (
                        0 <= x < X <= source.width
                        and 0 <= y < Y <= source.height
                        and 0.1 < (X - x) / (Y - y) < 12
                    ):
                        raise ValueError("Choose a larger crop")
            with lock:
                if self.path == "/export":
                    if not re.fullmatch(
                        r"[0-9]{8}-[0-9]{6}-[a-f0-9]{5}", cfg["source"]
                    ):
                        raise ValueError("Invalid run")
                    src = OUT / cfg["source"]
                    recipe = json.loads((src / "recipe.json").read_text())
                    recipe.update(
                        {k: cfg[k] for k in ("width", "ms", "key", "motion", "source")}
                    )
                    result = time.strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:5]
                    dest = OUT / result
                    dest.mkdir()
                    for name in (
                        "master.png",
                        "4x.png",
                        "1.png",
                        "2.png",
                        "prompt.json",
                    ):
                        if (src / name).exists():
                            shutil.copyfile(src / name, dest / name)
                    (dest / "recipe.json").write_text(json.dumps(recipe, indent=2))
                    export(dest, recipe)
                else:
                    result = render(cfg)
            self.send(result)
        except Exception as e:
            self.send(str(e), status=400)


if __name__ == "__main__":
    print("http://127.0.0.1:8765", len(FILES), "scans", flush=True)
    ThreadingHTTPServer(("127.0.0.1", 8765), Handler).serve_forever()
