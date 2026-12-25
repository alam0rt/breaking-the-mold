#!/usr/bin/env python3
"""Films at 1440x1080 without invented texture: film_hd.py's model, HAT, broad colour put back.

  film_hat.py OUTDIR FILM...        such as MVINTRO1 MVINTRO2

Needs film_hd.py's frames, sound and trained model (its .cache/hd-films), torch, spandrel, ffmpeg.
A frame takes 5.3 seconds on an RTX A1000 and 11.6 on a T1000. Start it once for each card, with
CUDA_VISIBLE_DEVICES: they share the work in pieces of 60 frames, kept in OUTDIR/pieces. Start it
again after a stop and it goes on. Watch the heat: the T1000 reached 94 degrees and slowed down. Notes: docs/analysis/hd-films.md.
"""
import argparse
import fcntl
import subprocess
import time
from pathlib import Path

import torch
from torch.nn import functional as F

import film_hd

W, H, PIECE = 1440, 1080, 60


def broad_colour(big, small):
    """As in hd_comfy.py: small's colour and brightness, but big's own edges."""
    error = (small - F.interpolate(big, small.shape[2:], mode='area')).clamp(-12 / 255, 12 / 255)
    k = torch.exp(-torch.arange(-18, 19, device=big.device).float() ** 2 / 72)
    k /= k.sum()
    error = F.conv2d(F.pad(error.transpose(0, 1), (18,) * 4, 'replicate'), (k[:, None] * k[None])[None, None]).transpose(0, 1)
    return (big + F.interpolate(error, big.shape[2:], mode='bicubic')).clamp(0, 1)


def encode(out):
    return subprocess.Popen(
        ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(film_hd.RATE), '-i', '-',
         '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p', '-c:v', 'libx264', '-preset', 'medium', '-crf', '14',
         '-threads', '4', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', str(out)], stdin=subprocess.PIPE)


def claim(path):
    """An open lock file, or None if the other card has it. The system frees it when a run dies."""
    f = open(path.with_suffix('.lock'), 'w')
    try:
        fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return f
    except BlockingIOError:
        f.close()


def join(film, pieces, folder, out):
    listing = folder / f'{film}.txt'
    listing.write_text(''.join(f"file '{p.resolve()}'\n" for p, _ in pieces))
    part = out.with_suffix('.part.mp4')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'concat', '-safe', '0', '-i', str(listing),
                    '-i', str(film_hd.WORK / 'sound' / f'{film}.wav'), '-map', '0:v', '-map', '1:a', '-c:v', 'copy',
                    '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart', str(part)], check=True)
    part.replace(out)
    print(film, 'finished', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('films', nargs='+')
    parser.add_argument('--model', default='base-heldout', help="film_hd.py's trained model")
    parser.add_argument('--hat', default='/srv/comfyui/models/upscale_models/4xNomos8kHAT-L_otf.pth')
    args = parser.parse_args()
    from spandrel import ModelLoader
    # GTX 16xx and T1000 cards calculate wrongly in half precision
    half = not any(n in torch.cuda.get_device_name() for n in ('T1000', 'GTX 16'))
    clean, span = film_hd.load(args.model)
    clean = clean.half() if half else clean.float()
    hat = ModelLoader().load_from_file(args.hat).cuda().eval()
    folder = args.out / 'pieces'
    folder.mkdir(parents=True, exist_ok=True)

    def frame(film, n):
        x = torch.from_numpy(film_hd.window(film, n, span))[None].cuda().float() / 255
        small = F.interpolate(clean(x.half() if half else x).float().clamp(0, 1), (240, 320), mode='area')
        with torch.autocast('cuda', torch.bfloat16, enabled=half):
            big = hat(small)
        big = F.interpolate(broad_colour(big.float(), small), (H, W), mode='bicubic', antialias=True).clamp(0, 1)
        if not torch.isfinite(big).all():
            raise SystemExit(f'{film} {n}: the card calculated wrongly')
        return (big[0] * 255).round().byte().permute(1, 2, 0).contiguous().cpu().numpy().tobytes()

    for film in args.films:
        count = len(film_hd.frames_of(film))
        pieces = [(folder / f'{film}-{s:05d}.mp4', s) for s in range(0, count, PIECE)]
        # over and over, for pieces that a stopped run left behind
        todo = pieces
        while todo:
            did = 0
            for path, start in todo:
                lock = None if path.exists() else claim(path)
                if not lock or path.exists():
                    continue
                begun, part, frames = time.time(), path.with_suffix('.part.mp4'), range(start, min(start + PIECE, count))
                enc = encode(part)
                with torch.no_grad():
                    for n in frames:
                        enc.stdin.write(frame(film, n))
                enc.stdin.close()
                if enc.wait():
                    raise SystemExit(f'ffmpeg failed on {part}')
                part.replace(path)
                lock.close()
                did += 1
                left = sum(not p.exists() for p, _ in pieces)
                print(f'{film} {start}-{frames[-1]}, {(time.time() - begun) / len(frames):.1f} s a frame, {left} of {len(pieces)} pieces left', flush=True)
            todo = [(p, n) for p, n in pieces if not p.exists()] if did else []
        # whichever card finishes a film's last piece joins it
        out = args.out / f'{film}-1080p.mp4'
        lock = claim(out)
        if lock and not out.exists() and all(p.exists() for p, _ in pieces):
            join(film, pieces, folder, out)


if __name__ == '__main__':
    main()
