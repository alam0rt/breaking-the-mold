#!/usr/bin/env python3
"""Undo what the PS1 did to the pictures, at their own size. Nothing is upscaled.

  restore.py train [--hold-out MVWIN,MVYNT]    from film_hd.py's frames and stills
  restore.py test  [--hold-out MVWIN,MVYNT]    against stills of films it has not seen
  restore.py train-art, test-art               the same for sprites and backgrounds

For other programs:  restore_film(frames, device)  -> frames, same size, 8 bits
                     restore_art(rgba, device)     -> one sprite frame or one whole layer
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


def network(weights=None, span=SPAN):
    import torch
    from torch import nn

    class Net(nn.Module):
        def __init__(self):
            super().__init__()
            layers = []
            for i in range(33):
                layers += [nn.Conv2d(3 * (2 * span + 1) if i == 0 else 64, 64, 3, padding=1), nn.PReLU(64)]
            self.body = nn.Sequential(*layers, nn.Conv2d(64, 3, 3, padding=1))

        def forward(self, x):
            return self.body(x) + x[:, 3 * span:3 * span + 3]

    net = Net()
    if weights:
        for k in ('body.66.weight', 'body.66.bias'):
            if len(weights[k]) == 48:
                weights[k] = weights[k].unflatten(0, (3, 16)).mean(1)
        net.load_state_dict(weights)
    return net


@lru_cache(maxsize=2)
def load(name, device, span=SPAN):
    import torch
    path = WORK / f'{name}.pth'
    if not path.exists():
        raise FileNotFoundError(f'The film restorer needs its weights in {path}. They are not published: make them '
                                'with film_hd.py extract, match and train, then restore.py train (see each --help).')
    return network(torch.load(path, map_location='cpu', weights_only=True), span).to(device).eval()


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


def spread(rgb, solid, times=12):
    """Carry the colours of the outline outwards, so that no background shows in the art."""
    out, known = rgb * solid[..., None].astype(np.float32), solid.copy()
    for _ in range(times):
        total, count = np.zeros_like(out), np.zeros(known.shape, np.float32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            total += np.roll(out * known[..., None], (dy, dx), (0, 1))
            count += np.roll(known, (dy, dx), (0, 1))
        new = ~known & (count > 0)
        out[new] = total[new] / count[new][:, None]
        known |= new
    if solid.any():
        out[~known] = out[solid].mean(0)
    return out


def restore_art(rgba, device='cuda', model='restore-art', limit=None):
    """height x width x 4, uint8, without its tint. A background comes as one whole
    layer. Transparency is kept; limit is the furthest a colour may move, of 255."""
    import torch
    net = model if not isinstance(model, str) else load(model, device, 0)
    solid = rgba[..., 3] > 0
    edge = 12
    wide = np.pad(rgba, ((edge, edge), (edge, edge), (0, 0)))
    rgb = spread(wide[..., :3], wide[..., 3] > 0)
    with torch.no_grad():
        t = net(torch.from_numpy(rgb.transpose(2, 0, 1)[None].copy()).to(device).float() / 255)
    got = (t[0].clamp(0, 1) * 255).permute(1, 2, 0).cpu().numpy()[edge:-edge, edge:-edge]
    old = rgba[..., :3].astype(np.float32)
    if limit:
        got = np.clip(got, old - limit, old + limit)
    out = rgba.copy()
    out[solid, :3] = got[solid].round().clip(0, 255)
    return out


def squeeze(rgb, colours, dither):
    """What was done to the game's art: one palette of 15-bit colours, dots of two mixed for those between."""
    from PIL import Image
    im = Image.fromarray(rgb)
    table = np.array(im.quantize(colours, Image.Quantize.MEDIANCUT, kmeans=1).getpalette()[:3 * colours])
    table = np.round(table / 255 * 31).astype(int)
    table = ((table << 3) | (table >> 2)).astype(np.uint8)
    pal = Image.new('P', (1, 1))
    pal.putpalette(np.resize(table, 768).tobytes())
    how = Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE
    return np.asarray(im.quantize(palette=pal, dither=how).convert('RGB'))


def art_pair(job):
    """A clean picture of puppets at some size and light, and the game's version of it."""
    from PIL import Image
    path, index, seed = job
    rnd = np.random.default_rng(seed)
    if index is None:
        a = np.load(path)
    else:
        a = np.load(path, mmap_mode='r')[index].transpose(1, 2, 0)
    h, w, _ = a.shape
    zoom = rnd.uniform(2, 3) if index is None else rnd.uniform(3, 7)
    ch, cw = min(h, int(192 * zoom)), min(w, int(192 * zoom))
    t, l = rnd.integers(h - ch + 1), rnd.integers(w - cw + 1)
    im = Image.fromarray(np.ascontiguousarray(a[t:t + ch, l:l + cw])).resize((192, 192), Image.Resampling.BOX)
    a = np.asarray(im).astype(np.float32) / 255
    if rnd.random() < .5:
        a = a[:, ::-1]
    a = a[..., rnd.permutation(3)] if rnd.random() < .4 else a              # any colour of clay
    a = (a * rnd.uniform(.6, 1.5) * rnd.uniform(.8, 1.2, 3)).clip(0, 1) ** rnd.uniform(.7, 1.3)
    clean = (a * 255).round().astype(np.uint8)
    return squeeze(clean, int(2 ** rnd.uniform(4, 8)), rnd.random() < .8), clean


