#!/usr/bin/env python3
"""Upscale stills and films with ComfyUI. Run it on the computer that ComfyUI runs on.

  hd_comfy.py still OUTDIR PICTURE...       640x480 stills -> 2880x2160 and 1440x1080
  hd_comfy.py film CLIP DISC.npy SOUND.wav OUT.mp4 [--name mvwin] [--part 0:793]

still: HAT at 4x, then only the broad colour is put back to the original's. Do not match
every dot to the original: that puts its jagged edges back.

film: CLIP is `film_hd.py render --model base-heldout FILM`; DISC.npy and SOUND.wav are from
`film_hd.py extract`. SeedVR2 on one frame at a time, then each place is averaged with its
neighbours where the disc's picture stands still. A stopped run goes on where it was.

Models, notes and measurements: docs/analysis/hd-films.md. Needs numpy, pillow, ffmpeg.
"""
import argparse
import json
import subprocess
import time
import urllib.request
from multiprocessing import get_context
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

HAT = '4xNomos8kHAT-L_otf.pth'
SEEDVR2, VAE = 'seedvr2_3b_int8_convrot.safetensors', 'seedvr2_ema_vae_fp16.safetensors'
SIZE, RATE = (1440, 1080), 15
args = disc = None


def node(kind, **inputs):
    return {'class_type': kind, 'inputs': inputs}


def call(path, body=None):
    data = None if body is None else json.dumps(body).encode()
    ask = urllib.request.Request(args.url + path, data, {'Content-Type': 'application/json'})
    with urllib.request.urlopen(ask, timeout=60) as r:
        return json.loads(r.read())


def queue(graph):
    return call('prompt', {'prompt': graph})['prompt_id']


def wait(job):
    while not (h := call('history/' + job)):
        time.sleep(.3)
    if h[job]['status']['status_str'] != 'success':
        raise SystemExit(json.dumps(h[job]['status'])[:1500])
    out = next(i for n in h[job]['outputs'].values() for i in n.get('images', []))
    return args.comfy / 'output' / out['subfolder'] / out['filename']


# ---- stills -----------------------------------------------------------------

def resize(a, size, how):
    return np.stack([np.asarray(Image.fromarray(a[..., c]).resize(size, how)) for c in range(3)], 2)


def blur(a, r):
    k = np.exp(-np.arange(-3 * r, 3 * r + 1) ** 2 / (2 * r * r)).astype(np.float32)
    k /= k.sum()
    for axis in (0, 1):
        pad = [(3 * r, 3 * r) if i == axis else (0, 0) for i in range(3)]
        a = np.apply_along_axis(lambda v: np.convolve(v, k, 'valid'), axis, np.pad(a, pad, 'edge')).astype(np.float32)
    return a


def broad_colour(big, small):
    """big with small's colour and brightness, but its own edges."""
    error = small - resize(big, small.shape[1::-1], Image.BOX)
    # clipped, so that the large errors of an edge do not leak into the colour round it
    return big + resize(blur(error.clip(-12, 12), 6), big.shape[1::-1], Image.BICUBIC)


def still():
    args.out.mkdir(parents=True, exist_ok=True)
    folder = args.comfy / 'input' / 'btm-stills'
    folder.mkdir(exist_ok=True)
    jobs = []
    for p in args.pictures:
        rgb = Image.open(p).convert('RGB')
        rgb.save(folder / f'{p.stem}.png')
        jobs.append((p.stem, np.asarray(rgb, np.float32), queue({
            '1': node('LoadImage', image=f'btm-stills/{p.stem}.png'),
            '2': node('UpscaleModelLoader', model_name=HAT),
            '3': node('ImageUpscaleWithModel', upscale_model=['2', 0], image=['1', 0]),
            '4': node('SaveImage', images=['3', 0], filename_prefix=f'btm-stills/{p.stem}')})))
    for name, small, job in jobs:
        big = broad_colour(np.asarray(Image.open(wait(job)).convert('RGB'), np.float32), small)
        h, w = small.shape[:2]
        for label, k in (('4k', 4.5), ('1080p', 2.25)):
            a = resize(big, (round(w * k), round(h * k)), Image.LANCZOS)
            Image.fromarray((a + .5).clip(0, 255).astype('uint8')).save(args.out / f'{name}-{label}.png')
        print(name, flush=True)


# ---- films ------------------------------------------------------------------

