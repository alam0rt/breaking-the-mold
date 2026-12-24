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
"""Make an HD pack for the PC port from your own copy of the game.

  uv run tools/hdpack.py settings hdpack.toml                 write the settings, to change them
  uv run tools/hdpack.py list  --game 'Skullmonkeys.bin'      what would be made
  uv run tools/hdpack.py build --game 'Skullmonkeys.bin' --settings hdpack.toml

--game is an image of the disc (.bin, .cue, .img or .iso) or GAME.BLB alone. The
pack goes to the port's own folder unless --out names another. Finished pictures
are kept: a run that was stopped goes on where it was, and only what the settings
change is made again.

Nothing of the game comes with this tool, and nothing of yours leaves the
computer: only the public models are fetched. Do not share the pack; it is made
of the game's art. Needs ffmpeg. A graphics card is wanted but not required.
"""
import argparse
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import tomllib
from pathlib import Path

DEFAULTS = '''# Settings of the HD pack. Run "hdpack.py build" again after a change.

[pictures]              # loading screens, Game Over, notices and credits
make = "clean"          # "clean" = 320x256 in 24-bit colour, without the compression; "hd" = 1280x1024; "off"
keep_colours = true     # light and colour exactly as on the disc; only finer detail is new

[sprites]               # characters, enemies, pickups and everything else that moves
make = "clean"          # "clean" = their own size, in 24-bit colour; "off"

[backgrounds]           # the levels' tiles
make = "clean"          # "clean" (needs a model of your own, see tools/restore.py) or "off"

[films]                 # needs an image of the disc
make = "off"            # "clean" = 320x240 in 24-bit colour, without the compression; "off"

[device]
use = "auto"            # "auto", "cuda" or "cpu" (slow: minutes for each picture)
'''
CHOICES = {('pictures', 'make'): ('clean', 'hd', 'off'), ('pictures', 'keep_colours'): (True, False),
           ('sprites', 'make'): ('clean', 'off'), ('backgrounds', 'make'): ('clean', 'off'), ('films', 'make'): ('clean', 'off'),
           ('device', 'use'): ('auto', 'cuda', 'cpu')}
RECIPE = 1              # change this when a change to the code changes the pictures
W, H, SCALE = 320, 256, 4
SECTOR = 2048


# ---- the player's copy --------------------------------------------------------

