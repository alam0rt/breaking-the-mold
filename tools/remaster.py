#!/usr/bin/env python3
# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = ["numpy>=2", "pillow>=10.1", "torch==2.8.0", "torchvision==0.23.0", "spandrel"]
# [tool.uv.sources]
# torch = { index = "pytorch-cu126" }
# torchvision = { index = "pytorch-cu126" }
# [[tool.uv.index]]
# name = "pytorch-cu126"
# url = "https://download.pytorch.org/whl/cu126"
# explicit = true
# ///
"""Build the game's art at 4x from GAME.BLB: uv run tools/remaster.py

  remaster.py                          a small sample, with comparison sheets
  remaster.py --levels PHRO,SCIE       all the art of these levels
  remaster.py --levels all --only backdrops

Colour comes from Real-HAT-GAN, transparency from Real-ESRGAN's small model.
Finished blocks are kept in .cache/hd-assets, so a run that was stopped goes on
where it was, and art that repeats is only made once. A graphics card with 4 GB
does about 10,000 source pixels a second; without one it is far too slow for
more than the sample. On NixOS set LD_LIBRARY_PATH=/run/opengl-driver/lib.

Only the public models are downloaded. No game data is sent.
"""
import argparse
import hashlib
import io
import json
import os
import struct
import sys
import urllib.request
from pathlib import Path

import numpy as np
import torch
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from spandrel import ModelLoader
from torch import nn
from torch.nn import functional as F

from blb_project import parse_sprite, read_toc

sys.path.insert(0, str(Path(__file__).resolve().parent / 'level_editor'))
from blb import Blb
from stage import ATLAS_COLS, TILE, Stage

ROOT = Path(__file__).resolve().parents[1]
SCALE = 4
SPRITES = {
    0x48204012: 'Klaymen', 0x60181A0C: 'Skullmonkey', 0x09406D8A: 'Checkpoint',
    0xB8700CA1: 'Clayball', 0xFA700CE7: 'Five-pack',
}
# Stage numbers are one-based. Crop coordinates are for the comparison only.
LAYERS = [
    ('SCIE', 1, 0, 'Science Center', (78, 16)),
    ('PHRO', 1, 7, 'Skullmonkey Gate', (28, 18)),
    ('CRYS', 1, 0, 'Shards', (80, 55)),
]
ESRGAN = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/'
MODELS = {
    'realesr-general-x4v3': (ESRGAN, '8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292'),
    'realesr-general-wdn-x4v3': (ESRGAN, '1641f8c4464b9f097c9fdda5589273713f67cf59f3d909e0bd688f0cee269dca'),
    'Real_HAT_GAN_sharper': ('https://huggingface.co/Acly/hat/resolve/main/',
                             '5800b67136006eb8cab3b4ed7c8d73b6a195bb18e6cc709b674f9aa069c00271'),
}
CACHE = ROOT / '.cache'
# Change this when a change to the code changes the pictures.
RECIPE = 'hat-2'
BLOCK = 128         # source pixels made at a time, and what the model sees around them
AROUND = 16
JOIN = 4            # neighbouring blocks are mixed over this many


def checkpoint(name):
    base, checksum = MODELS[name]
    path = CACHE / 'hd-poc' / f'{name}.pth'
    if path.exists():
        data = path.read_bytes()
    else:
        with urllib.request.urlopen(base + path.name, timeout=60) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != checksum:
        raise ValueError(f'Unexpected model checksum: {path.name}')
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return torch.load(io.BytesIO(data), map_location='cpu', weights_only=True)


def silhouette_network(device):
    # Real-ESRGAN SRVGGNetCompact: predict the residual over nearest neighbour.
    strong, weak = (checkpoint(n)['params'] for n in list(MODELS)[:2])
    layers = []
    for i in range(33):
        layers.extend([nn.Conv2d(3 if i == 0 else 64, 64, 3, padding=1), nn.PReLU(64)])
    model = nn.Sequential(*layers, nn.Conv2d(64, 3 * SCALE**2, 3, padding=1), nn.PixelShuffle(SCALE))
    model.load_state_dict({k.removeprefix('body.'): v.lerp(weak[k], .55) for k, v in strong.items()})
    return model.eval().to(device=device, memory_format=torch.channels_last)


