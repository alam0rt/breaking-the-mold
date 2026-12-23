#!/usr/bin/env python3
"""Turn GAME.BLB into a folder of source-like files, and build it back.

  blb_project.py unpack GAME.BLB DIR [--previews]
  blb_project.py pack DIR NEW.BLB
  blb_project.py check GAME.BLB...      unpack, pack, compare every byte

This undoes what the original packing tool must have done. DIR holds:

  project.json            title tables, play sequence and disc order
  levels/NN_CODE/         level.json (sprite and sound lists) and the other assets
  sprites/NAME/           sprite.json and one indexed PNG per distinct frame
  sounds/NAME.adpcm       SPU samples
  pictures/, screens/, credits/

Each sprite and sound is stored once, although the BLB repeats it in every level
that uses it. Everything that can be worked out is left out of DIR and computed
by `pack`: sector numbers, sizes, tables of contents, memory figures, shared
data for identical sprites, and sprite compression.

A sprite whose compressed form cannot be reproduced exactly is kept as raw.bin.
Only the PNG's pixel indices are used; colours come from sprite.json. Pictures
are kept in their compressed form. --previews adds a previews/ folder, which `pack`
ignores: pictures and stage layers as PNG, sounds as WAV (at a guessed 22050 Hz). Names come from cracked_names.csv; the others are the id.
Needs only the Python standard library.
"""
import argparse
import json
import math
import re
import struct
import sys
import tempfile
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.extract_blb.asset_names import lookup_name  # noqa: E402

SECTOR = 2048
HEADER = 0x1000
SEQ_MAX = 92
KINDS = {100: 'tile_header', 101: 'vram_slots', 200: 'tilemaps', 201: 'layers', 300: 'tile_pixels',
         301: 'tile_palettes', 302: 'tile_flags', 303: 'animated_tiles', 400: 'palettes', 401: 'palette_anim',
         500: 'collision', 501: 'entities', 502: 'vram_rects', 503: 'anim_offsets', 504: 'vehicle_path',
         700: 'demo_input'}
# Header table positions. The game reads the picture table from 0xCCC (8007ABCC).
LAYOUTS = {
    'europe': dict(movie=28, pictures=0xCCC, screens=0xECC, credits=0xF18, counts=0xF30, modes=0xF36, index=0xF92),
    'japan': dict(movie=24, pictures=0xCB0, screens=0xEB0, credits=0xEFC, counts=0xF14, modes=0xF1A, index=0xF76),
}


def align(n, to):
    return (n + to - 1) // to * to


def sectors(n):
    return align(n, SECTOR) // SECTOR


def text(b):
    return b.split(b'\0')[0].decode('latin-1')


def dump(path, obj):
    s = json.dumps(obj, indent=1, ensure_ascii=False)
    # Keep short number lists on one line.
    s = re.sub(r'\[[^\[\]{}"]*\]', lambda m: ' '.join(m[0].split()), s)
    path.write_text(s + '\n')


def read_toc(b):
    """[(type, bytes, offset)] of a {count, {type, size, offset}...} block, or None."""
    n = struct.unpack_from('<I', b)[0] if len(b) >= 4 else 0
    if not 0 < n < 5000 or 4 + 12 * n > len(b):
        return None
    toc = [struct.unpack_from('<3I', b, 4 + 12 * i) for i in range(n)]
    if any(o < 4 + 12 * n or o + z > len(b) for _, z, o in toc):
        return None
    return [(t, b[o:o + z], o) for t, z, o in toc]


def build_toc(items):
    head, body = [struct.pack('<I', len(items))], bytearray()
    start = 4 + 12 * len(items)
    for t, b in items:
        body += bytes(-len(body) % 4)
        head.append(struct.pack('<3I', t, len(b), start + len(body)))
        body += b
    return b''.join(head) + bytes(body)


# --- PNG (8-bit indexed only) -------------------------------------------------

