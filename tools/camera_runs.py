#!/usr/bin/env python3
"""Measure how the camera moves, with the original one and with mods/camera.

    tools/camera_runs.py [--bin PATH] [--level N] [--feel] [--view W] [--table RUN]

Plays the same input with both, without a window, and reads the place of the camera and
of Klaymen in every step, until he dies. --table prints them all for one run.
"""
import argparse
import os
import random
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RIGHT, LEFT, JUMP, RUN = 0x2000, 0x8000, 0x40, 0x80
START = 110                 # before that he is still arriving


def runs():
    turning = ','.join(f'{f}-{f + 1}:{w:x}' for f, w in zip(range(140, 440, 12), [LEFT, RIGHT] * 20))
    r, wild, f = random.Random(3), [], 120
    while f < 680:
        n = r.randint(10, 50)
        wild.append(f'{f}-{f + n}:{r.choice([RIGHT, RIGHT, RIGHT | RUN, LEFT, 0]) | r.choice([0, JUMP]):x}')
        f += n + 1
    return {'jumps on the spot': (400, ','.join(f'{f}-{f + 12}:40' for f in range(130, 380, 60))),
            'turning on the spot': (450, turning),
            'to and fro': (520, '130-190:2080,191-260:8080,261-330:2080,331-400:8080'),
            'running and jumping': (560, '130-520:2080,' + ','.join(f'{f}-{f + 14}:40' for f in range(160, 500, 70))),
            'at random': (700, ','.join(wild))}


def play(binary, level, feel, view, camera, steps, keys):
    with tempfile.TemporaryDirectory() as out:
        env = {k: v for k, v in os.environ.items() if not k.startswith('PORT_')}
        env.update(SDL_VIDEODRIVER='offscreen', PORT_NO_AUDIO='1', PORT_LEVEL=str(level), PORT_AUTOINPUT=keys, PORT_MAX_FRAMES=str(steps),
                   PORT_TRACE_REGION='0x8009DC40:0x1A0', PORT_TRACE_OUT=out, PORT_CAMERA=str(camera), PORT_FEEL=str(int(feel)))
        if view > 320:
            env['PORT_VIEW'] = str(view)
        code = subprocess.run(['timeout', '50', binary], cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL).returncode
        if code:
            sys.exit(f'the game ended with {code}')
        rows = []
        for name in sorted(f for f in os.listdir(out) if f.endswith('.bin'))[START:]:
            with open(os.path.join(out, name), 'rb') as f:
                d = f.read()
            rows.append(struct.unpack_from('<hh', d, 0x44) + struct.unpack_from('<hh', d, 0x54))
        return rows                     # camera x, y, Klaymen x, y


def alive(rows):
    """Up to where he dies or is put somewhere else: from there the two runs are not the same scene."""
    for i, (a, b) in enumerate(zip(rows, rows[1:]), 1):
        if abs(b[2] - a[2]) > 30 or abs(b[3] - a[3]) > 30:
            return rows[:i]
    return rows


def measure(rows):
    def axis(i):
        v = [b[i] - a[i] for a, b in zip(rows, rows[1:])]
        jerks = [abs(b - a) for a, b in zip(v, v[1:])]
        signs = [x > 0 for x in v if x]
        return (sum(map(abs, v)), max(map(abs, v)), max(jerks), sum(j > 1 for j in jerks), sum(a != b for a, b in zip(signs, signs[1:])))
    sx, sy = [r[2] - r[0] for r in rows], [r[3] - r[1] for r in rows]
    return axis(0), axis(1), (min(sx), max(sx)), (min(sy), max(sy))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--bin', default=f'{ROOT}/port/build-linux-debug/skullmonkeys')
    ap.add_argument('--level', type=int, default=2)
    ap.add_argument('--feel', action='store_true')
    ap.add_argument('--view', type=int, default=320, help='how many pixels wide the picture is')
    ap.add_argument('--table')
    a = ap.parse_args()
    a.bin = os.path.abspath(a.bin)
    todo = [(name, cam, *what) for name, what in runs().items() for cam in (0, 1) if a.table in (None, name)]
    with ThreadPoolExecutor(6) as pool:
        got = list(pool.map(lambda t: play(a.bin, a.level, a.feel, a.view, t[1], *t[2:]), todo))
    if a.table:
        for i, (old, new) in enumerate(zip(*got)):
            print(i + START, *old, '|', *new)
        return
    print('                                    sideways                          up and down                       Klaymen in the picture')
    print('                         steps  pixels fastest jolt jolts turns   pixels fastest jolt jolts turns   x            y')
    for (name, cam, *_), rows in zip(todo, map(alive, got)):
        x, y, inx, iny = measure(rows)
        print(f'{name:20} {"new" if cam else "old"} {len(rows):4} ' + '   '.join('%6d %7d %4d %5d %5d' % v for v in (x, y)) + '   %4d..%-4d   %4d..%-4d' % (inx + iny))


if __name__ == '__main__':
    main()
