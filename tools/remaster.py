#!/usr/bin/env python3
# /// script
# requires-python = ">=3.11,<3.14"
# dependencies = ["numpy>=2", "pillow>=10.1", "torch==2.8.0"]
# [tool.uv.sources]
# torch = { index = "pytorch-cpu" }
# [[tool.uv.index]]
# name = "pytorch-cpu"
# url = "https://download.pytorch.org/whl/cpu"
# explicit = true
# ///
"""Build a local 4x art sample from GAME.BLB: uv run tools/remaster.py

Only the two public model checkpoints are downloaded. No game data is sent.
For CUDA, run with a Python environment containing a CUDA build of PyTorch.
"""
import argparse
import hashlib
import io
import json
import struct
import sys
import urllib.request
from pathlib import Path

import numpy as np
import torch
from PIL import Image, ImageDraw, ImageFilter, ImageFont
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
MODELS = {
    'realesr-general-x4v3': '8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292',
    'realesr-general-wdn-x4v3': '1641f8c4464b9f097c9fdda5589273713f67cf59f3d909e0bd688f0cee269dca',
}


def checkpoint(name):
    path = ROOT / '.cache' / 'hd-poc' / f'{name}.pth'
    if path.exists():
        data = path.read_bytes()
    else:
        url = f'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/{path.name}'
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != MODELS[name]:
        raise ValueError(f'Unexpected model checksum: {path.name}')
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return torch.load(io.BytesIO(data), map_location='cpu', weights_only=True)['params']


def network(device):
    # Real-ESRGAN SRVGGNetCompact: predict the residual over nearest neighbour.
    # Interpolate weights toward the weaker denoiser to retain the clay texture.
    strong, weak = map(checkpoint, MODELS)
    layers = []
    for i in range(33):
        layers.extend([nn.Conv2d(3 if i == 0 else 64, 64, 3, padding=1), nn.PReLU(64)])
    model = nn.Sequential(*layers, nn.Conv2d(64, 3 * SCALE**2, 3, padding=1), nn.PixelShuffle(SCALE))
    model.load_state_dict({k.removeprefix('body.'): v.lerp(weak[k], .55) for k, v in strong.items()})
    return model.eval().to(device=device, memory_format=torch.channels_last)


@torch.inference_mode()
def upscale(model, image, *, sprite):
    # Only transparent or opaque source pixels; PSX blend flags are not alpha.
    rgba = np.asarray(image)
    pad = 12
    padded = np.pad(rgba, ((pad, pad), (pad, pad), (0, 0)), mode='constant' if sprite else 'reflect')
    rgb, mask = padded[:, :, :3], padded[:, :, 3:]
    if mask.all():
        batch = rgb[None]
    else:
        # Predict the same image against black, white and a neutral matte.
        # Feeding zero-filled transparent RGB directly creates dark fringes.
        batch = np.stack([np.where(mask, rgb, bg) for bg in (0, 255, 100)] + [np.broadcast_to(mask, rgb.shape)])
    x = torch.from_numpy(batch).permute(0, 3, 1, 2).to(next(model.parameters()).device, torch.float32) / 255
    result = model(x) + F.interpolate(x, scale_factor=SCALE, mode='nearest')
    edge = pad * SCALE
    out = result[:, :, edge:-edge, edge:-edge].clamp_(0, 1).permute(0, 2, 3, 1).cpu().numpy()
    if len(out) == 1:
        return Image.fromarray(np.rint(out[0] * 255).astype('uint8')).convert('RGBA')

    black, white, neutral, silhouette = out
    # White - black = 1 - coverage for a linear composite. The neural estimates
    # disagree slightly; constrain them to the source silhouette at thin edges.
    coverage = np.clip(1 - (white - black).mean(axis=2, keepdims=True), 0, 1)
    color = (black + white - (1 - coverage)) / (2 * np.maximum(.2, coverage))
    color = .5 * (neutral + color.clip(0, 1))
    alpha = .6 * coverage[:, :, 0] + .4 * silhouette.mean(axis=2)
    soft = Image.fromarray(mask[:, :, 0]).resize((result.shape[3], result.shape[2]), Image.Resampling.BICUBIC)
    soft = np.asarray(soft.filter(ImageFilter.GaussianBlur(1.35)), dtype=np.float32)[edge:-edge, edge:-edge] / 255
    alpha = np.clip((alpha - .05) / .9, 0, 1).clip(2 * soft - 1, 2 * soft)
    return Image.fromarray(np.rint(np.dstack((color, alpha)) * 255).astype('uint8'))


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