class Disc:
    """Files in the root directory of a disc image, raw or plain."""
    def __init__(self, path):
        if path.suffix.lower() == '.cue':
            name = re.search(r'FILE\s+"?(.+?)"?\s+BINARY', path.read_text(errors='replace'), re.I)
            if not name:
                raise SystemExit(f'{path} names no BINARY file.')
            path = path.parent / Path(name[1]).name
        self.path, self.f = path, open(path, 'rb')
        self.raw = self.f.read(12) == b'\0' + b'\xff' * 10 + b'\0'
        volume = self.sector(16)
        if volume[1:6] != b'CD001':
            raise SystemExit(f'{path} is neither a disc image nor GAME.BLB.')
        first, size = struct.unpack_from('<I4xI', volume, 158)
        self.files = {}
        for s in range(first, first + (size + SECTOR - 1) // SECTOR):
            block, at = self.sector(s), 0
            while at < SECTOR and block[at]:
                name = block[at + 33:at + 33 + block[at + 32]].decode('ascii', 'replace').split(';')[0]
                self.files[name] = struct.unpack_from('<I4xI', block, at + 2)
                at += block[at]

    def sector(self, n):
        self.f.seek(n * (2352 if self.raw else SECTOR) + (24 if self.raw else 0))
        return self.f.read(SECTOR)

    def read(self, name):
        if name not in self.files:
            raise SystemExit(f'There is no {name} on {self.path}. Is it Skullmonkeys?')
        first, size = self.files[name]
        if not self.raw:
            self.f.seek(first * SECTOR)
            data = self.f.read(size)
        else:
            data = b''.join(self.sector(first + i) for i in range((size + SECTOR - 1) // SECTOR))[:size]
        if len(data) != size:
            raise SystemExit(f'{self.path} ends too early.')
        return data


def read_blb(path):
    if not path.is_file():
        raise SystemExit(f'There is no {path}.')
    return path.read_bytes() if path.suffix.lower() == '.blb' else Disc(path).read('GAME.BLB')


def is_picture(data):
    return len(data) > 8 and struct.unpack_from('<H', data, 2)[0] == 0x3800 and data[6:8] in (b'\2\0', b'\3\0')


def pictures(blb):
    """Every still of the game: (name, the bytes the port hands to its decoder)."""
    def part(sector, count):
        return blb[sector * SECTOR:(sector + count) * SECTOR]
    # The table is not at the same place in every version. PIRA is always its first entry.
    start = blb.find(b'PIRA\0', 0xC00, 0xE00) - 7
    if start < 0:
        raise SystemExit('This GAME.BLB has no table of loading screens that I know.')
    for i in range(40):
        sector, count = struct.unpack_from('<HH', blb, start + 16 * i)
        data = part(sector, count)
        if not count or not is_picture(data):
            break
        yield re.sub(r'\W', '', blb[start + 16 * i + 7:][:4].decode('ascii', 'replace')), data
    # The credits: a table of pages, each with its size and place.
    for at in range(start + 16 * i, 0xF30, 4):
        sector, count = struct.unpack_from('<HH', blb, at)
        data = part(sector, count)
        if not count or len(data) < 1024 or not 2 <= data[0] <= 64 or data[1:4] != b'\0\0\0':
            continue
        pages = [struct.unpack_from('<II', data, 8 + 12 * k) for k in range(data[0])]
        if all(a + n <= len(data) and is_picture(data[a:a + n]) for n, a in pages):
            yield from ((f'credits{k + 1:02}', data[a:a + n]) for k, (n, a) in enumerate(pages))


def key(data):
    """64-bit FNV-1a, as in port/spec/hd_pack.c."""
    h = 0xcbf29ce484222325
    for b in data:
        h = (h ^ b) * 0x100000001b3 & 0xffffffffffffffff
    return f'{h:016x}'


def decode(frames, w, h, flags=()):
    """PlayStation pictures, by way of ffmpeg, which wants them as a film."""
    import numpy as np
    parts = [[data[i:i + 2016].ljust(2016, b'\0') for i in range(0, len(data), 2016)] for data in frames]
    parts.append(parts[-1])                     # it only shows a frame when the next one comes
    with tempfile.NamedTemporaryFile(suffix='.str') as f:
        n = 0
        for k, pieces in enumerate(parts, 1):
            for i, piece in enumerate(pieces):
                f.write(b'\0' + b'\xff' * 10 + b'\0' + bytes([0, 2, n % 75, 2]) + bytes([1, 1, 0x48, 0]) * 2
                        + struct.pack('<IHHIIHH', 0x80010160, i, len(pieces), k, 2016 * len(pieces), w, h)
                        + pieces[0][:8] + bytes(4) + piece + bytes(280))
                n += 1
        f.flush()
        done = subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-f', 'psxstr', '-i', f.name, '-fps_mode', 'passthrough',
                               '-frames:v', str(len(frames)), *flags, '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'],
                              capture_output=True)
    if len(done.stdout) != len(frames) * w * h * 3:
        raise SystemExit('ffmpeg could not read a picture: ' + done.stderr.decode(errors='replace')[:300])
    return np.frombuffer(done.stdout, np.uint8).reshape(len(frames), h, w, 3)


def film_frames(disc, name):
    """The compressed frames of a film, as the port puts them together."""
    first, size = disc.files[name]
    frames, parts = [], {}
    for n in range(first, first + (size + SECTOR - 1) // SECTOR):
        s = disc.sector(n)
        if s[:4] != b'\x60\x01\x01\x80':
            continue
        part, count, number = struct.unpack_from('<HHI', s, 4)
        if part == 0:
            parts = {}
        parts[part] = s[32:32 + 2016]
        if part == count - 1 and len(parts) == count:
            if number != len(frames) + 1:
                raise SystemExit(f'{name}: frame {len(frames) + 1} is missing on this disc image.')
            frames.append(b''.join(parts[i] for i in range(count)))
    return frames


def scenes(frames):
    """Where each scene begins and ends."""
    import numpy as np
    n, h, w, _ = frames.shape
    small = np.stack([f.reshape(h // 16, 16, w // 16, 16, 3).mean((1, 3)) for f in frames]).astype(np.float32)
    change = np.abs(np.diff(small, axis=0)).mean((1, 2, 3))
    usual = np.array([np.median(change[max(0, i - 4):i + 5]) for i in range(n - 1)])
    cuts = [0, *(np.flatnonzero((change > 12) & (change > 3 * usual)) + 1).tolist(), n]
    return list(zip(cuts, cuts[1:]))


def write_film(path, frames, sources):
    """For the port: see port/spec/hd_pack.c."""
    from PIL import Image
    n, h, w, _ = frames.shape
    table, body, at = [], [], 20 + 16 * n
    for frame, source in zip(frames, sources, strict=True):
        f = io.BytesIO()
        Image.fromarray(frame).save(f, 'JPEG', quality=95, subsampling=0, optimize=True)
        table.append(struct.pack('<IIQ', at, f.tell(), int(key(source), 16)))
        body.append(f.getvalue())
        at += f.tell()
    save(path, b'SKFILM1\0' + struct.pack('<III', w, h, n) + b''.join(table + body))


# ---- better pictures ----------------------------------------------------------

class Restorer:
    def __init__(self, device, cache):
        import torch
        from spandrel import ModelLoader
        import remaster
        remaster.CACHE = cache
        if device == 'auto':
            device = 'cuda' if torch.cuda.is_available() else 'cpu'
        self.device = device
        self.net = ModelLoader('cpu').load_from_state_dict(remaster.checkpoint('Real_HAT_GAN_sharper')).model.float().eval().to(device)
        print(f'Working on {torch.cuda.get_device_name() if device == "cuda" else "the processor, which is slow"}.', flush=True)

    def __call__(self, image, keep_colours, block=128, around=16):
        import numpy as np
        import torch
        from PIL import Image
        from torch.nn import functional as F
        with torch.inference_mode():
            x = torch.from_numpy(np.array(image)).permute(2, 0, 1)[None].to(self.device).float() / 255
            padded = F.pad(x, (around,) * 4, mode='reflect')
            out = x.new_zeros(1, 3, image.height * SCALE, image.width * SCALE)
            for top in range(0, image.height, block):
                for left in range(0, image.width, block):
                    y = self.net(padded[:, :, top:top + block + 2 * around, left:left + block + 2 * around])
                    y = y[:, :, around * SCALE:-around * SCALE, around * SCALE:-around * SCALE]
                    out[:, :, top * SCALE:top * SCALE + y.shape[2], left * SCALE:left * SCALE + y.shape[3]] = y
            if not out.isfinite().all():
                raise SystemExit('The model gave numbers that are not finite on this device. Try use = "cpu".')
            if keep_colours:
                off = F.avg_pool2d(F.pad(x - F.avg_pool2d(out, SCALE), (4,) * 4, mode='replicate'), 9, 1)
                out = out + F.interpolate(off, scale_factor=SCALE, mode='bicubic', align_corners=False)
            return Image.fromarray((out[0].clamp(0, 1) * 255).round().byte().permute(1, 2, 0).cpu().numpy())


def qoi(image):
    """The QOI format, which the port can read without a library."""
    import numpy as np
    rgb = np.asarray(image.convert('RGB')).reshape(-1, 3).astype(np.int16)
    step = (np.diff(rgb, axis=0, prepend=np.zeros((1, 3), np.int16)) + 128) % 256 - 128
    dr, dg, db = step.T
    same = ~step.any(axis=1)
    small = (np.abs(2 * step + 1) <= 3).all(axis=1) & ~same
    near = (dg >= -32) & (dg < 32) & (dr - dg >= -8) & (dr - dg < 8) & (db - dg >= -8) & (db - dg < 8) & ~small & ~same
    out = np.zeros((len(rgb), 4), np.uint8)
    size = np.full(len(rgb), 4)
    out[:, 0], out[:, 1:] = 0xFE, rgb
    out[small, 0] = (0x40 | (dr + 2) << 4 | (dg + 2) << 2 | (db + 2))[small]
    out[near, 0] = (0x80 | (dg + 32))[near]
    out[near, 1] = ((dr - dg + 8) << 4 | (db - dg + 8))[near]
    size[small], size[near] = 1, 2
    # Runs of the same pixel, of at most 62.
    place = np.arange(len(rgb))
    begun = np.maximum.accumulate(np.where(same, -1, place))
    nth = place - begun - 1
    last = same & (np.append(~same[1:], True) | (nth % 62 == 61))
    size[same] = 0
    size[last] = 1
    out[last, 0] = (0xC0 | nth % 62)[last]
    body = out[np.arange(4) < size[:, None]].tobytes()
    return b'qoif' + struct.pack('>IIBB', image.width, image.height, 3, 0) + body + bytes(7) + b'\1'


# ---- the pack -----------------------------------------------------------------

def read_settings(path):
    settings = tomllib.loads(DEFAULTS)
    if path:
        try:
            wanted = tomllib.loads(path.read_text())
        except (OSError, tomllib.TOMLDecodeError) as e:
            raise SystemExit(f'{path}: {e}')
        for section, values in wanted.items():
            for name, value in values.items() if isinstance(values, dict) else [(None, None)]:
                allowed = CHOICES.get((section, name))
                if allowed is None:
                    raise SystemExit(f'{path}: there is no setting [{section}] {name or ""}')
                if not any(value is a or value == a and isinstance(a, str) for a in allowed):
                    raise SystemExit(f'{path}: [{section}] {name} must be one of {", ".join(map(str, allowed))}')
                settings[section][name] = value
    return settings


def default_out():
    """The folder SDL gives the port."""
    if sys.platform == 'win32':
        base = Path(os.environ['APPDATA'])
    elif sys.platform == 'darwin':
        base = Path.home() / 'Library/Application Support'
    else:
        base = Path(os.environ.get('XDG_DATA_HOME') or Path.home() / '.local/share')
    return base / 'skullmonkeys' / 'hd'


def save(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_name(path.name + '.part')
    part.write_bytes(data)
    part.replace(path)


def sprite_frames(blb):
    """Every different sprite frame once: {hash: (indices, palette)}, without the clear edges."""
    import numpy as np
    sys.path.insert(0, str(Path(__file__).resolve().parent / 'level_editor'))
    from blb import Blb
    from blb_project import parse_sprite, read_toc
    disc, seen, found = Blb(blb), set(), {}
    for level in disc.levels:
        segments = [disc.shared_segment(level)]
        for i in range(level.stage_count):
            segments += [disc.tileset_segment(level, i), disc.map_segment(level, i)]
        for segment in segments:
            for _, data, _ in read_toc(segment.get(600) or b'') or ():
                data = bytes(data)
                if data in seen:
                    continue
                seen.add(data)
                try:
                    parsed = parse_sprite(data)
                except struct.error:
                    parsed = None
                if not parsed:
                    continue
                for w, h, pixels in parsed[1]:
                    a = np.frombuffer(pixels, np.uint8).reshape(h, w)
                    if not a.any():
                        continue
                    ys, xs = np.flatnonzero(a.any(1)), np.flatnonzero(a.any(0))
                    a = a[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1]
                    if a.shape[0] >= 2:
                        name = key(struct.pack('<HH', a.shape[1], a.shape[0]) + a.tobytes())
                        found.setdefault(name, (a, tuple(parsed[0]['palette'])))
    return found


# Of 255 levels: how far a colour may move. A palette's steps are 8 apart, and further
# where 256 colours were too few.
LIMIT, LIMIT_HAT = 32, 12


class ArtRestorer:
    """The model made for the game's art. It is not public: see tools/restore.py."""
    def __init__(self, use):
        import torch
        import restore
        self.device = ('cuda' if torch.cuda.is_available() else 'cpu') if use == 'auto' else use
        self.restore = restore

    @staticmethod
    def recipe():
        """None if there is no such model here."""
        try:
            import restore
        except ImportError:
            return None
        model = restore.WORK / 'restore-art.pth'
        return ['art', LIMIT, key(model.read_bytes())] if model.exists() else None

    def __call__(self, rgb, solid):
        import numpy as np
        rgba = np.dstack([np.rint(rgb), solid * 255]).astype(np.uint8)
        return self.restore.restore_art(rgba, self.device)[:, :, :3], LIMIT


class PublicRestorer:
    """The model that also makes the stills. It smooths more than the other."""
    def __init__(self, restorer):
        self.restorer = restorer

    def __call__(self, rgb, solid):
        import numpy as np
        from PIL import Image
        from remaster import spread
        edge = 8
        room = ((edge, edge), (edge, edge), (0, 0))
        around = spread(np.pad(rgb, room), np.pad(solid, room))
        better = self.restorer(Image.fromarray(np.rint(around).clip(0, 255).astype(np.uint8)), True, around=8)
        better = np.asarray(better, np.float32).reshape(around.shape[0], SCALE, around.shape[1], SCALE, 3).mean((1, 3))
        return better[edge:-edge, edge:-edge], LIMIT_HAT


def fine_colour(restorer, indices, palette):
    """What to add to the colours of a sprite frame, plus 128."""
    import numpy as np
    from PIL import Image
    rgb = np.array([[(c >> s & 31) * 255 / 31 for s in (0, 5, 10)] for c in palette], np.float32)[indices]
    solid = ((indices > 0) & (np.array(palette)[indices] != 0))[:, :, None].astype(np.float32)
    better, limit = restorer(rgb, solid)
    return Image.fromarray(np.rint((better - rgb).clip(-limit, limit) * solid + 128).astype(np.uint8))


def clean_sprites(args, settings, listing, pack, blb, restorer):
    path, recipe = args.out / 'sprites.fine', ArtRestorer.recipe() or [RECIPE, LIMIT_HAT]
    if settings['sprites']['make'] == 'off':
        if pack.pop('sprites', None):
            path.unlink(missing_ok=True)
        return restorer
    if path.exists() and pack.get('sprites', {}).get('recipe') == recipe:
        return restorer
    todo, begun, new, model = sprite_frames(blb), time.time(), 0, None
    kept = args.cache / 'hdpack' / ('sprites-' + '-'.join(map(str, recipe)))
    kept.mkdir(parents=True, exist_ok=True)
    for n, (name, (indices, palette)) in enumerate(todo.items(), 1):
        if not (kept / name).exists():
            if not model and recipe[0] == 'art':
                model = ArtRestorer(settings['device']['use'])
            elif not model:
                restorer = restorer or Restorer(settings['device']['use'], args.cache)
                model = PublicRestorer(restorer)
            save(kept / name, qoi(fine_colour(model, indices, palette)))
            new += 1
            if new % 100 == 0:
                print(f'sprites: {n}/{len(todo)}, {time.time() - begun:.0f} s', flush=True)
    names = sorted(todo, key=lambda k: int(k, 16))
    data = [(kept / k).read_bytes() for k in names]
    at, table = 12 + 16 * len(names), []
    for k, d in zip(names, data):
        table.append(struct.pack('<QII', int(k, 16), at, len(d)))
        at += len(d)
    save(path, b'SKFINE1\0' + struct.pack('<I', len(names)) + b''.join(table + data))
    pack['sprites'] = dict(pictures=len(names), recipe=recipe)
    save(listing, (json.dumps(pack, indent=1) + '\n').encode())
    print(f'{len(names)} sprite pictures in {time.time() - begun:.0f} s', flush=True)
    return restorer


LOOKS = 4               # a tile is cleaned in up to this many of the places where it is used
CELLS = 24              # at a time, both ways, and one more on each side to see what is next to them


def tile_hashes(rows):
    """key() of every row at once."""
    import numpy as np
    h = np.full(len(rows), 0xcbf29ce484222325, np.uint64)
    for column in rows.T:
        h = (h ^ column) * np.uint64(0x100000001b3)
    return h


def clean_stage(model, stage):
    """The hashes of a stage's tiles, and what to add to their colours, plus 128."""
    import numpy as np
    from stage import ATLAS_COLS, parse_palettes
    big, small = stage.header['tiles_8bpp'], stage.header['tiles_4bpp']
    count = big + small
    pixels, which = stage.tile_seg.get(300), np.frombuffer(stage.tile_seg.get(301), np.uint8)[:count]
    palettes = np.zeros((256, 256), np.uint16)
    for i, p in enumerate(parse_palettes(stage.tile_seg.get(400))):
        palettes[i, :len(p)] = p
    colours = palettes.astype('<u2').view(np.uint8).reshape(256, 512)
    eight = np.frombuffer(pixels, np.uint8, big * 256).reshape(big, 256)
    four = np.frombuffer(pixels, np.uint8, small * 128, big * 256).reshape(small, 128)
    hashes = np.concatenate([tile_hashes(np.hstack([eight, colours[which[:big]]])),
                             tile_hashes(np.hstack([four, colours[which[big:]]]))])
    indices = np.concatenate([eight, np.stack([four & 15, four >> 4], 2).reshape(small, 256)])
    # Colours that move through the palette have to stay as they are.
    moving = np.zeros((256, 256), bool)
    for motion in stage.tile_seg.get(401) or b'', stage.map_seg.get(401) or b'':
        for i in range(len(motion) // 4):
            flags, first, last, _ = motion[i * 4:i * 4 + 4]
            if flags & 1:
                moving[i, min(first, last):max(first, last) + 1] = True
    value = palettes[which[:, None], indices]
    disc = np.stack([(value >> s & 31) * (255 / 31) for s in (0, 5, 10)], 2).astype(np.float32)
    keep = ((value == 0) | moving[which[:, None], indices])[:, :, None]

    w, h, sheet = stage.atlas()
    sheet = np.frombuffer(sheet, np.uint8).reshape(h // 16, 16, ATLAS_COLS, 16, 4).swapaxes(1, 2).reshape(-1, 16, 16, 4)
    total, seen = np.zeros((count, 256, 3), np.float32), np.zeros(count, int)
    for layer in stage.layers:
        if layer['skip']:
            continue
        cells = np.frombuffer(layer['tiles'], '<u2').reshape(layer['h'], layer['w']) & 0xFFF
        # Only a layer that fills its span meets itself at its own edge.
        around = np.pad(cells, ((1, 1), (0, 0)), 'wrap' if layer['wrap_y'] and layer['span_h'] == layer['h'] else 'constant')
        around = np.pad(around, ((0, 0), (1, 1)), 'wrap' if layer['wrap_x'] and layer['span_w'] == layer['w'] else 'constant')
        for y in range(0, layer['h'], CELLS):
            for x in range(0, layer['w'], CELLS):
                here = cells[y:y + CELLS, x:x + CELLS]
                rows, columns = np.nonzero((here > 0) & (here <= count))
                numbers = here[rows, columns].astype(int) - 1
                if not (seen[numbers] < LOOKS).any():
                    continue
                part = around[y:y + CELLS + 2, x:x + CELLS + 2]
                art = sheet[part].swapaxes(1, 2).reshape(part.shape[0] * 16, part.shape[1] * 16, 4).copy()
                art[art[:, :, 3] == 254, 3] = 255       # it marks the dots that blend
                art = model.restore.restore_art(art, model.device)[16:-16, 16:-16, :3]
                art = art.reshape(here.shape[0], 16, here.shape[1], 16, 3).swapaxes(1, 2)[rows, columns]
                np.add.at(total, numbers, art.reshape(-1, 256, 3))
                np.add.at(seen, numbers, 1)
    used = seen > 0
    change = total[used] / seen[used, None, None] - disc[used]
    change = np.where(keep[used], 0, change.clip(-LIMIT, LIMIT))
    return hashes[used], np.rint(change + 128).astype(np.uint8)


def clean_tiles(args, settings, listing, pack, blb):
    import numpy as np
    path, recipe = args.out / 'tiles.fine', ArtRestorer.recipe()
    if settings['backgrounds']['make'] == 'off':
        if pack.pop('tiles', None):
            path.unlink(missing_ok=True)
        return
    if not recipe:
        print('Backgrounds need a model of your own, see tools/restore.py: left as they are on the disc.')
        return
    recipe += [LOOKS]
    if path.exists() and pack.get('tiles', {}).get('recipe') == recipe:
        return
    sys.path.insert(0, str(Path(__file__).resolve().parent / 'level_editor'))
    from blb import Blb
    from stage import Stage, StageError
    disc, begun, model, parts = Blb(blb), time.time(), None, []
    kept = args.cache / 'hdpack' / ('tiles-' + hashlib.sha256(blb).hexdigest()[:16] + '-' + '-'.join(map(str, recipe)))
    kept.mkdir(parents=True, exist_ok=True)
    stages = [(level, i) for level in disc.levels for i in range(level.stage_count)]
    for n, (level, i) in enumerate(stages, 1):
        file = kept / f'{level.index}-{i}.npz'
        if not file.exists():
            model = model or ArtRestorer(settings['device']['use'])
            try:
                hashes, change = clean_stage(model, Stage(disc, level, i))
            except StageError as error:
                print(f'{level.id} stage {i + 1}: {error}; left out')
                continue
            made = io.BytesIO()
            np.savez_compressed(made, hashes=hashes, change=change)
            save(file, made.getvalue())
            print(f'backgrounds: {n}/{len(stages)} {level.id} stage {i + 1}, {len(hashes)} tiles, {time.time() - begun:.0f} s', flush=True)
        with np.load(file) as f:
            parts.append((f['hashes'], f['change']))
    hashes, first = np.unique(np.concatenate([p[0] for p in parts]), return_index=True)
    change = np.concatenate([p[1] for p in parts])[first]
    save(path, b'SKTILE1\0' + struct.pack('<I', len(hashes)) + hashes.astype('<u8').tobytes() + change.tobytes())
    pack['tiles'] = dict(pictures=len(hashes), recipe=recipe)
    save(listing, (json.dumps(pack, indent=1) + '\n').encode())
    print(f'{len(hashes)} level tiles in {time.time() - begun:.0f} s', flush=True)


def clean_films(args, settings, listing, pack):
    out = args.out / 'films'
    old = {k: v for k, v in pack.get('films', {}).items() if (out / f'{k}.film').exists()}
    pack['films'] = old
    if settings['films']['make'] == 'off':
        for k in old:
            (out / f'{k}.film').unlink()
        pack['films'] = {}
        return
    if args.game.suffix.lower() == '.blb':
        raise SystemExit('The films are not in GAME.BLB: give an image of the disc, or set [films] make = "off".')
    try:
        import restore
    except ImportError:
        raise SystemExit('tools/restore.py is missing: set [films] make = "off".')
    import torch
    disc = Disc(args.game)
    device = settings['device']['use']
    if device == 'auto':
        device = 'cuda' if torch.cuda.is_available() else 'cpu'
    names = sorted(n[:-4] for n in disc.files if n.endswith('.STR'))
    recipe = [RECIPE, restore.RECIPE]
    for name in names:
        if old.get(name, {}).get('recipe') == recipe:
            continue
        begun, sources = time.time(), film_frames(disc, name + '.STR')
        frames = decode(sources, 320, 240)      # as restore.py's model learnt them
        made = frames.copy()
        for first, end in scenes(frames):
            for a in range(first, end, 100):
                b = min(a + 100, end)
                low, high = max(first, a - restore.CONTEXT), min(end, b + restore.CONTEXT)
                try:
                    made[a:b] = restore.restore_film(frames[low:high], device)[a - low:b - low]
                except FileNotFoundError as error:
                    raise SystemExit(f'{error}\nOr set [films] make = "off".')
        write_film(out / f'{name}.film', made, sources)
        old[name] = dict(frames=len(made), recipe=recipe)
        save(listing, (json.dumps(pack, indent=1) + '\n').encode())
        print(f'film {name}: {len(made)} frames in {time.time() - begun:.0f} s', flush=True)


def build(args):
    settings = read_settings(args.settings)
    from PIL import Image
    todo = {}
    blb = read_blb(args.game)
    for name, data in pictures(blb):
        todo.setdefault(key(data), (name, data))
    if args.command == 'list':
        for k, (name, data) in todo.items():
            print(k, name, len(data))
        films = [] if args.game.suffix.lower() == '.blb' else [n for n in Disc(args.game).files if n.endswith('.STR')]
        print(f'{len(todo)} pictures, {len(films)} films')
        return
    make, keep = settings['pictures']['make'], settings['pictures']['keep_colours']
    out, folder = args.out, args.out / 'pictures'
    listing = out / 'pack.json'
    pack = json.loads(listing.read_text()) if listing.exists() else {}
    recipe = [RECIPE, make, keep]
    done = {k: v for k, v in pack.get('pictures', {}).items() if (folder / f'{k}.qoi').exists()}
    if make == 'off':
        # Only what this tool made and wrote down is taken away.
        for k in done:
            (folder / f'{k}.qoi').unlink()
        done, todo = {}, {}
    if todo and not shutil.which('ffmpeg'):
        raise SystemExit('ffmpeg is needed, and was not found. Install it (ffmpeg.org) and run this again.')
    restorer, begun = None, time.time()

    def write():
        pack.update(format=1, pictures=done)
        save(listing, (json.dumps(pack, indent=1) + '\n').encode())
    left = [k for k in todo if done.get(k, {}).get('recipe') != recipe]
    for n, k in enumerate(left, 1):
        name, data = todo[k]
        restorer = restorer or Restorer(settings['device']['use'], args.cache)
        image = restorer(Image.fromarray(decode([data], W, H, ('-sws_flags', 'accurate_rnd+full_chroma_int+bicubic'))[0]), keep)
        if make == 'clean':
            image = image.resize((W, H), 4)         # 4 = the mean of each block
        save(folder / f'{k}.qoi', qoi(image))
        if args.png:
            args.png.mkdir(parents=True, exist_ok=True)
            image.save(args.png / f'{name}.png')
        done[k] = dict(name=name, size=image.size, recipe=recipe)
        write()
        print(f'{n}/{len(left)} {name}  {(time.time() - begun) / n:.0f} s each', flush=True)
    write()
    clean_sprites(args, settings, listing, pack, blb, restorer)
    clean_tiles(args, settings, listing, pack, blb)
    clean_films(args, settings, listing, pack)
    write()
    print(f'{len(done)} pictures and {len(pack["films"])} films in {out}')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='command', required=True)
    s = sub.add_parser('settings', help='write a settings file')
    s.add_argument('file', type=Path)
    for name in ('list', 'build'):
        s = sub.add_parser(name)
        s.add_argument('--game', type=Path, required=True, help='disc image or GAME.BLB')
        s.add_argument('--settings', type=Path)
        s.add_argument('--out', type=Path, default=default_out())
        s.add_argument('--png', type=Path, help='also write the pictures here, to look at')
        s.add_argument('--cache', type=Path, default=Path(__file__).resolve().parents[1] / '.cache')
    args = p.parse_args()
    if args.command == 'settings':
        if args.file.exists():
            raise SystemExit(f'{args.file} exists already.')
        args.file.write_text(DEFAULTS)
        print(f'Wrote {args.file}')
    else:
        build(args)


if __name__ == '__main__':
    main()
