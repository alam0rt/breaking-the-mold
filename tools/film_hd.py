#!/usr/bin/env python3
"""Upscale the films to 1440x1080 with a model trained on the promo CD's stills.

Most of promo_cd/MovieStills are frames of the films as they were before Sony's
compression, at 640x480. So each is the right answer for one 320x240 frame of the
disc, and Real-ESRGAN's small video model can learn what this film stock and this
compression look like, instead of guessing.

  film_hd.py extract --disc 'Skullmonkeys (Europe).bin'   frames and sound
  film_hd.py match --stills promo_cd/MovieStills          which still is which frame
  film_hd.py masters [--part 0/2]                         the stills in HD, by a big model
  film_hd.py photos --promo promo_cd                      the big photographs of the puppets
  film_hd.py train [--hold-out MVWIN,MVYNT]               without these: to measure
  film_hd.py test --hold-out MVWIN,MVYNT --model NAME     numbers and pictures
  film_hd.py render [FILM ...]                            output/films-hd/*.mp4

The disc must be a raw image (2352 bytes a sector); a plain .iso lacks sound.
Everything stays on this computer, apart from fetching the public models.
Needs ffmpeg, numpy, pillow, torch, torchvision and spandrel (for the masters).
GTX 16xx and T1000 cards calculate wrongly in half precision: train and render
on another one.
"""
import argparse
import hashlib
import json
import subprocess
import sys
import time
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / '.cache' / 'hd-films'
W, H, SCALE, RATE, SECTOR = 320, 240, 4, 15, 2352
SPAN = 2                                    # frames looked at on either side
MODELS = {
    'realesr-general-x4v3': '8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292',
    'realesr-general-wdn-x4v3': '1641f8c4464b9f097c9fdda5589273713f67cf59f3d909e0bd688f0cee269dca',
}


# ---- the disc ---------------------------------------------------------------

