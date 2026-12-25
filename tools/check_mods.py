#!/usr/bin/env python3
"""Check that the port and the mods stay apart.

    PORT_CC=... tools/check_mods.py [--out DIR] [--levels 2,3,...] [--only NAME,...]

Builds the port without mods, with all, and with each one alone (and what it
needs). The build without shows that the port does not refer to a mod. Then each
plays the same input, in which every mod is off, and has to end up with the same
game state in every step and the same picture as the port without mods. Last,
the build with all plays with everything on that changes the game: that has to make
a difference, and none in classic mode. First of
all it looks whether the changes to the game's code fit (mods/mods.py check).
--only leaves out the other mods by themselves: quicker while working on one.
"""
import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'mods'))
import mods  # noqa: E402

STEPS = 400
# Right all the time, with a jump now and then, and a shot.
INPUT = '60-390:2000,' + ','.join(f'{f}-{f + 14}:40' for f in range(80, 390, 55)) + ',120:20,230:20'

# All that changes how the game plays or looks; classic mode has to turn it off. Add a new one here.
CHANGES = {'PORT_FEEL': '1', 'PORT_CAMERA': '1', 'PORT_BETTER_ENEMIES': '1', 'PORT_WATER': '15',
           'PORT_CLEAN': '15', 'PORT_SMOOTH': '2'}
SWIMMING = '5'                                  # a level for the water in the canals


def configure(name, wanted, out, cc):
    done = subprocess.run(['cmake', '-S', f'{ROOT}/port', '-B', f'{out}/{name}', '-G', 'Ninja', f'-DCMAKE_C_COMPILER={cc}',
                           '-DCMAKE_BUILD_TYPE=Debug', f'-DMODS={wanted}'], capture_output=True, text=True)
    return done.returncode == 0 or done.stderr


def build(name, out, jobs):
    done = subprocess.run(['cmake', '--build', f'{out}/{name}', '-j', str(jobs)], capture_output=True, text=True)
    return done.returncode == 0 or '\n'.join(l for l in done.stdout.splitlines() if 'error' in l or 'undefined' in l)


def play(name, level, out, build=None, settings={}):
    to = f'{out}/runs/{name}-{level}'
    os.makedirs(to, exist_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith('PORT_')}
    env.update(SDL_VIDEODRIVER='offscreen', PORT_NO_AUDIO='1', PORT_FAST='1', PORT_LEVEL=str(level), PORT_AUTOINPUT=INPUT,
               PORT_MAX_FRAMES=str(STEPS), PORT_CAPTURE=f'{to}/picture.ppm', PORT_CAPTURE_FRAME=str(STEPS - 5),
               PORT_TRACE_REGION='0x8009DC40:0x1A0', PORT_TRACE_OUT=to, **settings)
    with open(f'{to}/log', 'w') as log:
        return subprocess.run(['timeout', '60', f'{out}/{build or name}/skullmonkeys'], cwd=ROOT, env=env,
                              stdin=subprocess.DEVNULL, stdout=log, stderr=log).returncode


def differences(name, level, out):
    a, b = f'{out}/runs/none-{level}', f'{out}/runs/{name}-{level}'
    steps = sorted(f for f in os.listdir(a) if f.endswith('.bin'))
    if len(steps) < STEPS - 1 or steps != sorted(f for f in os.listdir(b) if f.endswith('.bin')):
        return f'{len(steps)} steps, and not the same'
    for step in steps:
        with open(f'{a}/{step}', 'rb') as f, open(f'{b}/{step}', 'rb') as g:
            x, y = f.read(), g.read()
        for i in range(0, len(x), 4):
            v, w = (int.from_bytes(d[i:i + 4], 'little') for d in (x, y))
            # Functions of the program itself are elsewhere in every build.
            if v != w and not (0x50000000 <= v < 0x70000000 and 0x50000000 <= w < 0x70000000):
                return f'{step}: +0x{i:x} is {w:08x} instead of {v:08x}'
    with open(f'{a}/picture.ppm', 'rb') as f, open(f'{b}/picture.ppm', 'rb') as g:
        return '' if f.read() == g.read() else 'the picture differs'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=f'{ROOT}/port/build-mods')
    ap.add_argument('--levels', default='2,3,6,13')
    ap.add_argument('--only', help='only these, besides none and all')
    args = ap.parse_args()
    if bad := mods.check():
        sys.exit('\n'.join(f'[{build}] {say}' for build, say in bad))
    cc = os.environ.get('PORT_CC') or sys.exit('PORT_CC: the 32-bit compiler')
    levels, cores = args.levels.split(','), os.cpu_count() or 2
    out = os.path.abspath(args.out)
    sets = {'none': 'none', 'all': 'all', **{n: n for n, m in mods.load().items() if 'pc' in m['builds']}}
    if args.only:
        only = args.only.split(',')
        if unknown := set(only) - set(sets):
            sys.exit(f'no mod {", ".join(sorted(unknown))}')
        sets = {n: w for n, w in sets.items() if n in ('none', 'all', *only)}
    failed = 0
    for name, wanted in sets.items():           # one by one: it writes port/decomp/_auto*.c
        if (ok := configure(name, wanted, out, cc)) is not True:
            sys.exit(f'{name}: cannot configure\n{ok}')
    with ThreadPoolExecutor(2) as pool:
        for name, ok in zip(sets, pool.map(lambda n: build(n, out, max(1, cores // 2)), sets)):
            if ok is not True:
                failed = 1
                print(f'{name}: does not build\n{ok}')
    if failed:
        sys.exit(1)
    runs = [(n, l) for n in sets for l in levels]
    with ThreadPoolExecutor(min(6, cores)) as pool:
        codes = dict(zip(runs, pool.map(lambda r: play(*r, out), runs)))
        more = levels + [SWIMMING] * (SWIMMING not in levels)
        if SWIMMING not in levels:
            codes['none', SWIMMING] = play('none', SWIMMING, out)
        extra = [(n, l) for n in ('changed', 'classic') for l in more]
        codes.update(zip(extra, pool.map(lambda r: play(*r, out, 'all', {**CHANGES, 'PORT_CLASSIC': str(int(r[0] == 'classic'))}), extra)))
    for name in sets:
        bad = [f'level {l}: exit {codes[name, l]}' for l in levels if codes[name, l]]
        if not bad and name != 'none':
            bad = [f'level {l}: {d}' for l in levels if (d := differences(name, l, out))]
        failed |= bool(bad)
        print(f'{name}: ' + ('; '.join(bad) or 'ok'))
    for name in ('changed', 'classic'):
        bad = [f'level {l}: exit {codes[n, l]}' for l in more for n in ('none', name) if codes[n, l]]
        found = [] if bad else [f'level {l}: {d}' for l in more if (d := differences(name, l, out))]
        if name == 'classic':
            bad += found
        elif not bad and not found:
            bad = ['the mods change nothing, so classic mode is not checked']
        failed |= bool(bad)
        print(f'{name}: ' + ('; '.join(bad) or 'ok'))
    sys.exit(failed)


if __name__ == '__main__':
    main()
