#!/usr/bin/env python3
"""Undo what the PS1 did to the pictures, at their own size. Nothing is upscaled.

  restore.py train [--hold-out MVWIN,MVYNT]    from film_hd.py's frames and stills
  restore.py test  [--hold-out MVWIN,MVYNT]    against stills of films it has not seen

For other programs:  restore_film(frames, device)  -> frames, same size, 8 bits
A piece from the middle of a scene needs CONTEXT more frames on either side.

The model starts as film_hd.py's, whose 4x4 dots for each dot are averaged into
one inside its last layer. All work is in fp32: GTX 16xx cards need that.
The weights learn from the promo CD's stills, so they stay out of git.
"""
import argparse
import json
import time
from functools import lru_cache

import numpy as np

from film_hd import SPAN, WORK, compress, frames_of, held, window

RECIPE = 1          # raise when the results change
CONTEXT = SPAN
LIGHT = np.array([.299, .587, .114], np.float32)


def network(weights=None):
    import torch
    from torch import nn

    class Net(nn.Module):
        def __init__(self):
            super().__init__()
            layers = []
            for i in range(33):
                layers += [nn.Conv2d(3 * (2 * SPAN + 1) if i == 0 else 64, 64, 3, padding=1), nn.PReLU(64)]
            self.body = nn.Sequential(*layers, nn.Conv2d(64, 3, 3, padding=1))

        def forward(self, x):
            return self.body(x) + x[:, 3 * SPAN:3 * SPAN + 3]

    net = Net()
    if weights:
        for k in ('body.66.weight', 'body.66.bias'):
            if len(weights[k]) == 48:
                weights[k] = weights[k].unflatten(0, (3, 16)).mean(1)
        net.load_state_dict(weights)
    return net


@lru_cache(maxsize=2)
def load(name, device):
    import torch
    path = WORK / f'{name}.pth'
    if not path.exists():
        raise FileNotFoundError(f'The film restorer needs its weights in {path}. They are not published: make them '
                                'with film_hd.py extract, match and train, then restore.py train (see each --help).')
    return network(torch.load(path, map_location='cpu', weights_only=True)).to(device).eval()


def restore_film(frames, device='cuda', model='restore'):
    """frames: count x height x width x 3, uint8, from one scene."""
    import torch
    net = model if not isinstance(model, str) else load(model, device)
    out = np.empty_like(frames)
    last = len(frames) - 1
    with torch.no_grad():
        for n in range(len(frames)):
            near = np.concatenate([frames[min(max(n + d, 0), last)] for d in range(-SPAN, SPAN + 1)], -1)
            t = net(torch.from_numpy(near.transpose(2, 0, 1)[None].copy()).to(device).float() / 255)
            out[n] = (t[0].clamp(0, 1) * 255).round().byte().permute(1, 2, 0).cpu().numpy()
    return out