def seedvr2(picture, prefix):
    return {
        '1': node('LoadImage', image=picture),
        '3': node('ImageScale', image=['1', 0], upscale_method='lanczos', width=SIZE[0], height=SIZE[1], crop='disabled'),
        '4': node('SeedVR2Preprocess', resized_images=['3', 0]),
        '5': node('VAELoader', vae_name=VAE),
        '6': node('VAEEncodeTiled', pixels=['4', 0], vae=['5', 0], tile_size=512, overlap=128, temporal_size=64, temporal_overlap=8),
        '8': node('UNETLoader', unet_name=SEEDVR2, weight_dtype='default'),
        '9': node('SeedVR2Conditioning', model=['8', 0], vae_conditioning=['6', 0]),
        '10': node('KSampler', model=['8', 0], positive=['9', 0], negative=['9', 1], latent_image=['6', 0], seed=1, steps=1,
                   cfg=1.0, sampler_name='euler', scheduler='simple', denoise=1.0),
        '12': node('VAEDecodeTiled', samples=['10', 0], vae=['5', 0], tile_size=512, overlap=128, temporal_size=64, temporal_overlap=8),
        '13': node('SeedVR2PostProcessing', images=['12', 0], original_resized_images=['3', 0], color_correction_method='lab'),
        '14': node('SaveImage', images=['13', 0], filename_prefix=prefix)}


def rendered(i):
    return next((args.comfy / 'output/seedvr2').glob(f'{args.name}-{i:04d}_*.png'), None)


def soft(a, r):
    return Image.fromarray(a.clip(0, 255).astype('uint8')).filter(ImageFilter.GaussianBlur(r))


def quiet(i, j, a, b):
    """1 where frames i and j stand still, both on the disc and in the new pictures."""
    m = soft(np.abs(disc[i].astype(int) - disc[j]).max(2), 1).filter(ImageFilter.MaxFilter(7)).resize(SIZE, Image.BILINEAR)
    still = np.clip((22 - np.asarray(m, np.float32)) / 10, 0, 1)
    d = np.abs(np.asarray(soft(a, 2), np.float32) - np.asarray(soft(b, 2), np.float32)).max(2)
    return (still * np.clip((24 - d) / 12, 0, 1))[..., None]


def steady(i):
    first, last = args.part
    near = {j: np.asarray(Image.open(rendered(j)).convert('RGB'), np.float32) for j in range(max(first, i - 2), min(last, i + 3))}
    total, weight = near[i].copy(), np.ones((SIZE[1], SIZE[0], 1), np.float32)
    for way in (-1, 1):
        q = 1
        for j in (i + way, i + 2 * way):
            if j not in near:
                break
            q = q * quiet(i, j, near[i], near[j])
            total += q * near[j]
            weight += q
    return (total / weight + .5).clip(0, 255).astype('uint8').tobytes()


def film():
    global disc
    disc = np.load(args.disc, mmap_mode='r')
    first, last = args.part = tuple(map(int, args.part.split(':'))) if args.part else (0, len(disc))
    folder = args.comfy / 'input' / 'btm-single'
    folder.mkdir(exist_ok=True)
    todo = [i for i in range(first, last) if not rendered(i)]
    if todo:
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(args.clip), '-vf',
                        f'trim=start_frame={todo[0]}:end_frame={todo[-1] + 1},scale=640:480:flags=area', '-fps_mode', 'passthrough',
                        '-start_number', str(todo[0]), str(folder / f'{args.name}-%04d.png')], check=True)
    waiting = []
    while todo or waiting:
        while todo and len(waiting) < 2:        # so that other work sent to ComfyUI gets its turn
            i = todo.pop(0)
            waiting.append((i, queue(seedvr2(f'btm-single/{args.name}-{i:04d}.png', f'seedvr2/{args.name}-{i:04d}'))))
        i, job = waiting.pop(0)
        wait(job)
        print('frame', i, flush=True)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    enc = subprocess.Popen(
        ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % SIZE, '-r', str(RATE), '-i', '-',
         '-ss', str(first / RATE), '-t', str((last - first) / RATE + .1), '-i', str(args.sound), '-map', '0:v', '-map', '1:a',
         '-vf', 'scale=out_color_matrix=bt709:out_range=tv', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
         '-c:v', 'libx264', '-preset', 'medium', '-crf', '14', '-threads', '8', '-pix_fmt', 'yuv420p',
         '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart', str(args.out)], stdin=subprocess.PIPE)
    with get_context('fork').Pool(12) as pool:
        for picture in pool.imap(steady, range(first, last)):
            enc.stdin.write(picture)
    enc.stdin.close()
    raise SystemExit(enc.wait())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--comfy', type=Path, default=Path('/srv/comfyui'), help="ComfyUI's base folder")
    parser.add_argument('--url', default='http://127.0.0.1:8188/api/')
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('still')
    p.add_argument('out', type=Path)
    p.add_argument('pictures', type=Path, nargs='+')
    p = sub.add_parser('film')
    for n in ('clip', 'disc', 'sound', 'out'):
        p.add_argument(n, type=Path)
    p.add_argument('--name', default='mvwin', help='prefix of the frames; one for each film')
    p.add_argument('--part', default='', help='FIRST:LAST, for a trial')
    args = parser.parse_args()
    {'still': still, 'film': film}[args.command]()