def train_art(args):
    import torch
    from concurrent.futures import ProcessPoolExecutor
    torch.manual_seed(1)
    dev, out, begun = args.device, held(args), time.time()
    stills = [str(WORK / 'stills' / f"{p['still']}.npy") for p in json.loads((WORK / 'pairs.json').read_text()) if p['film'] not in out]
    photos = str(WORK / 'photos.npy')
    count = len(np.load(photos, mmap_mode='r'))
    jobs = [(photos, n % count, n) if n % 2 else (stills[n // 2 % len(stills)], None, n) for n in range(4000)]
    with ProcessPoolExecutor(8) as pool:
        low, high = (torch.from_numpy(np.stack(v)).permute(0, 3, 1, 2).to(dev) for v in zip(*pool.map(art_pair, jobs, chunksize=50)))
    print(f'{len(low)} pictures, {args.steps} steps, {time.time() - begun:.0f} s to make', flush=True)
    start = torch.load(WORK / f'{args.start}.pth', map_location='cpu', weights_only=True)
    start['body.0.weight'] = start['body.0.weight'].unflatten(1, (-1, 3)).sum(1)      # one frame, not five
    net = network(start, 0).to(dev)
    average = {k: v.detach().clone() for k, v in net.state_dict().items()}
    opt = torch.optim.Adam(net.parameters(), args.rate, betas=(.9, .99))
    plan = torch.optim.lr_scheduler.OneCycleLR(opt, args.rate, total_steps=args.steps, pct_start=.05)
    size, seen, begun = 64, [], time.time()
    for step in range(1, args.steps + 1):
        n = torch.randint(len(low), (16,)).tolist()
        spots = torch.randint(192 - size + 1, (16, 2)).tolist()
        x, y = (torch.stack([a[i, :, t:t + size, l:l + size] for i, (t, l) in zip(n, spots)]).float() / 255 for a in (low, high))
        gap = net(x) - y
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


def test_art(args):
    """Unseen stills, squeezed as the art was. --hat FILE also tries the big public model."""
    import torch
    db = lambda a, b: 10 * np.log10(65025 / np.mean((a.astype(np.float32) - b) ** 2))
    hat = None
    if args.hat:
        from spandrel import ModelLoader
        hat = ModelLoader(device=args.device).load_from_file(args.hat).eval()
    total = {}
    for p in json.loads((WORK / 'pairs.json').read_text()):
        if p['film'] not in held(args):
            continue
        clean = halve(np.load(WORK / 'stills' / f"{p['still']}.npy")).round().astype(np.uint8)
        for colours, dither in ((40, True), (150, True), (250, True), (150, False)):
            low = squeeze(clean, colours, dither)
            rgba = np.dstack((low, np.full(low.shape[:2], 255, np.uint8)))
            got = {'art': low, 'restored': restore_art(rgba, args.device, args.model)[..., :3],
                   'at most 12': restore_art(rgba, args.device, args.model, 12)[..., :3]}
            if hat and (colours, dither) == (150, True):
                with torch.no_grad():
                    t = hat(torch.from_numpy(low.copy()).permute(2, 0, 1)[None].to(args.device).float() / 255)
                t = (torch.nn.functional.avg_pool2d(t, 4)[0].clamp(0, 1) * 255).permute(1, 2, 0).cpu().numpy()
                got['HAT'] = t
                got['HAT at most 12'] = np.clip(t, low - 12., low + 12.)
            for k, v in got.items():
                total.setdefault((colours, dither), {}).setdefault(k, []).append(db(v, clean))
    for (colours, dither), row in total.items():
        print(f"{colours:4} colours{', dither' if dither else '':10}", '  '.join(f'{k} {np.mean(v):.2f}' for k, v in row.items()))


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
    parser.add_argument('command', choices=('train', 'test', 'train-art', 'test-art'))
    parser.add_argument('--hold-out', default='MVWIN,MVYNT')
    parser.add_argument('--model')
    parser.add_argument('--start')
    parser.add_argument('--hat', help='test-art: file of the public HAT model')
    parser.add_argument('--steps', type=int, default=8000)
    parser.add_argument('--rate', type=float, default=2e-4)
    parser.add_argument('--device', default='cuda')
    args = parser.parse_args()
    art = args.command.endswith('art')
    args.model = args.model or ('restore-art' if art else 'restore')
    args.start = args.start or ('restore' if art else 'base-heldout')
    {'train': train, 'test': test, 'train-art': train_art, 'test-art': test_art}[args.command](args)


if __name__ == '__main__':
    main()