def spread(rgb, mask):
    """Carry the colours at the edge of the art out under its transparent part,
    so that the model sees no edge there and makes no dark fringe."""
    pyramid = [(rgb * mask, mask)]
    while max(pyramid[-1][1].shape) > 1:
        colour, weight = (np.pad(a, [(0, n % 2) for n in a.shape[:2]] + [(0, 0)]) for a in pyramid[-1])
        h, w = weight.shape[:2]
        colour, weight = (a.reshape(h // 2, 2, w // 2, 2, -1).sum(axis=(1, 3)) for a in (colour, weight))
        scale = 1 / np.maximum(weight, 1)
        pyramid.append((colour * scale, weight * scale))
    filled = pyramid[-1][0] / np.maximum(pyramid[-1][1], 1e-6)
    for colour, weight in reversed(pyramid[:-1]):
        h, w = weight.shape[:2]
        coarse = np.stack([np.asarray(Image.fromarray(filled[:, :, c].astype(np.float32)).resize(
            (w + w % 2, h + h % 2), Image.Resampling.BILINEAR)) for c in range(3)], axis=2)[:h, :w]
        filled = colour + coarse * (1 - weight)
    return filled


def clean_edge(rgb, mask):
    """The outlines were cut out over black, which left dark pixels along them.
    Bring those that are much darker than the art just inside up towards it."""
    solid = mask[:, :, 0] > 0

    def near(values):
        padded = np.pad(values, [(1, 1), (1, 1)] + [(0, 0)] * (values.ndim - 2))
        h, w = values.shape[:2]
        return [padded[1 + dy:1 + dy + h, 1 + dx:1 + dx + w] for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dy or dx]
    edge = solid & ~np.logical_and.reduce(near(solid) + [solid])
    inner = (solid & ~edge)[:, :, None].astype(np.float32)
    count = sum(near(inner))
    around = sum(near(rgb * inner)) / np.maximum(count, 1)
    level, wanted = rgb.max(axis=2, keepdims=True), around.max(axis=2, keepdims=True)
    lift = ((.8 * wanted - level) / np.maximum(.35 * wanted, 1)).clip(0, 1) * (count > 0) * edge[:, :, None]
    return rgb + .85 * lift * (around - rgb)


class Upscaler:
    def __init__(self, device):
        self.device = device
        self.hat = ModelLoader(device).load_from_state_dict(checkpoint('Real_HAT_GAN_sharper')).model.eval()
        self.silhouette = silhouette_network(device)
        self.folder = CACHE / 'hd-assets' / RECIPE
        self.folder.mkdir(parents=True, exist_ok=True)
        self.made = self.reused = 0

    @torch.inference_mode()
    def run(self, model, pixels):
        x = torch.from_numpy(np.ascontiguousarray(pixels)).permute(2, 0, 1)[None].to(self.device, torch.float32) / 255
        y = model(x)
        if model is self.silhouette:
            y = y + F.interpolate(x, scale_factor=SCALE, mode='nearest')
        if not y.isfinite().all():
            raise RuntimeError('The model gave numbers that are not finite on this device.')
        return (y[0].clamp(0, 1).permute(1, 2, 0) * 255).round().byte().cpu().numpy()

    def __call__(self, source, *, backdrop=False):
        """One block of RGBA, whose alpha is 0 or 255, at 4x."""
        name = hashlib.sha256(b'%d %d %d ' % (backdrop, *source.size) + source.tobytes()).hexdigest()
        path = self.folder / name[:2] / f'{name}.png'
        if path.exists():
            self.reused += 1
            with Image.open(path) as image:
                return image.convert('RGBA')
        rgba = np.asarray(source)
        rgb, mask = rgba[:, :, :3], rgba[:, :, 3:]
        solid = mask.all()
        if not solid:
            rgb = np.rint(clean_edge(rgb.astype(np.float32), mask)).astype('uint8')
            source = Image.fromarray(np.dstack((rgb, mask)))
        colour = self.run(self.hat, rgb if solid else np.rint(spread(rgb.astype(np.float32), mask / np.float32(255))).astype('uint8'))
        if solid:
            alpha = np.full(colour.shape[:2], 255, 'uint8')
        else:
            guess = self.run(self.silhouette, np.broadcast_to(mask, rgb.shape)).mean(axis=2) / 255
            # Keep to the source's outline where it is thin.
            soft = Image.fromarray(mask[:, :, 0]).resize(guess.shape[::-1], Image.Resampling.BICUBIC)
            soft = np.asarray(soft.filter(ImageFilter.GaussianBlur(1.35)), dtype=np.float32) / 255
            alpha = np.rint(255 * np.clip((guess - .05) / .9, 0, 1).clip(2 * soft - 1, 2 * soft)).astype('uint8')
        image = restore_detail(source, Image.fromarray(np.dstack((colour, alpha))), backdrop=backdrop)
        path.parent.mkdir(exist_ok=True)
        partial = path.with_suffix(f'.{os.getpid()}')
        image.save(partial, 'PNG', compress_level=3)
        partial.replace(path)
        self.made += 1
        return image


def upscale_sprite(up, image):
    pad = 12
    padded = Image.new('RGBA', (image.width + 2 * pad, image.height + 2 * pad))
    padded.paste(image, (pad, pad))
    edge = pad * SCALE
    return up(padded).crop((edge, edge, edge + image.width * SCALE, edge + image.height * SCALE))


def blocks(image, wrap):
    """The parts of a layer that hold something, each with what is around it."""
    rgba = np.asarray(image)
    pad = AROUND + JOIN
    for axis, repeats in enumerate(wrap):
        width = [(0, 0)] * 3
        width[axis] = (pad, pad)
        rgba = np.pad(rgba, width, mode='wrap' if repeats else 'edge')
    size = BLOCK + 2 * pad
    for y in range(0, image.height, BLOCK):
        for x in range(0, image.width, BLOCK):
            part = rgba[y:y + size, x:x + size]
            if part[AROUND:-AROUND, AROUND:-AROUND, 3].any():
                # Transparent pixels have no colour: the same art gives the same block.
                yield x, y, Image.fromarray(np.where(part[:, :, 3:] > 0, part, 0).astype('uint8'))


def upscale_layer(up, image, wrap=(False, False)):
    """wrap: whether the layer repeats downwards, and sideways."""
    colour = np.zeros((image.height * SCALE, image.width * SCALE, 4), 'uint8')
    seam = 2 * JOIN * SCALE
    ramp = (np.arange(seam, dtype=np.float32) + .5) / seam
    for x, y, part in blocks(image, wrap):
        high = np.asarray(up(part, backdrop=True), dtype=np.float32)
        edge = AROUND * SCALE
        high = high[edge:-edge, edge:-edge]
        # Each block reaches JOIN pixels over its neighbours and fades in over
        # what the ones above and to the left have already drawn there.
        top, left = y * SCALE - JOIN * SCALE, x * SCALE - JOIN * SCALE
        weight = np.ones(high.shape[:2], np.float32)
        if y:
            weight[:seam] *= ramp[:, None]
        if x:
            weight[:, :seam] *= ramp
        y0, x0 = max(top, 0), max(left, 0)
        under = colour[y0:top + high.shape[0], x0:left + high.shape[1]]
        high = high[y0 - top:y0 - top + under.shape[0], x0 - left:x0 - left + under.shape[1]]
        weight = weight[y0 - top:, x0 - left:][:under.shape[0], :under.shape[1], None]
        # An empty neighbour drew nothing, and there is nothing to fade from.
        weight = np.where(under[:, :, 3:] == 0, 1, weight)
        under[:] = np.rint(under * (1 - weight) + high * weight)
    return Image.fromarray(colour)


def official_logo(folder):
    """Remove the black matte at native resolution, without neural processing."""
    with Image.open(folder / 'Logos and Font/SkullMonkeysOfficial.BMP') as source:
        rgb = np.asarray(source.convert('RGB'), dtype=np.float32)
    level = rgb.max(axis=2)
    # Keep the lettering opaque inside. Estimate edge coverage from nearby
    # foreground brightness, limiting the influence of highlights and shadows.
    solid = Image.fromarray((level > 11).astype('uint8') * 255).filter(ImageFilter.MinFilter(5))
    peak = Image.fromarray(level.astype('uint8')).filter(ImageFilter.MaxFilter(7))
    coverage = (level - 6) / (np.asarray(peak).clip(45, 120) - 6)
    # Alpha cannot be lower than the brightest channel of premultiplied RGB.
    alpha = np.where(np.asarray(solid), 255, np.rint(255 * coverage).clip(level, 255))
    straight = np.rint(rgb * (255 / np.maximum(1, alpha))[:, :, None])
    return Image.fromarray(np.dstack((straight, alpha)).astype('uint8'))


def promo_materials(folder):
    """Sample the photographed puppets, not the green screen or studio lighting."""
    with Image.open(folder / 'Characters/KLAYMEN.JPG') as photo:
        shirt = np.asarray(photo.crop((661, 672, 750, 712)), dtype=np.float32).mean(axis=(0, 1))
        clay = photo.crop((586, 749, 626, 872))
    with Image.open(folder / 'Promo Photos/TwoMenacingMonkeys.tif') as photo:
        fur = photo.crop((130, 730, 302, 972))

    def detail(patch, strength):
        gray = patch.convert('L')
        grain = np.asarray(gray, dtype=np.float32) - np.asarray(gray.filter(ImageFilter.GaussianBlur(2)))
        return strength * (grain / max(1, grain.std())).clip(-2, 2)

    return detail(clay, 8), detail(fur, 12), shirt / shirt[0]


def restore_detail(source, image, *, backdrop=False):
    """Restore source contrast lost to denoising without changing the matte."""
    pixels = np.array(image)
    rgb = pixels[:, :, :3].astype(np.float32)
    alpha = pixels[:, :, 3] / np.float32(255)
    light = np.asarray(image.convert('L'), dtype=np.float32)

    def pool(values):
        return values.reshape(source.height, SCALE, source.width, SCALE).mean(axis=(1, 3))

    # Measure how much lighter or darker the model made each source pixel.
    # Back-project only luminance: leave colour and silhouette to the HD pass.
    coverage = pool(alpha)
    original = np.asarray(source.convert('L'), dtype=np.float32)
    error = original - pool(light * alpha) / np.maximum(coverage, .05)
    error[np.asarray(source.getchannel('A')) == 0] = 0
    correction = error.clip(-38, 38) * np.minimum(coverage * 2, 1)
    correction = Image.fromarray(correction).resize(image.size, Image.Resampling.BICUBIC)

    # Normalize the blur by coverage so transparent pixels can't create halos.
    radius = 2.8 if backdrop else 1.55

    def blur(values):
        plane = Image.fromarray(np.rint(values).astype('uint8'))
        return np.asarray(plane.filter(ImageFilter.GaussianBlur(radius)), dtype=np.float32)

    local = blur(light * alpha) / np.maximum(blur(pixels[:, :, 3]) / 255, .1)
    contrast = light - local
    detail = .95 * np.asarray(correction) + .7 * contrast.clip(-24, 24)
    if backdrop:
        # Keep clouds and distant gradients soft without suppressing hard edges.
        detail *= (np.abs(contrast) / 9).clip(.35, 1)
    # At the outline, contrast with what isn't there would draw a dark line.
    inside = (2.2 * blur(pixels[:, :, 3]) / 255 - 1.2).clip(0, 1)
    detail = np.where(detail < 0, detail * inside, detail)
    rgb += (detail * np.minimum(alpha * 2, 1))[:, :, None]
    pixels[:, :, :3] = np.rint(rgb.clip(0, 255))
    return Image.fromarray(pixels)


def apply_material(image, name, clay, fur, shirt):
    # Use a fixed phase across frames, never new noise per picture.
    pixels = np.array(image)
    rgb = pixels[:, :, :3].astype(np.float32)
    grain = clay
    if name == 'Klaymen':
        red = ((rgb[:, :, :1] - 1.6 * rgb[:, :, 1:2]) / 30).clip(0, 1)
        rgb += .85 * red * (rgb[:, :, :1] * shirt - rgb)
    elif name == 'Skullmonkey':
        grain = fur
    else:
        grain = .7 * clay
    h, w = rgb.shape[:2]
    tile = np.pad(grain, ((0, max(0, h - grain.shape[0])), (0, max(0, w - grain.shape[1]))), mode='reflect')
    texture = tile[:h, :w]
    if name == 'Skullmonkey':
        # The orange ball in the monkey's hands isn't fur.
        orange = ((rgb[:, :, 0] - rgb[:, :, 1] - 38) / 38).clip(0, 1)
        texture = texture * (1 - .8 * orange)
    rgb += texture[:, :, None] * (rgb / 90).clip(.2, 1)
    pixels[:, :, :3] = np.rint(rgb.clip(0, 255))
    return Image.fromarray(pixels)


def sprites(blb, levels, wanted=None):
    """Every different sprite once: some have one ID and other pictures or colours in other levels."""
    seen, ids = set(), set()
    for level in levels:
        segments = [(0, blb.shared_segment(level))]
        for i in range(level.stage_count):
            segments += [(i + 1, blb.tileset_segment(level, i)), (i + 1, blb.map_segment(level, i))]
        for stage, segment in segments:
            for key, data, _ in read_toc(segment.get(600) or b"") or ():
                digest = hashlib.sha256(data).hexdigest()
                if digest in seen or wanted and key not in wanted:
                    continue
                seen.add(digest)
                try:
                    parsed = parse_sprite(data)
                except struct.error:
                    parsed = None
                if not parsed:
                    print(f'{level.id} {key:08X}: not a plain sprite, left out')
                    continue
                info, images = parsed
                name = f'{key:08X}' if key not in ids else f'{key:08X}-{digest[:6]}'
                ids.add(key)
                palette = info.pop('palette')
                info.pop('leftover')
                colors = np.array([[(c >> s & 31) * 255 // 31 for s in (0, 5, 10)] + [255 if c else 0]
                                   for c in palette], dtype=np.uint8)
                stp = np.array([255 if c & 0x8000 else 0 for c in palette], dtype=np.uint8)
                info.update(id=f'{key:08X}', folder=f'sprites/{name}', level=level.id, stage=stage)
                if key in SPRITES:
                    info['name'] = SPRITES[key]
                pictures = []
                for w, h, pixels in images:
                    indices = np.frombuffer(pixels, dtype=np.uint8).reshape(h, w)
                    pictures.append((Image.fromarray(colors[indices]), Image.fromarray(stp[indices])))
                yield info, pictures


def backdrops(blb, level, number, only=None):
    # Assemble the entire layer BEFORE inference, not independent 16x16 tiles.
    # Keep the scene's tints separate so they aren't baked into the art.
    stage = Stage(blb, level, number - 1)
    width, height, pixels = stage.atlas()
    atlas = np.frombuffer(bytes(pixels), np.uint8).reshape(height // TILE, TILE, ATLAS_COLS, TILE, 4)
    atlas = atlas.swapaxes(1, 2).reshape(-1, TILE, TILE, 4)
    for index, layer in enumerate(stage.layers):
        if only is not None and index != only or layer['skip'] or layer['blend'] == 3:
            continue
        cells = np.frombuffer(layer['tiles'], '<u2').reshape(layer['h'], layer['w'])
        numbers = cells & 0xFFF
        if not numbers.any():
            continue
        art = atlas[numbers].swapaxes(1, 2).reshape(layer['h'] * TILE, layer['w'] * TILE, 4).copy()
        # The tile sheet marks pixels that blend with an alpha of 254.
        blend = (art[:, :, 3] == 254).astype('uint8') * 255
        art[blend > 0, 3] = 255
        used = sorted(set((cells[numbers > 0] >> 12).tolist()))
        info = dict(level=level.id, stage=number, layer=index, size=[art.shape[1], art.shape[0]],
                    origin_tiles=[layer['x'], layer['y']], span_tiles=[layer['span_w'], layer['span_h']],
                    scroll=[layer['scroll_x'], layer['scroll_y']], priority=layer['priority'],
                    blend=layer['blend'], tint=layer['tints'][used[0]])
        if len(used) > 1:
            info.pop('tint')
            info.update(tints=layer['tints'], tint_cells=[row.tobytes().hex() for row in (cells >> 12).astype('uint8')])
        # Only a layer that fills its span meets itself at its own edge.
        wrap = [bool(layer['wrap_y']) and layer['span_h'] == layer['h'],
                bool(layer['wrap_x']) and layer['span_w'] == layer['w']]
        yield info, Image.fromarray(art), Image.fromarray(blend), wrap


def smooth_mask(mask):
    """A mask at 4x with round corners instead of steps."""
    big = mask.resize((mask.width * SCALE, mask.height * SCALE), Image.Resampling.BICUBIC)
    return big.filter(ImageFilter.GaussianBlur(1.35)).point(lambda v: 255 * (v > 127))


def comparison(pairs, columns):
    # Identical magnification, no scaling of the HD image in the proof sheet.
    widths = [max(164, im.width) + 32 for _, _, im in pairs[:columns]]
    h = max(im.height for _, _, im in pairs) + 52
    rows = len(pairs) // columns
    page = Image.new('RGB', (sum(widths), h * rows), '#192127')
    draw = ImageDraw.Draw(page)
    font = ImageFont.load_default(size=15)
    for i, (name, low, high) in enumerate(pairs):
        row, col = divmod(i, columns)
        x, y, w = sum(widths[:col]), row * h, widths[col]
        draw.text((x + 16, y + 14), name, font=font, fill='#a5d8cc')
        draw.line((x + 16, y + 36, x + w - 16, y + 36), fill='#405358')
        im = high if low is None else low.resize(high.size, Image.Resampling.NEAREST)
        page.paste(im, (x + (w - im.width) // 2, y + h - 12 - im.height), im)
    return page


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--blb', type=Path, default=ROOT / 'disks/blb/GAME.BLB')
    parser.add_argument('--out', type=Path, default=ROOT / 'output/hd-assets')
    parser.add_argument('--levels', help='level codes with commas between them, or all; without it, a small sample')
    parser.add_argument('--only', choices=('sprites', 'backdrops'))
    parser.add_argument('--plan', action='store_true', help='only count the work')
    parser.add_argument('--promo', type=Path, help='promo_cd folder: use photographed materials and native HD logo')
    parser.add_argument('--cache', type=Path, default=CACHE)
    parser.add_argument('--device', choices=('cuda', 'cpu'), default='cuda' if torch.cuda.is_available() else 'cpu')
    args = parser.parse_args()
    globals()['CACHE'] = args.cache
    blb = Blb.open(args.blb)
    levels = blb.levels if args.levels == 'all' else [blb.level(c) for c in (args.levels or 'PHRO').split(',')]
    out = args.out

    def layers():
        if args.levels:
            for level in levels:
                for number in range(1, level.stage_count + 1):
                    yield from ((*found, None) for found in backdrops(blb, level, number))
        else:
            for code, number, index, name, crop in LAYERS:
                yield from ((*found, (name, crop)) for found in backdrops(blb, blb.level(code), number, index))

    wanted = None if args.levels else SPRITES
    if args.plan:
        work = {'sprites': set(), 'backdrops': set()}
        area = dict.fromkeys(work, 0)

        def count(kind, picture):
            digest = hashlib.sha256(repr(picture.size).encode() + picture.tobytes()).digest()
            if digest not in work[kind]:
                work[kind].add(digest)
                area[kind] += picture.width * picture.height
        for _, pictures in sprites(blb, levels, wanted) if args.only != 'backdrops' else ():
            for low, _ in pictures:
                count('sprites', Image.new('L', (low.width + 24, low.height + 24)) if not low.width else
                      low.crop((-12, -12, low.width + 12, low.height + 12)))
        for _, low, _, wrap, _ in layers() if args.only != 'sprites' else ():
            for _, _, part in blocks(low, wrap):
                count('backdrops', part)
        for kind in work:
            print(f'{kind}: {len(work[kind])} pictures, {area[kind] / 1e6:.1f} million pixels, '
                  f'about {area[kind] / 1e4 / 3600:.1f} hours at 10,000 a second')
        return

    materials = promo_materials(args.promo) if args.promo else {}
    if args.device == 'cpu':
        torch.set_num_threads(min(6, torch.get_num_threads()))
    up = Upscaler(args.device)
    out.mkdir(parents=True, exist_ok=True)
    print(f'Real-HAT-GAN x{SCALE} on {args.device} -> {out}', flush=True)
    manifest = dict(scale=SCALE, frame_units='source pixels', hold_units='50 Hz ticks', sprites=[], backgrounds=[])
    # Runs for different levels, or for one kind of art, share a folder.
    listing = out / 'manifest.json'
    if args.levels and listing.exists():
        manifest = json.loads(listing.read_text())
    if args.promo:
        logo = official_logo(args.promo)
        logo.save(out / 'logo.png')
        manifest['logo'] = dict(file='logo.png', size=logo.size, scale=1, source='SkullMonkeysOfficial.BMP')

    def finish(kind, info, keys):
        manifest[kind] = [old for old in manifest[kind] if any(old[k] != info[k] for k in keys)] + [info]
        partial = listing.with_suffix('.part')
        partial.write_text(json.dumps(manifest, indent=1) + '\n')
        partial.replace(listing)

    originals, enhanced = [], []
    for info, pictures in sprites(blb, levels, wanted) if args.only != 'backdrops' else ():
        folder = out / info['folder']
        folder.mkdir(parents=True, exist_ok=True)
        info['images'] = []
        for i, (low, stp) in enumerate(pictures):
            entry = {}
            if low.width and low.height:
                high = upscale_sprite(up, low)
                if materials and 'name' in info:
                    high = apply_material(high, info['name'], *materials)
                    info['material'] = 'promo_cd'
                high.save(folder / f'{i:03}.png', compress_level=3)
                entry['file'] = f"{info['folder']}/{i:03}.png"
                if stp.getbbox():
                    smooth_mask(stp).save(folder / f'{i:03}.stp.png')
                    entry['stp'] = f"{info['folder']}/{i:03}.stp.png"
                if i == 0 and not args.levels:
                    originals.append((f"{info['name']}  /  original", low, high))
                    enhanced.append((f"{info['name']}  /  HD", None, high))
            info['images'].append(entry)
        finish('sprites', info, ['folder'])
        print(f"{info['level']} sprite {info['id']}: {len(pictures)} pictures", flush=True)

    pairs, done = [], {}
    (out / 'backgrounds').mkdir(exist_ok=True)
    for info, low, blend, wrap, sample in layers() if args.only != 'sprites' else ():
        name = f"backgrounds/{info['level']}-{info['stage']}-{info['layer']}"
        digest = hashlib.sha256(low.tobytes() + blend.tobytes() + repr((low.size, wrap)).encode()).digest()
        if digest in done:
            info.update(done[digest])      # the same art as an earlier layer's
        else:
            high = upscale_layer(up, low, wrap)
            files = dict(file=f'{name}.png')
            high.save(out / files['file'], compress_level=3)
            if blend.getbbox():
                files['stp'] = f'{name}.stp.png'
                smooth_mask(blend).save(out / files['stp'])
            done[digest] = files
            info.update(files)
            if sample:
                title, (x, y) = sample
                rect = (x, y, x + 128, y + 80)
                detail = high.crop(tuple(n * SCALE for n in rect))
                pairs.extend([(f'{title}  /  original', low.crop(rect), detail), (f'{title}  /  HD', None, detail)])
        finish('backgrounds', info, ['level', 'stage', 'layer'])
        print(f'{name}: {low.width}x{low.height}, blocks made {up.made}, taken from the cache {up.reused}', flush=True)
    if originals:
        comparison(originals + enhanced, len(originals)).save(out / 'sprites.png')
    if pairs:
        comparison(pairs, 2).save(out / 'backgrounds.png')


if __name__ == '__main__':
    main()