def disc_films(f):
    """Names, first sectors and lengths of the films in the root directory."""
    def data(sector):
        f.seek(sector * SECTOR + 24)
        return f.read(2048)
    f.seek(0)
    if f.read(12) != b'\0' + b'\xff' * 10 + b'\0':
        raise SystemExit('The disc must be a raw image with 2352 bytes a sector.')
    root = data(16)[156:190]
    first, size = int.from_bytes(root[2:6], 'little'), int.from_bytes(root[10:14], 'little')
    for sector in range(first, first + size // 2048):
        block, at = data(sector), 0
        while block[at]:
            entry = block[at:at + block[at]]
            name = entry[33:33 + entry[32]].decode('ascii', 'replace').split(';')[0]
            if name.endswith('.STR'):
                yield name[:-4], int.from_bytes(entry[2:6], 'little'), int.from_bytes(entry[10:14], 'little') // 2048
            at += block[at]


def ffmpeg(*args):
    subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-y', *map(str, args)], check=True)


def frames_of(film):
    return np.load(WORK / 'frames' / f'{film}.npy', mmap_mode='r')


def extract(args):
    for folder in ('str', 'frames', 'sound'):
        (WORK / folder).mkdir(parents=True, exist_ok=True)
    films = []
    with open(args.disc, 'rb') as f:
        for name, sector, count in list(disc_films(f)):
            f.seek(sector * SECTOR)
            (WORK / 'str' / f'{name}.str').write_bytes(f.read(count * SECTOR))
            films.append(name)

    def one(name):
        src, raw = WORK / 'str' / f'{name}.str', WORK / 'frames' / f'{name}.rgb'
        ffmpeg('-i', src, '-map', '0:v', '-fps_mode', 'passthrough', '-f', 'rawvideo', '-pix_fmt', 'rgb24', raw,
               '-map', '0:a', WORK / 'sound' / f'{name}.wav')
        a = np.fromfile(raw, np.uint8).reshape(-1, H, W, 3)
        np.save(WORK / 'frames' / f'{name}.npy', a)
        raw.unlink()
        return f'{name}: {len(a)} frames'
    with ThreadPoolExecutor(6) as pool:
        for line in pool.map(one, films):
            print(line)


# ---- pairs ------------------------------------------------------------------

def psnr(a, b):
    return float(10 * np.log10(255**2 / np.mean((a.astype(np.float32) - b) ** 2)))


def match(args):
    """A still belongs to a frame when they are equal but for noise and brightness."""
    def feature(a):
        a = a.reshape(-1, 48, 5, 64, 5, 3).mean((2, 4, 5), dtype=np.float32)[:, 3:-3, 4:-4].reshape(-1, 42 * 56)
        a = a - a.mean(1, keepdims=True)
        return a / (np.linalg.norm(a, axis=1, keepdims=True) + 1e-3)

    films = sorted(p.stem for p in (WORK / 'frames').glob('*.npy'))
    with ThreadPoolExecutor(6) as pool:
        feats = list(pool.map(lambda n: feature(np.asarray(frames_of(n))), films))
    (WORK / 'stills').mkdir(exist_ok=True)
    for old in (WORK / 'stills').glob('*.npy'):
        old.unlink()
    pairs = []
    for path in sorted(Path(args.stills).iterdir(), key=lambda p: p.name.lower()):
        still = np.asarray(Image.open(path).convert('RGB'), np.float32)
        small = still.reshape(H, 2, W, 2, 3).mean((1, 3))
        scores = [f @ feature(small[None])[0] for f in feats]
        best = max(range(len(films)), key=lambda i: scores[i].max())
        n, film = int(scores[best].argmax()), films[best]
        frame = np.asarray(frames_of(film)[n], np.float32)
        # Some films were made brighter or darker after the stills were taken.
        inner = (slice(8, -8), slice(8, -8))
        fit = [np.polyfit(small[inner][..., c].ravel(), frame[inner][..., c].ravel(), 1) for c in range(3)]
        graded = np.stack([small[..., c] * fit[c][0] + fit[c][1] for c in range(3)], -1).clip(0, 255)
        error, score = psnr(graded[inner], frame[inner]), float(scores[best].max())
        good = score > .999 and error > 33 and fit[0][0] > .8
        print(f'{path.name:14}{film:9}{n:5}  {score:.4f}  {error:.1f} dB  {"" if good else "left out"}')
        if good:
            target = np.stack([still[..., c] * fit[c][0] + fit[c][1] for c in range(3)], -1)
            np.save(WORK / 'stills' / f'{path.stem.lower()}.npy', np.rint(target.clip(0, 255)).astype(np.uint8))
            pairs.append(dict(still=path.stem.lower(), film=film, frame=n, psnr=round(error, 2)))
    (WORK / 'pairs.json').write_text(json.dumps(pairs, indent=1))
    print(len(pairs), 'pairs')


# ---- the model --------------------------------------------------------------

def checkpoint(name):
    import torch
    path = ROOT / '.cache' / 'hd-poc' / f'{name}.pth'
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        url = f'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/{path.name}'
        with urllib.request.urlopen(url, timeout=60) as r:
            path.write_bytes(r.read())
    if hashlib.sha256(path.read_bytes()).hexdigest() != MODELS[name]:
        raise SystemExit(f'Unexpected contents: {path}')
    return torch.load(path, map_location='cpu', weights_only=True)['params']


def network(span, weights=None):
    """Real-ESRGAN's SRVGGNetCompact. With span, it also sees the frames around."""
    import torch
    from torch import nn
    from torch.nn import functional as F

    class Net(nn.Module):
        def __init__(self):
            super().__init__()
            layers = []
            for i in range(33):
                layers += [nn.Conv2d(3 * (2 * span + 1) if i == 0 else 64, 64, 3, padding=1), nn.PReLU(64)]
            self.body = nn.Sequential(*layers, nn.Conv2d(64, 3 * SCALE**2, 3, padding=1), nn.PixelShuffle(SCALE))

        def forward(self, x):
            return self.body(x) + F.interpolate(x[:, 3 * span:3 * span + 3], scale_factor=SCALE, mode='nearest')

    net = Net()
    if weights is None:
        strong, weak = map(checkpoint, MODELS)
        weights = {k: v.lerp(weak[k], .5) for k, v in strong.items()}
        first = torch.zeros(64, 3 * (2 * span + 1), 3, 3)
        first[:, 3 * span:3 * span + 3] = weights['body.0.weight']
        weights['body.0.weight'] = first
    net.load_state_dict(weights)
    return net


def critic():
    """Learns to tell the model's pictures from HD stills, patch by patch: an
    average of all possible details, which is what blur is, does not fool it."""
    from torch import nn
    from torch.nn.utils.parametrizations import spectral_norm
    layers, wide = [], 3
    for to, step in ((48, 1), (96, 2), (192, 2), (192, 1)):
        layers += [spectral_norm(nn.Conv2d(wide, to, 4 if step == 2 else 3, step, 1)), nn.LeakyReLU(.2, True)]
        wide = to
    return nn.Sequential(*layers, nn.Conv2d(wide, 1, 3, 1, 1))


def window(film, n, span=SPAN):
    """The frame with its neighbours, 3 * (2 * span + 1) channels first."""
    a = frames_of(film)
    picks = [a[min(max(n + d, 0), len(a) - 1)] for d in range(-span, span + 1)]
    return np.concatenate(picks, -1).transpose(2, 0, 1)


def held(args):
    return set(filter(None, args.hold_out.split(',')))


def finer_stills(names):
    """The stills at 1280x960, as the untrained model draws them. Kept on disk."""
    import torch
    from torch.nn import functional as F
    teacher = None
    for name in names:
        path = WORK / 'stills' / f'{name}.x2.npy'
        if not path.exists():
            teacher = teacher or network(0).cuda().half().eval()
            still = torch.from_numpy(np.load(WORK / 'stills' / f'{name}.npy')).permute(2, 0, 1)[None].cuda()
            with torch.no_grad():
                a = F.avg_pool2d(teacher(still.half() / 255).float(), 2).clamp(0, 1)[0]
            np.save(path, (a * 255).round().byte().cpu().numpy())
        yield np.load(path)


def masters(args):
    """Every still at 1280x960, drawn by HAT: too slow for films, fine for 64 pictures."""
    import torch
    from spandrel import ModelLoader
    from torch.nn import functional as F
    path = WORK / 'models' / '4xNomos8kHAT-L_otf.pth'
    if not path.exists():
        path.parent.mkdir(exist_ok=True)
        part = path.with_suffix(f'.{args.part[0]}')
        urllib.request.urlretrieve(f'https://github.com/Phhofm/models/releases/download/{path.stem}/{path.name}', part)
        part.replace(path)
    net = ModelLoader(device='cpu').load_from_file(str(path)).model.cuda().eval()
    part, parts = map(int, args.part.split('/'))
    tile, edge = 192, 16
    for p in json.loads((WORK / 'pairs.json').read_text())[part::parts]:
        to = WORK / 'stills' / f"{p['still']}.hd.npy"
        if to.exists():
            continue
        begun = time.time()
        still = torch.from_numpy(np.load(WORK / 'stills' / f"{p['still']}.npy")).permute(2, 0, 1)[None].cuda().float() / 255
        h, w = still.shape[2:]
        big = torch.zeros(1, 3, h * 4, w * 4, device='cuda')
        for y in range(0, h, tile):
            for x in range(0, w, tile):
                t, l = max(y - edge, 0), max(x - edge, 0)
                b, r = min(y + tile, h), min(x + tile, w)
                with torch.inference_mode(), torch.autocast('cuda', torch.bfloat16):
                    got = net(still[:, :, t:b + edge, l:r + edge]).float()
                big[:, :, y * 4:b * 4, x * 4:r * 4] = got[:, :, (y - t) * 4:(b - t) * 4, (x - l) * 4:(r - l) * 4]
        # The big model shifts colours a little. Broad areas must stay as they were.
        off = F.avg_pool2d(still - F.avg_pool2d(big, 4), 33, 1, 16, count_include_pad=False)
        hd = (F.avg_pool2d(big, 2) + F.interpolate(off, scale_factor=2, mode='bilinear')).clamp(0, 1)
        back = psnr((F.avg_pool2d(hd, 2) * 255).cpu().numpy(), (still * 255).cpu().numpy())
        np.save(to, (hd[0] * 255).round().byte().cpu().numpy())
        print(f"{p['still']:10} {back:.1f} dB from the still  {time.time() - begun:.0f} s", flush=True)


def photos(args):
    """The puppets, photographed at 1528x1146: no frames of a film, but real detail."""
    found = []
    for path in sorted(p for d in ('Characters', 'Promo Photos', 'Klaymen') for p in (Path(args.promo) / d).iterdir()):
        if path.suffix.lower() not in ('.jpg', '.tif') or path.name == 'KLAYMEN.JPG':     # the same as Klaymen02
            continue
        im = Image.open(path).convert('RGB')
        if im.width < 1300:
            continue
        w, h = min(im.width, im.height * 4 // 3), min(im.height, im.width * 3 // 4)
        l, t = (im.width - w) // 2, (im.height - h) // 2
        found.append(np.asarray(im.crop((l, t, l + w, t + h)).resize((W * 4, H * 4), Image.Resampling.LANCZOS)))
        print(path.name)
    np.save(WORK / 'photos.npy', np.stack(found).transpose(0, 3, 1, 2))


def compress(x, scale):
    """What Sony's encoder does to pictures (0 to 1): the tables are those of port/spec/mdec.c."""
    import torch
    from torch.nn import functional as F
    quant = torch.tensor([
        2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38,
        22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
        26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83], device=x.device).view(8, 8).float()
    n = torch.arange(8, device=x.device).float()
    wave = torch.cos((2 * n[None] + 1) * n[:, None] * torch.pi / 16) * .5
    wave[0] = 8 ** -.5
    size = quant * scale / 8
    size[0, 0] = 2

    def blocks(p):
        b, h, w = p.shape
        c = wave @ p.view(b, h // 8, 8, w // 8, 8).transpose(2, 3) @ wave.T
        return (wave.T @ ((c / size).round() * size) @ wave).transpose(2, 3).reshape(b, h, w)

    r, g, b = (x * 255).unbind(1)
    light = .299 * r + .587 * g + .114 * b
    halves = [F.avg_pool2d(c[:, None], 2)[:, 0] for c in ((r - light) / 1.402, (b - light) / 1.772)]
    red, blue = (F.interpolate(blocks(c)[:, None], scale_factor=2, mode='bilinear')[:, 0] for c in halves)
    light = blocks(light - 128) + 128
    out = torch.stack([light + 1.402 * red, light - .3437 * blue - .7143 * red, light + 1.772 * blue], 1)
    return out.clamp(0, 255).round() / 255


def photo_pair(photo, size):
    """A piece of a photograph, and how the disc would show it, with its neighbours in time."""
    import torch
    from torch.nn import functional as F
    from random import choice, randint, random, uniform
    big = photo.float()[None] / 255
    if random() < .5:
        big = big.flip(3)
    # The photographs are much warmer than the films.
    tint = torch.tensor([uniform(.6, 1.1), uniform(.8, 1.25), uniform(.8, 1.7)], device=big.device).view(1, 3, 1, 1)
    big = (big * tint * uniform(.7, 1.2)).clamp(0, 1)
    dy, dx = (randint(-6, 6), randint(-6, 6)) if random() < .4 else (0, 0)
    times = torch.cat([big.roll((d * dy, d * dx), (2, 3)) for d in range(-SPAN, SPAN + 1)])
    low = compress(F.avg_pool2d(times, 4), choice(range(1, 6)))
    spots = [(randint(4, H - size - 4), randint(4, W - size - 4)) for _ in range(3)]
    t, l = max(spots, key=lambda s: float(big[0, :, 4 * s[0]:4 * (s[0] + size), 4 * s[1]:4 * (s[1] + size)].std()))
    return (low[:, :, t:t + size, l:l + size].reshape(-1, size, size),
            big[0, :, 4 * t:4 * (t + size), 4 * l:4 * (l + size)])


def train(args):
    import torch
    import torchvision
    from torch.nn import functional as F
    torch.manual_seed(1)
    dev, out = 'cuda', held(args)
    pairs = [p for p in json.loads((WORK / 'pairs.json').read_text()) if p['film'] not in out]
    x = torch.from_numpy(np.stack([window(p['film'], p['frame']) for p in pairs])).to(dev)
    y = torch.from_numpy(np.stack([np.load(WORK / 'stills' / f"{p['still']}.npy") for p in pairs])).permute(0, 3, 1, 2).to(dev)
    start = torch.load(WORK / f'{args.start}.pth', weights_only=True) if args.start else None
    net = network(SPAN, start).to(dev, memory_format=torch.channels_last)
    judge = critic().to(dev)
    judge_opt = torch.optim.Adam(judge.parameters(), 2e-4, betas=(.5, .99))

    # Beyond 640x480 there is no right answer: there, keep to what the untrained
    # model makes of the still itself.
    names = [p['still'] for p in pairs]
    made = (np.load(WORK / 'stills' / f'{n}.hd.npy') for n in names) if args.masters else finer_stills(names)
    fine = torch.stack([torch.from_numpy(a) for a in made]).to(dev)
    vgg = torchvision.models.vgg16(weights='IMAGENET1K_V1').features[:16].to(dev).eval().requires_grad_(False)
    mean, std = (torch.tensor(v, device=dev).view(1, 3, 1, 1) for v in ((.485, .456, .406), (.229, .224, .225)))

    def features(t):
        t, result = (t - mean) / std, []
        for i, layer in enumerate(vgg):
            t = layer(t)
            if i in (3, 8, 15):
                result.append(t)
        return result

    opt = torch.optim.Adam(net.parameters(), 2e-4, betas=(.9, .99))
    plan = torch.optim.lr_scheduler.OneCycleLR(opt, 2e-4, total_steps=args.steps, pct_start=.05)
    scaler = torch.amp.GradScaler()
    average = {k: v.detach().clone() for k, v in net.state_dict().items()}
    album = torch.from_numpy(np.load(WORK / 'photos.npy')).to(dev) if args.photos else None
    size, batch, begun, seen = 56, 8, time.time(), []
    print(f'{len(pairs)} pairs, {args.steps} steps', flush=True)
    for step in range(1, args.steps + 1):
        lows, highs, fines = [], [], []
        shots = batch // 2 if args.photos else 0
        for _ in range(shots):
            low, big = photo_pair(album[int(torch.randint(len(album), ()))], size)
            lows.append(low)
            fines.append(big)
            highs.append(F.avg_pool2d(big[None], 2)[0])
        for _ in range(batch - shots):
            i = int(torch.randint(len(pairs), ()))
            # Darkness is most of these pictures. Prefer the busier of two places.
            spots = [(int(torch.randint(H - size, ())), int(torch.randint(W - size, ()))) for _ in range(2)]
            t, l = max(spots, key=lambda s: float(y[i, :, 2 * s[0]:2 * (s[0] + size), 2 * s[1]:2 * (s[1] + size)].float().std()))
            crop = [a[i, :, k * t:k * (t + size), k * l:k * (l + size)].float() / 255 for a, k in ((x, 1), (y, 2), (fine, 4))]
            if torch.rand(()) < .5:
                crop = [c.flip(2) for c in crop]
            if torch.rand(()) < .5:             # time may run backwards
                crop[0] = crop[0].view(-1, 3, size, size).flip(0).reshape(-1, size, size)
            gain = .7 + .6 * float(torch.rand(()))
            for to, c in zip((lows, highs, fines), crop):
                to.append(c * gain)
        low, high, finer = map(torch.stack, (lows, highs, fines))
        with torch.autocast(dev):
            got = net(low.to(memory_format=torch.channels_last))
            half = F.avg_pool2d(got, 2)
            look = sum(F.l1_loss(a, b) for a, b in zip(features(got if args.masters else half),
                                                               features(finer if args.masters else high)))
        still, detail = (.25, 1) if args.masters else (1, .25)
        if args.photos:                     # these are right to the last pixel
            with torch.autocast(dev):
                look = look + sum(F.l1_loss(a, b) for a, b in zip(features(got[:shots]), features(finer[:shots])))
        loss = still * F.l1_loss(half.float(), high) + detail * F.l1_loss(got.float(), finer) + args.look * look.float()
        if args.sharp and step > args.steps // 20:
            # Hinge loss. Without half precision: small numbers matter here.
            fake = got.float()
            judge.requires_grad_(True)
            wrong = F.relu(1 - judge(finer[:shots] if shots else finer)).mean() + F.relu(1 + judge(fake.detach())).mean()
            judge_opt.zero_grad(set_to_none=True)
            wrong.backward()
            judge_opt.step()
            judge.requires_grad_(False)
            loss = loss - args.sharp * judge(fake).mean()
        opt.zero_grad(set_to_none=True)
        scaler.scale(loss).backward()
        scaler.step(opt)
        scaler.update()
        plan.step()
        with torch.no_grad():
            for k, v in net.state_dict().items():
                average[k].lerp_(v, 1 - min(.999, step / (step + 10)))
        seen.append(loss.detach())
        if step % 250 == 0 or step == args.steps:
            print(f'{step:6} loss {float(torch.stack(seen).mean()):.4f}  {time.time() - begun:.0f} s', flush=True)
            seen = []
            torch.save({k: v.cpu() for k, v in average.items()}, WORK / f'{args.model}.pth')


def load(name, dev='cuda'):
    import torch
    span = SPAN
    weights = None
    if name == 'untrained':
        span = 0
    else:
        weights = torch.load(WORK / f'{name}.pth', map_location='cpu', weights_only=True)
    return network(span, weights).to(dev, memory_format=torch.channels_last).half().eval(), span


def test(args):
    """Against the 640x480 stills of films that the model has never seen."""
    import torch
    from torch.nn import functional as F
    pairs = [p for p in json.loads((WORK / 'pairs.json').read_text()) if p['film'] in held(args)]
    names = ['bicubic', 'untrained', args.model]
    nets = {n: load(n) for n in names[1:]}
    folder = WORK / 'test' / args.model
    folder.mkdir(parents=True, exist_ok=True)
    total = {n: [] for n in names}
    for p in pairs:
        still = np.load(WORK / 'stills' / f"{p['still']}.npy")
        low = Image.fromarray(np.asarray(frames_of(p['film'])[p['frame']]))
        views = {'bicubic': low.resize((W * 4, H * 4), Image.Resampling.BICUBIC)}
        halves = {'bicubic': np.asarray(low.resize((W * 2, H * 2), Image.Resampling.BICUBIC))}
        for n, (net, span) in nets.items():
            with torch.no_grad():
                t = net(torch.from_numpy(window(p['film'], p['frame'], span))[None].cuda().half() / 255).float().clamp(0, 1)
            views[n], halves[n] = (Image.fromarray((v[0] * 255).round().byte().permute(1, 2, 0).cpu().numpy())
                                   for v in (t, F.avg_pool2d(t, 2)))
        for n in names:
            total[n].append(psnr(np.asarray(halves[n]), still))
        print(p['still'].ljust(10), *(f'{n} {total[n][-1]:.2f}' for n in names))
        sheet = Image.new('RGB', (W * 8, H * 8))
        views['still'] = Image.fromarray(still).resize((W * 4, H * 4), Image.Resampling.BICUBIC)
        for i, v in enumerate(views.values()):
            sheet.paste(v, (i % 2 * W * 4, i // 2 * H * 4))
        sheet.save(folder / f"{p['still']}.png")
    print('mean      ', *(f'{n} {np.mean(total[n]):.2f}' for n in names), f'dB; pictures in {folder}')


# ---- the films --------------------------------------------------------------

def render(args):
    import torch
    from torch.nn import functional as F
    net, span = load(args.model)
    args.out.mkdir(parents=True, exist_ok=True)
    films = args.films or sorted(p.stem for p in (WORK / 'frames').glob('*.npy'))
    for film in films:
        count, begun = len(frames_of(film)), time.time()
        done, part = args.out / f'{film}.mp4', args.out / f'{film}.part.mp4'
        size = '1440x1080'
        enc = subprocess.Popen(
            ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', size, '-r', str(RATE), '-i', '-',
             '-i', str(WORK / 'sound' / f'{film}.wav'), '-map', '0:v', '-map', '1:a',
             '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p',
             '-c:v', 'libx264', '-preset', 'medium', '-crf', '16', '-threads', '6', '-colorspace', 'bt709',
             '-color_primaries', 'bt709', '-color_trc', 'bt709', '-c:a', 'aac', '-b:a', '192k', '-ar', '48000',
             '-movflags', '+faststart', str(part)], stdin=subprocess.PIPE)
        for n in range(count):
            with torch.no_grad():
                t = net(torch.from_numpy(window(film, n, span))[None].cuda().half() / 255).float()
                t = F.interpolate(t, size=(1080, 1440), mode='bicubic', align_corners=False).clamp(0, 1)
                enc.stdin.write((t[0] * 255).round().byte().permute(1, 2, 0).contiguous().cpu().numpy().tobytes())
        enc.stdin.close()
        if enc.wait():
            raise SystemExit(f'ffmpeg failed on {film}')
        part.replace(done)
        print(f'{film}: {count} frames, {count / (time.time() - begun):.1f} a second -> {done}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('extract')
    p.add_argument('--disc', required=True)
    p = sub.add_parser('match')
    p.add_argument('--stills', required=True)
    p = sub.add_parser('masters')
    p.add_argument('--part', default='0/1', help='to share the work: 0/2 on one card and 1/2 on another')
    p = sub.add_parser('photos')
    p.add_argument('--promo', required=True)
    p = sub.add_parser('train')
    p.add_argument('--hold-out', default='')
    p.add_argument('--masters', action='store_true', help='aim at the HD stills')
    p.add_argument('--photos', action='store_true', help='learn from the photographs too')
    p.add_argument('--sharp', type=float, default=0, help='weight of the critic that punishes blur, such as .005')
    p.add_argument('--start', default='', help='a trained model to go on from')
    p.add_argument('--steps', type=int, default=6000)
    p.add_argument('--look', type=float, default=.03, help='weight of looking alike over being equal')
    p.add_argument('--model', default='films')
    p = sub.add_parser('test')
    p.add_argument('--hold-out', required=True)
    p.add_argument('--model', default='films')
    p = sub.add_parser('render')
    p.add_argument('films', nargs='*')
    p.add_argument('--model', default='films')
    p.add_argument('--out', type=Path, default=ROOT / 'output' / 'films-hd')
    args = parser.parse_args()
    globals()[args.command](args)


if __name__ == '__main__':
    sys.exit(main())