def halve(still):
    """The 640x480 still at the disc's size."""
    h, w, _ = still.shape
    return still.reshape(h // 2, 2, w // 2, 2, 3).astype(np.float32).mean((1, 3))


def train(args):
    import torch
    from torch.nn import functional as F
    from random import Random
    rnd, dev = Random(1), args.device
    torch.manual_seed(1)
    out = held(args)
    pairs = [p for p in json.loads((WORK / 'pairs.json').read_text()) if p['film'] not in out]
    x = torch.from_numpy(np.stack([window(p['film'], p['frame']) for p in pairs])).to(dev).float() / 255
    big = np.stack([np.load(WORK / 'stills' / f"{p['still']}.npy") for p in pairs])
    y = torch.from_numpy(np.stack([halve(s) for s in big])).permute(0, 3, 1, 2).to(dev) / 255
    big = torch.from_numpy(big).permute(0, 3, 1, 2).to(dev)
    net = network(torch.load(WORK / f'{args.start}.pth', map_location='cpu', weights_only=True)).to(dev)
    average = {k: v.detach().clone() for k, v in net.state_dict().items()}
    opt = torch.optim.Adam(net.parameters(), args.rate, betas=(.9, .99))
    plan = torch.optim.lr_scheduler.OneCycleLR(opt, args.rate, total_steps=args.steps, pct_start=.05)
    size, begun, seen = 64, time.time(), []

    def simulated():
        # A still at another offset, scale and light, moving a little, through our own compression.
        s = big[rnd.randrange(len(big))][None].float() / 255
        zoom = rnd.choice((1, 1, .75, 1.25))
        if zoom != 1:
            s = F.interpolate(s, scale_factor=zoom, mode='bicubic', antialias=True).clamp(0, 1)
        s = s.roll((rnd.randrange(16), rnd.randrange(16)), (2, 3))
        dy, dx = (rnd.randint(-5, 5), rnd.randint(-5, 5)) if rnd.random() < .4 else (0, 0)
        times = torch.cat([s.roll((d * dy, d * dx), (2, 3)) for d in range(-SPAN, SPAN + 1)])
        h, w = (n // 32 * 32 for n in s.shape[2:])
        clean = F.avg_pool2d(times[:, :, :h, :w], 2) * rnd.uniform(.7, 1.1)
        clean = clean.clamp(0, 1)
        return compress(clean, rnd.randint(1, 6)).flatten(0, 1), clean[SPAN]

    print(f'{len(pairs)} pairs, {args.steps} steps', flush=True)
    for step in range(1, args.steps + 1):
        lows, highs = [], []
        for k in range(16):
            if k % 2:
                low, high = simulated() if k % 4 == 1 else kept
                kept = low, high                                    # each simulation is used twice
            else:
                i = rnd.randrange(len(pairs))
                low, high = x[i], y[i]
            h, w = high.shape[1:]
            spots = [(rnd.randrange(h - size), rnd.randrange(w - size)) for _ in range(2)]
            t, l = max(spots, key=lambda s: float(high[:, s[0]:s[0] + size, s[1]:s[1] + size].std()))
            low, high = low[:, t:t + size, l:l + size], high[:, t:t + size, l:l + size]
            if rnd.random() < .5:
                low, high = low.flip(2), high.flip(2)
            if rnd.random() < .5:                                   # time may run backwards
                low = low.reshape(-1, 3, size, size).flip(0).reshape(-1, size, size)
            lows.append(low)
            highs.append(high)
        gap = net(torch.stack(lows)) - torch.stack(highs)
        loss = (gap * gap + 1e-6).sqrt().mean()
        opt.zero_grad(set_to_none=True)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(net.parameters(), 1)
        opt.step()
        plan.step()
        with torch.no_grad():
            for k, v in net.state_dict().items():
                average[k].lerp_(v, 1 - min(.999, step / (step + 10)))
        seen.append(loss.detach())
        if step % 250 == 0 or step == args.steps:
            print(f'{step:6} loss {float(torch.stack(seen).mean()):.5f}  {time.time() - begun:.0f} s', flush=True)
            seen = []
            torch.save({k: v.cpu() for k, v in average.items()}, WORK / f'{args.model}.pth')


def test(args):
    from PIL import Image
    db = lambda gap: 10 * np.log10(65025 / np.mean(gap ** 2))

    def score(a, s):
        gap = a - s
        light = gap @ LIGHT
        g = s @ LIGHT
        broad = np.asarray(Image.fromarray(g).resize((80, 60), Image.Resampling.BOX).resize((320, 240), Image.Resampling.BILINEAR))
        return db(gap), db(light), db(gap - light[..., None]), np.sqrt((gap[np.abs(g - broad) < 2] ** 2).mean())

    names = args.model.split(',')
    nets = {n: load(n, args.device) for n in names}
    total = {n: [] for n in ['disc', *names]}
    for p in json.loads((WORK / 'pairs.json').read_text()):
        if p['film'] not in held(args):
            continue
        still = halve(np.load(WORK / 'stills' / f"{p['still']}.npy"))
        film, n = frames_of(p['film']), p['frame']
        near = np.stack([film[min(max(n + d, 0), len(film) - 1)] for d in range(-SPAN, SPAN + 1)])
        total['disc'].append(score(near[SPAN].astype(np.float32), still))
        for k, net in nets.items():
            total[k].append(score(restore_film(near, args.device, net)[SPAN].astype(np.float32), still))
        print(p['still'].ljust(10), *(f'{k} {v[-1][0]:.2f}' for k, v in total.items()))
    for k, v in total.items():
        print(k.ljust(16), 'all {:.2f}  light {:.2f}  colour {:.2f} dB; error in flat areas {:.2f}'.format(*np.mean(v, 0)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=('train', 'test'))
    parser.add_argument('--hold-out', default='MVWIN,MVYNT')
    parser.add_argument('--model', default='restore')
    parser.add_argument('--start', default='base-heldout')
    parser.add_argument('--steps', type=int, default=8000)
    parser.add_argument('--rate', type=float, default=2e-4)
    parser.add_argument('--device', default='cuda')
    args = parser.parse_args()
    {'train': train, 'test': test}[args.command](args)


if __name__ == '__main__':
    main()