def write_png(path, w, h, pixels, rgb=b'', alpha=b'', kind=3):
    chunk = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    row = w * {3: 1, 2: 3, 6: 4}[kind]
    raw = b''.join(b'\0' + pixels[y * row:(y + 1) * row] for y in range(h))
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, kind, 0, 0, 0))
                     + (chunk(b'PLTE', rgb) + chunk(b'tRNS', alpha) if kind == 3 else b'')
                     + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def read_png(path):
    b = path.read_bytes()
    p, data = 8, b''
    while p < len(b):
        n, t = struct.unpack_from('>I4s', b, p)
        if t == b'IHDR':
            w, h, depth, kind, _, _, lace = struct.unpack_from('>IIBBBBB', b, p + 8)
            if (depth, kind, lace) != (8, 3, 0):
                raise SystemExit(f'{path}: must be an 8-bit indexed PNG without interlacing')
        elif t == b'IDAT':
            data += b[p + 8:p + 8 + n]
        p += n + 12
    raw, out, prev = zlib.decompress(data), bytearray(), bytes(w)
    for y in range(h):
        f, line = raw[y * (w + 1)], bytearray(raw[y * (w + 1) + 1:(y + 1) * (w + 1)])
        if f:
            for x in range(w):
                a, u, c = (line[x - 1] if x else 0), prev[x], (prev[x - 1] if x else 0)
                if f == 4:
                    e = a + u - c
                    near = min((abs(e - a), 0, a), (abs(e - u), 1, u), (abs(e - c), 2, c))[2]
                line[x] = (line[x] + (a if f == 1 else u if f == 2 else (a + u) // 2 if f == 3 else near)) & 255
        out += line
        prev = line
    return w, h, bytes(out)


# --- Sprites ------------------------------------------------------------------

FRAME = '<IHhhHHhhhhHHHII'
FIELDS = ('event', 'hold', 'origin_x', 'origin_y', 'width', 'height', 'move_x', 'move_y',
          'hit_x', 'hit_y', 'hit_w', 'hit_h', 'word_1a', 'flags')


def compress(w, h, px):
    """Runs of {new line, skip, copy}. A lone transparent pixel stays in its run."""
    cmds, body = [], bytearray()
    for y in range(h):
        row = px[y * w:(y + 1) * w]
        end, x, line = len(row.rstrip(b'\0')), 0, bool(y) << 15
        while True:
            skip = 0
            while x + skip < end and skip < 127 and not row[x + skip]:
                skip += 1
            x += skip
            n = 0
            while x + n < end and n < 255 and (row[x + n] or row[x + n + 1]):
                n += 1
            cmds.append(line | skip << 8 | n)
            body += row[x:x + n]
            x += n
            line = 0
            if x >= end:
                break
    return struct.pack(f'<H{len(cmds)}H', len(cmds), *cmds) + bytes(body)


def expand(b, p, w, h):
    n = struct.unpack_from('<H', b, p)[0]
    px, q, x, y = bytearray(w * h), p + 2 + 2 * n, 0, 0
    for c in struct.unpack_from(f'<{n}H', b, p + 2):
        if c >> 15:
            x, y = 0, y + 1
        x += c >> 8 & 127
        k = c & 255
        if k and (y >= h or x + k > w):
            return None
        px[y * w + x:y * w + x + k] = b[q:q + k]
        x, q = x + k, q + k
    return bytes(px)


def pack_images(images, leftover, original=None):
    """(offsets, data). The original converter compressed each frame into one
    buffer it never cleared, so the bytes after a frame are what an earlier frame
    left there. `leftover` holds those that came from outside this sprite; given
    the original data, it is filled in."""
    buffer, data, at = bytearray(), bytearray(), []
    for i, (w, h, px) in enumerate(images):
        e = compress(w, h, px)
        n = align(len(e), 4)
        buffer += bytes(max(0, n - len(buffer)))
        buffer[:len(e)] = e
        at.append(len(data))
        if original is not None:
            real = original[len(data) + len(e):len(data) + n]
            if real != buffer[len(e):n]:
                leftover[str(i)] = real.hex()
        pad = bytes.fromhex(leftover.get(str(i), ''))
        if pad and len(pad) == n - len(e):
            buffer[len(e):n] = pad
        data += buffer[:n]
    return at, bytes(data)


def parse_sprite(b):
    """(sprite.json contents, images), or None if this is not a plain sprite."""
    count, meta, data, pal = struct.unpack_from('<HHII', b)
    anims = [struct.unpack_from('<I4H', b, 12 + 12 * i) for i in range(count)]
    if len(b) != pal + 512:
        return None
    images, where, frames = [], {}, []
    for i in range(sum(a[1] for a in anims)):
        f = struct.unpack_from(FRAME, b, meta + 36 * i)
        key = (f[14], f[4], f[5])
        if key not in where:
            px = expand(b, data + f[14], f[4], f[5])
            if px is None:
                return None
            where[key] = len(images)
            images.append((f[4], f[5], px))
        frames.append(dict(zip(FIELDS, f), image=where[key]))
    leftover = {}
    pack_images(images, leftover, b[data:pal])
    return dict(animations=[list(a) for a in anims], frames=frames,
                palette=list(struct.unpack_from('<256H', b, pal)), leftover=leftover), images


def build_sprite(info, images):
    at, data = pack_images(images, info.get('leftover', {}))
    meta = 12 + 12 * len(info['animations'])
    start = meta + 36 * len(info['frames'])
    out = struct.pack('<HHII', len(info['animations']), meta, start, start + len(data))
    out += b''.join(struct.pack('<I4H', *a) for a in info['animations'])
    for f in info['frames']:
        w, h, _ = images[f['image']]
        out += struct.pack(FRAME, *(dict(f, width=w, height=h)[k] for k in FIELDS), at[f['image']])
    return out + data + struct.pack('<256H', *info['palette'])


class Library:
    """Sprites or sounds, one copy of each distinct (id, contents)."""

    def __init__(self, root, kind):
        self.root, self.kind, self.known, self.raw = root / f'{kind}s', kind, {}, []
        self.root.mkdir()

    def add(self, id_, b):
        if (id_, b) not in self.known:
            stem = re.sub(r'\W', '_', lookup_name(id_, 'sound' if self.kind == 'sound' else 'sprite') or f'{id_:08X}')
            name, n = stem, 1
            while name in self.known.values():
                n += 1
                name = f'{stem}__{n}'
            self.known[id_, b] = name
            (self.save_sprite if self.kind == 'sprite' else self.save_sound)(name, b)
        return f'{id_:08X} {self.known[id_, b]}'

    def save_sound(self, name, b):
        (self.root / f'{name}.adpcm').write_bytes(b)

    def save_sprite(self, name, b):
        d = self.root / name
        d.mkdir()
        parsed = parse_sprite(b)
        if not parsed or build_sprite(*parsed) != b:
            self.raw.append(name)
            (d / 'raw.bin').write_bytes(b)
            return
        info, images = parsed
        dump(d / 'sprite.json', info)
        rgb = bytes((c >> s & 31) * 255 // 31 for c in info['palette'] for s in (0, 5, 10))
        for i, (w, h, px) in enumerate(images):
            write_png(d / f'{i:03}.png', w, h, px, rgb, b'\0')


def load_sprite(d):
    if (d / 'raw.bin').exists():
        return (d / 'raw.bin').read_bytes()
    info = json.loads((d / 'sprite.json').read_text())
    n = 1 + max((f['image'] for f in info['frames']), default=-1)
    return build_sprite(info, [read_png(d / f'{i:03}.png') for i in range(n)])


# --- Pictures (PlayStation MDEC still, version 2) -----------------------------

def vlc_table():
    t = {'11': (0, 1), '011': (1, 1), '0100': (0, 2), '0101': (2, 1), '00101': (0, 3), '00110': (4, 1),
         '00111': (3, 1), '000100': (7, 1), '000101': (6, 1), '000110': (1, 2), '000111': (5, 1),
         '0000100': (2, 2), '0000101': (9, 1), '0000110': (0, 4), '0000111': (8, 1)}
    for prefix, codes in (
            ('00100', [(13, 1), (0, 6), (12, 1), (11, 1), (3, 2), (1, 3), (0, 5), (10, 1)]),
            ('0000001', [(16, 1), (5, 2), (0, 7), (2, 3), (1, 4), (15, 1), (14, 1), (4, 2)]),
            ('00000001', [(0, 11), (8, 2), (4, 3), (0, 10), (2, 4), (7, 2), (21, 1), (20, 1),
                          (0, 9), (19, 1), (18, 1), (1, 5), (3, 3), (0, 8), (6, 2), (17, 1)]),
            ('000000001', [(10, 2), (9, 2), (5, 3), (3, 4), (2, 5), (1, 7), (1, 6), (0, 15),
                           (0, 14), (0, 13), (0, 12), (26, 1), (25, 1), (24, 1), (23, 1), (22, 1)]),
            ('0000000001', [(0, 31 - i) for i in range(16)]),
            ('00000000001', [(0, 40 - i) for i in range(9)] + [(1, 14 - i) for i in range(7)]),
            ('000000000001', [(1, 18), (1, 17), (1, 16), (1, 15), (6, 3), (16, 2), (15, 2), (14, 2),
                              (13, 2), (12, 2), (11, 2), (31, 1), (30, 1), (29, 1), (28, 1), (27, 1)])):
        bits = len(codes).bit_length() - 1
        t.update({prefix + format(i, f'0{bits}b'): c for i, c in enumerate(codes)})
    return t


QUANT = (2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38,
         22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
         26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83)
ZIGZAG = sorted(range(64), key=lambda i: (i // 8 + i % 8, i // 8 if (i // 8 + i % 8) % 2 else i % 8))
COS = [[(math.sqrt(.125) if u == 0 else .5) * math.cos((2 * x + 1) * u * math.pi / 16) for u in range(8)]
       for x in range(8)]


def decode_picture(b, codes=vlc_table(), w=320, h=256):
    _, magic, scale, version = struct.unpack_from('<4H', b)
    if magic != 0x3800 or version != 2:
        return None
    b += bytes(len(b) % 2)
    s, p = ''.join(format(v, '016b') for v in struct.unpack_from(f'<{len(b) // 2 - 4}H', b, 8)) + '0' * 64, 0
    out = bytearray(w * h * 3)
    signed = lambda v: v - 1024 * (v > 511)
    for mx in range(w // 16):
        for my in range(h // 16):
            blocks = []
            for _ in range(6):
                c, k = [0.0] * 64, 0
                c[0] = signed(int(s[p:p + 10], 2)) * 2
                p += 10
                while s[p:p + 2] != '10':
                    if s[p:p + 6] == '000001':
                        run, level = int(s[p + 6:p + 12], 2), signed(int(s[p + 12:p + 22], 2))
                        p += 22
                    else:
                        n = next((n for n in range(2, 17) if s[p:p + n] in codes), None)
                        if n is None:
                            return None
                        run, level = codes[s[p:p + n]]
                        level = -level if s[p + n] == '1' else level
                        p += n + 1
                    k += run + 1
                    if k > 63:
                        return None
                    c[ZIGZAG[k]] = level * QUANT[ZIGZAG[k]] * scale / 8
                p += 2
                t = [[sum(COS[x][u] * c[v * 8 + u] for u in range(8)) for x in range(8)] for v in range(8)]
                blocks.append([[sum(COS[y][v] * t[v][x] for v in range(8)) for x in range(8)] for y in range(8)])
            cr, cb, *luma = blocks
            for y in range(16):
                for x in range(16):
                    l = luma[(y >> 3) * 2 + (x >> 3)][y & 7][x & 7] + 128
                    r, u = cr[y >> 1][x >> 1], cb[y >> 1][x >> 1]
                    o = ((my * 16 + y) * w + mx * 16 + x) * 3
                    out[o:o + 3] = bytes(max(0, min(255, int(v))) for v in
                                         (l + 1.402 * r, l - .3437 * u - .7143 * r, l + 1.772 * u))
    return bytes(out)


# --- Blocks of assets ---------------------------------------------------------

def unpack_block(b, folder, sprites, sounds, where):
    """Write a level block's assets; return its description."""
    folder.mkdir(parents=True, exist_ok=True)
    out = []
    toc = read_toc(b)
    volumes = next((x for t, x, _ in toc if t == 602), b'')
    for t, x, _ in toc:
        inner = read_toc(x) if t in (600, 601) else None
        if t == 600 and inner:
            disc = sorted(range(len(inner)), key=lambda i: (inner[i][2], i))
            item = {'sprites': [sprites.add(inner[i][0], inner[i][1]) for i in disc]}
            if disc != sorted(disc):
                item['index_order'] = [disc.index(i) for i in range(len(inner))]
        elif t == 601 and inner and len(volumes) == 4 * len(inner):
            item = {'sounds': [sounds.add(i, s) + ' ' + volumes[4 * n:4 * n + 4].hex()
                               for n, (i, s, _) in enumerate(inner)]}
        elif t == 602 and any('sounds' in i for i in out):
            continue
        else:
            name = f'{t}_{KINDS.get(t, "data")}.bin'
            (folder / name).write_bytes(x)
            item = {'file': name}
        out.append(item)
    if build_block(out, folder, sprites.root.parent, {}) != b[:len(build_toc([(t, x) for t, x, _ in toc]))]:
        raise SystemExit(f'{where}: block layout not understood')
    return out


def build_block(items, folder, root, cache):
    def load(kind, name):
        if (kind, name) not in cache:
            cache[kind, name] = (load_sprite(root / 'sprites' / name) if kind == 'sprite'
                                 else (root / 'sounds' / f'{name}.adpcm').read_bytes())
        return cache[kind, name]

    out = []
    for item in items:
        if 'file' in item:
            out.append((int(item['file'].split('_')[0]), (folder / item['file']).read_bytes()))
        elif 'sounds' in item:
            rows = [s.split() for s in item['sounds']]
            out.append((601, build_toc([(int(i, 16), load('sound', n)) for i, n, _ in rows])))
            out.append((602, b''.join(bytes.fromhex(v) for _, _, v in rows)))
        else:
            rows, at, body, toc = [s.split() for s in item['sprites']], {}, bytearray(), []
            for i, n in rows:
                b = load('sprite', n)
                if b not in at:                             # identical sprites share data
                    body += bytes(-len(body) % 4)
                    at[b] = len(body)
                    body += b
                toc.append(struct.pack('<3I', int(i, 16), len(b), 4 + 12 * len(rows) + at[b]))
            order = item.get('index_order', range(len(rows)))
            out.append((600, struct.pack('<I', len(rows)) + b''.join(toc[i] for i in order) + bytes(body)))
    return build_toc(out)


# --- Whole file ---------------------------------------------------------------

def draw_layers(files, out, stem):
    """One PNG per tile layer. `files` maps asset type to bytes."""
    sys.path.append(str(Path(__file__).resolve().parent / 'level_editor'))
    from stage import ATLAS_COLS, Stage, StageError, parse_header100, parse_layers
    stage = Stage.__new__(Stage)
    stage.map_seg = stage.tile_seg = files
    try:
        stage.header = parse_header100(files[100])
        width, _, atlas = stage.atlas()
        layers = parse_layers(files[201], files[200])
    except StageError as e:
        raise ValueError(e)
    cache = {}

    def tile(cell, tints):
        n, tint = cell & 0x7FF, tuple(tints[cell >> 12])
        if (n, tint) not in cache:
            at = (n // ATLAS_COLS * 16 * width + n % ATLAS_COLS * 16) * 4
            t = bytearray(b''.join(atlas[at + y * width * 4:][:64] for y in range(16))) if n else bytearray(1024)
            if n:
                for c, v in enumerate(tint):                # 128 leaves the colour alone
                    t[c::4] = t[c::4].translate(bytes(min(255, i * v // 128) for i in range(256)))
            cache[n, tint] = [bytes(t[y * 64:y * 64 + 64]) for y in range(16)]
        return cache[n, tint]

    for layer in layers:
        w, h = layer['w'], layer['h']
        if not w or not h:
            continue
        cells = struct.unpack(f'<{w * h}H', layer['tiles'])
        rows = []
        for y in range(h):
            line = [tile(c, layer['tints']) for c in cells[y * w:(y + 1) * w]]
            rows += [b''.join(t[i] for t in line) for i in range(16)]
        write_png(out / f"{stem}_layer{layer['index']}.png", w * 16, h * 16, b''.join(rows), kind=6)


def preview(job):
    """Draw one item; return its path if that fails."""
    source, sources, out = job
    if source.suffix == '.adpcm':
        from tools.extract_blb.handlers.audio import decode_adpcm, save_wav
        b = source.read_bytes()
        return None if save_wav(decode_adpcm(b, 0, len(b)), 22050, out) else source
    if source.is_file():
        rgb = decode_picture(source.read_bytes())
        return write_png(out, 320, 256, rgb, kind=2) if rgb else source
    kind = lambda p: int(next(x for x in p.stem.split('_') if len(x) == 3 and x.isdigit()))
    try:
        files = {kind(p): p.read_bytes() for d in sources for p in d.glob('*.bin')}
        return draw_layers(files, out.parent, out.name)
    except (KeyError, ValueError, IndexError, struct.error) as e:
        return f'{source} ({e!r})'


def previews(root, workers):
    out = root / 'previews'
    jobs = [(p, None, out / 'sounds' / f'{p.stem}.wav') for p in root.glob('sounds/*.adpcm')]
    jobs += [(p, None, out / 'pictures' / f'{p.stem}.png') for p in root.glob('pictures/*.bin')]
    jobs += [(p, None, out / 'credits' / f'{p.parent.name}_{p.stem}.png') for p in root.glob('credits/*/*.bin')]
    jobs += [(d, [d], out / 'screens' / d.name) for d in root.glob('screens/*') if d.is_dir()]
    jobs += [(d, [d.parent / d.name.replace('_map', '_tileset'), d], out / 'levels' / d.parent.name / d.name[:-4])
             for d in root.glob('levels/*/stage*_map')]
    for d in {j[2].parent for j in jobs}:
        d.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor(workers) as pool:
        return [f for f in pool.map(preview, jobs) if f]


def unpack(src, root):
    d = src.read_bytes()
    root.mkdir(parents=True, exist_ok=True)
    if any(root.iterdir()):
        raise SystemExit(f'{root} is not empty')
    region = 'europe' if re.match(rb'[A-Z]{4}\0', d[LAYOUTS['europe']['pictures'] + 7:]) else 'japan'
    at = LAYOUTS[region]
    n_seq, n_levels, n_movies, n_pictures, n_credits, n_screens = d[at['counts']:at['counts'] + 6]
    sprites, sounds = Library(root, 'sprite'), Library(root, 'sound')
    for k in ('levels', 'pictures', 'screens', 'credits'):
        (root / k).mkdir()
    project, disc = dict(region=region, levels=[], movies=[], pictures=[], screens=[], credits=[]), {}
    area = lambda a, n: d[a * SECTOR:(a + n) * SECTOR]

    for i in range(n_levels):
        e = d[i * 0x70:(i + 1) * 0x70]
        h = struct.unpack_from('<43H', e)
        name = f'{i:02}_{text(e[0x56:0x5B])}'
        folder = root / 'levels' / name
        info = dict(title=text(e[0x5B:]), asset_index=e[12], password_flag=e[13], stages=[])
        info['shared'] = unpack_block(area(h[0], h[1]), folder / 'shared', sprites, sounds, name)
        for s in range(h[7]):
            info['stages'].append({k: unpack_block(area(h[o + s], h[o + 7 + s]), folder / f'stage{s + 1}_{k}',
                                                   sprites, sounds, f'{name} stage {s + 1} {k}')
                                   for k, o in (('tileset', 15), ('map', 29))})
        dump(folder / 'level.json', info)
        project['levels'].append(name)
        disc[h[0]] = f'levels/{name}'

    for i in range(n_movies):
        e = d[0xB60 + i * at['movie']:][:at['movie']]
        m = dict(code=text(e[4:9]), sectors=struct.unpack_from('<H', e, 2)[0])
        if region == 'europe':
            m['title'] = text(e[9:12])
        project['movies'].append(dict(m, path=text(e[12 if region == 'europe' else 9:])))

    def save(kind, stem, a, n):
        """One file per area; two table rows may point at the same one."""
        if a not in disc:
            b, path = area(a, n), f'{kind}/{len(project[kind]):02}_{stem}'
            parts = read_toc(b) if kind != 'pictures' else None
            if parts and build_toc([(t, x) for t, x, _ in parts]).ljust(n * SECTOR, b'\0') == b:
                (root / path).mkdir()
                for j, (t, x, _) in enumerate(parts):
                    (root / path / f'{j:02}_{t}.bin').write_bytes(x)
            else:
                path += '.bin'
                (root / path).write_bytes(b.rstrip(b'\0'))
            disc[a] = path
        return disc[a]

    for i in range(n_pictures):
        e = d[at['pictures'] + 16 * i:][:16]
        project['pictures'].append(dict(id=e[4], kind=e[5], seconds=e[6], code=text(e[7:12]), title=text(e[12:16]),
                                        file=save('pictures', text(e[7:12]), *struct.unpack_from('<2H', e))))
    for i in range(n_screens):
        project['screens'].append(save('screens', 'screen', *struct.unpack_from('<2H', d, at['screens'] + 4 * i)))
    for i in range(n_credits):
        e = d[at['credits'] + 12 * i:][:12]
        project['credits'].append(dict(code=text(e[4:]), file=save('credits', text(e[4:]),
                                                                   *struct.unpack_from('<2H', e))))
    project['sequence'] = [[d[at['modes'] + i], d[at['index'] + i]] for i in range(n_seq)]
    # The Japanese files have one more index than the count says.
    project['uncounted_index'] = list(d[at['index'] + n_seq:at['index'] + SEQ_MAX].rstrip(b'\0'))
    project['disc_order'] = [disc[a] for a in sorted(disc)]
    dump(root / 'project.json', project)
    return sprites, sounds


def pack(root):
    project = json.loads((root / 'project.json').read_text())
    at, cache, out, placed = LAYOUTS[project['region']], {}, [], {}
    pos, head = HEADER // SECTOR, bytearray(HEADER)

    def put(b):
        nonlocal pos
        a, n = pos, sectors(len(b))
        out.append(b.ljust(n * SECTOR, b'\0'))
        pos += n
        return a, n

    for path in project['disc_order']:
        if not path.startswith('levels/'):
            f = root / path
            if f.is_dir():
                parts = sorted(f.glob('*.bin'))
                b = build_toc([(int(p.stem.split('_')[1]), p.read_bytes()) for p in parts])
            else:
                b = f.read_bytes()
            placed[path] = put(b)
            continue
        folder, i = root / path, project['levels'].index(path.split('/')[1])
        info = json.loads((folder / 'level.json').read_text())
        e = [0] * 43
        shared = build_block(info['shared'], folder / 'shared', root, cache)
        e[0], e[1] = put(shared)
        # Sounds go to the sound chip, so stage data is loaded over them.
        keep = read_toc(shared)[1][2]
        peak = len(shared)
        for s, stage in enumerate(info['stages']):
            for k, o in (('tileset', 15), ('map', 29)):
                b = build_block(stage[k], folder / f'stage{s + 1}_{k}', root, cache)
                e[o + s], e[o + 7 + s] = put(b)
                peak = max(peak, keep + align(len(b), 4))
            e[8 + s] = align(keep + len(b), 32) // 32
        peak += SECTOR
        e[2], e[3], e[4], e[5], e[7] = peak & 0xFFFF, peak >> 16, keep & 0xFFFF, keep >> 16, len(info['stages'])
        e[6] = info['asset_index'] | info['password_flag'] << 8
        code, title = path.split('_', 1)[1].encode('latin-1'), info['title'].encode('latin-1')
        if len(code) > 4 or len(title) > 20:
            raise SystemExit(f'{path}: code or title too long')
        struct.pack_into('<43H5s21s', head, i * 0x70, *e, code, title)

    for i, m in enumerate(project['movies']):
        short = [m['title'].encode('latin-1')] if 'title' in m else []
        struct.pack_into('<2H5s' + ('3s16s' if short else '15s'), head, 0xB60 + i * at['movie'], 0, m['sectors'],
                         m['code'].encode(), *short, m['path'].encode())
    for i, p in enumerate(project['pictures']):
        struct.pack_into('<2H3B5s4s', head, at['pictures'] + 16 * i, *placed[p['file']], p['id'], p['kind'],
                         p['seconds'], p['code'].encode(), p['title'].encode('latin-1'))
    for i, p in enumerate(project['screens']):
        struct.pack_into('<2H', head, at['screens'] + 4 * i, *placed[p])
    for i, c in enumerate(project['credits']):
        struct.pack_into('<2H8s', head, at['credits'] + 12 * i, *placed[c['file']], c['code'].encode())
    seq = project['sequence']
    if len(seq) > SEQ_MAX or pos > 0xFFFF:
        raise SystemExit('sequence or file too long for the header')
    struct.pack_into('6B', head, at['counts'], len(seq), *(len(project[k]) for k in
                                                            ('levels', 'movies', 'pictures', 'credits', 'screens')))
    for i, (mode, index) in enumerate(seq):
        head[at['modes'] + i], head[at['index'] + i] = mode, index
    extra = project['uncounted_index'][:SEQ_MAX - len(seq)]
    start = at['index'] + len(seq)
    head[start:start + len(extra)] = bytes(extra)
    return bytes(head) + b''.join(out)


def check(src):
    with tempfile.TemporaryDirectory() as t:
        sprites, sounds = unpack(src, Path(t))
        new, old = pack(Path(t)), src.read_bytes()
    n = f'{len(sprites.known)} sprites ({len(sprites.raw)} raw), {len(sounds.known)} sounds'
    if new == old:
        print(f'ok   {src}: {len(old)} bytes identical; {n}')
        return True
    bad = next((i for i, (a, b) in enumerate(zip(new, old)) if a != b), min(len(new), len(old)))
    print(f'FAIL {src}: first difference at {bad:#x}, sizes {len(new)} and {len(old)}; {n}')
    return False


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('unpack')
    p.add_argument('blb', type=Path)
    p.add_argument('dir', type=Path)
    p.add_argument('--previews', action='store_true', help='also write PNG and WAV copies to look at')
    p.add_argument('--workers', type=int, default=8, help='processes used for previews')
    p = sub.add_parser('pack')
    p.add_argument('dir', type=Path)
    p.add_argument('blb', type=Path)
    p = sub.add_parser('check')
    p.add_argument('blb', type=Path, nargs='+')
    a = ap.parse_args()
    if a.cmd == 'check':
        sys.exit(not all([check(b) for b in a.blb]))
    if a.cmd == 'unpack':
        sprites, sounds = unpack(a.blb, a.dir)
        for f in previews(a.dir, a.workers) if a.previews else ():
            print('no preview:', f)
        print(f'{len(sprites.known)} sprites, {len(sounds.known)} sounds. Kept raw: {", ".join(sprites.raw) or "none"}')
    else:
        if a.blb.exists():
            raise SystemExit(f'{a.blb} already exists')
        a.blb.write_bytes(pack(a.dir))


if __name__ == '__main__':
    main()
