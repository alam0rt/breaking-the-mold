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
make = "hd"             # "hd" = 1280x1024, "clean" = 320x256 without the compression, "off"
keep_colours = true     # light and colour exactly as on the disc; only finer detail is new

[device]
use = "auto"            # "auto", "cuda" or "cpu" (slow: minutes for each picture)
'''
CHOICES = {('pictures', 'make'): ('hd', 'clean', 'off'), ('pictures', 'keep_colours'): (True, False),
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


def decode(data):
    """A PlayStation picture, by way of ffmpeg: dressed up as a film of two frames."""
    from PIL import Image
    parts = [data[i:i + 2016].ljust(2016, b'\0') for i in range(0, len(data), 2016)]
    film = b''.join(
        b'\0' + b'\xff' * 10 + b'\0' + bytes([0, 2, (k * len(parts) + i) % 75, 2]) + bytes([1, 1, 0x48, 0]) * 2
        + struct.pack('<IHHIIHH', 0x80010160, i, len(parts), k + 1, len(data), W, H) + data[:8] + bytes(4) + p + bytes(280)
        for k in range(2) for i, p in enumerate(parts))
    with tempfile.NamedTemporaryFile(suffix='.str') as f:
        f.write(film)
        f.flush()
        done = subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-f', 'psxstr', '-i', f.name, '-frames:v', '1',
                               '-sws_flags', 'accurate_rnd+full_chroma_int+bicubic', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'],
                              capture_output=True)
    if len(done.stdout) != W * H * 3:
        raise SystemExit('ffmpeg could not read a picture: ' + done.stderr.decode(errors='replace')[:300])
    return Image.frombytes('RGB', (W, H), done.stdout)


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
    part = path.with_suffix('.part')
    part.write_bytes(data)
    part.replace(path)


def build(args):
    settings = read_settings(args.settings)
    todo = {}
    for name, data in pictures(read_blb(args.game)):
        todo.setdefault(key(data), (name, data))
    if args.command == 'list':
        for k, (name, data) in todo.items():
            print(k, name, len(data))
        print(f'{len(todo)} pictures')
        return
    make, keep = settings['pictures']['make'], settings['pictures']['keep_colours']
    out, folder = args.out, args.out / 'pictures'
    listing = out / 'pack.json'
    old = json.loads(listing.read_text()) if listing.exists() else {}
    recipe = [RECIPE, make, keep]
    done = {k: v for k, v in old.get('pictures', {}).items() if (folder / f'{k}.qoi').exists()}
    if make == 'off':
        # Only what this tool made and wrote down is taken away.
        for k in done:
            (folder / f'{k}.qoi').unlink()
        done, todo = {}, {}
    if todo and not shutil.which('ffmpeg'):
        raise SystemExit('ffmpeg is needed, and was not found. Install it (ffmpeg.org) and run this again.')
    restorer, begun = None, time.time()

    def write():
        save(listing, (json.dumps(dict(format=1, pictures=done), indent=1) + '\n').encode())
    left = [k for k in todo if done.get(k, {}).get('recipe') != recipe]
    for n, k in enumerate(left, 1):
        name, data = todo[k]
        restorer = restorer or Restorer(settings['device']['use'], args.cache)
        image = restorer(decode(data), keep)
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
    print(f'{len(done)} pictures in {out}')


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