def sprites(blb):
    level = blb.level('PHRO')
    source = {}
    for segment in (blb.shared_segment(level), blb.map_segment(level, 0)):
        for key, data, _ in read_toc(segment.get(600)):
            if key in SPRITES:
                source[key] = data
    for key, name in SPRITES.items():
        info, images = parse_sprite(source[key])
        palette = info.pop('palette')
        info.pop('leftover')
        colors = np.array([[(c >> s & 31) * 255 // 31 for s in (0, 5, 10)] + [255 if c else 0]
                           for c in palette], dtype=np.uint8)
        stp = np.array([255 if c & 0x8000 else 0 for c in palette], dtype=np.uint8)
        info.update(name=name, id=f'{key:08X}', level='PHRO', stage=1)
        for i, (w, h, pixels) in enumerate(images):
            indices = np.frombuffer(pixels, dtype=np.uint8).reshape(h, w)
            yield info, i, Image.fromarray(colors[indices]), Image.fromarray(stp[indices])


def backdrop(blb, code, number, index):
    # Assemble the entire layer BEFORE inference, not independent 16x16 tiles.
    # Keep the scene's uniform tint separate so it isn't baked into the art.
    stage = Stage(blb, blb.level(code), number - 1)
    layer = stage.layers[index]
    width, height, pixels = stage.atlas()
    atlas = Image.frombytes('RGBA', (width, height), pixels)
    image = Image.new('RGBA', (layer['w'] * TILE, layer['h'] * TILE))
    tints = set()
    for i, (cell,) in enumerate(struct.iter_unpack('<H', layer['tiles'])):
        n = cell & 0x7FF
        if not n:
            continue
        tints.add(tuple(layer['tints'][cell >> 12]))
        x, y = (n % ATLAS_COLS) * TILE, (n // ATLAS_COLS) * TILE
        image.paste(atlas.crop((x, y, x + TILE, y + TILE)), ((i % layer['w']) * TILE, (i // layer['w']) * TILE))
    if len(tints) != 1 or image.getchannel('A').histogram()[254]:
        raise ValueError(f'{code} layer {index}: sample requires a uniform tint and no blend flags')
    return image, dict(level=code, stage=number, layer=index, tint=tints.pop(), size=image.size,
                       origin_tiles=[layer['x'], layer['y']], scroll=[layer['scroll_x'], layer['scroll_y']])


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
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--blb', type=Path, default=ROOT / 'disks/blb/GAME.BLB')
    parser.add_argument('--out', type=Path, default=ROOT / 'output/hd-poc')
    parser.add_argument('--promo', type=Path, help='promo_cd folder: use photographed materials and native HD logo')
    parser.add_argument('--device', choices=('cuda', 'cpu'), default='cuda' if torch.cuda.is_available() else 'cpu')
    args = parser.parse_args()
    blb = Blb.open(args.blb)
    materials = promo_materials(args.promo) if args.promo else {}
    if args.device == 'cpu':
        torch.set_num_threads(min(6, torch.get_num_threads()))
    model = network(args.device)
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    print(f'Real-ESRGAN x{SCALE} on {args.device} -> {out}')
    manifest = dict(scale=SCALE, frame_units='source pixels', hold_units='50 Hz ticks', sprites=[], backgrounds=[])
    if args.promo:
        logo = official_logo(args.promo)
        logo.save(out / 'logo.png')
        manifest['logo'] = dict(file='logo.png', size=logo.size, scale=1, source='SkullMonkeysOfficial.BMP')
    originals, enhanced = [], []
    for info, i, low, stp in sprites(blb):
        folder = out / 'sprites' / info['id']
        if i == 0:
            folder.mkdir(parents=True, exist_ok=True)
            info['images'] = []
            manifest['sprites'].append(info)
        high = restore_detail(low, upscale(model, low, sprite=True))
        if materials:
            high = apply_material(high, info['name'], *materials)
            info['material'] = 'promo_cd'
        path = folder / f'{i:03}.png'
        high.save(path)
        entry = dict(file=path.relative_to(out).as_posix())
        if stp.getbbox():
            mask = folder / f'{i:03}.stp.png'
            stp.resize(high.size, Image.Resampling.NEAREST).save(mask)
            entry['stp'] = mask.relative_to(out).as_posix()
        info['images'].append(entry)
        if i == 0:
            originals.append((f"{info['name']}  /  original", low, high))
            enhanced.append((f"{info['name']}  /  HD", None, high))
    comparison(originals + enhanced, len(originals)).save(out / 'sprites.png')

    pairs = []
    (out / 'backgrounds').mkdir(exist_ok=True)
    for code, number, index, name, (x, y) in LAYERS:
        low, meta = backdrop(blb, code, number, index)
        high = restore_detail(low, upscale(model, low, sprite=False), backdrop=True)
        meta['file'] = f'backgrounds/{code}-{number}-{index}.png'
        high.save(out / meta['file'])
        manifest['backgrounds'].append(meta)
        rect = (x, y, x + 128, y + 80)
        detail = high.crop(tuple(n * SCALE for n in rect))
        pairs.extend([(f'{name}  /  original', low.crop(rect), detail), (f'{name}  /  HD', None, detail)])
    comparison(pairs, 2).save(out / 'backgrounds.png')
    (out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')


if __name__ == '__main__':
    main()
