#!/usr/bin/env python3
"""Check that a recorded run plays the same again (mods/replays).

    tools/check_replays.py PORT [--levels 2,3,...] [--steps N] [--jobs N] [--out DIR]

PORT is the built program, with all mods. Presses buttons by chance (the same ones every time)
in each level, with the mods off, on, in a wide view, and with pauses; then plays the recording, and
expects the same check sums in every step. Last, a recording with one press taken out, which has to be noticed,
and one with a ghost beside it, which has to change nothing;
and --check, which plays with each mod that is only for the looks.
"""
import argparse
import os
import random
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WAYS = ['2000', '2000', '2000', '8000', '4000']         # mostly to the right
BUTTONS = ['40', '40', '40', '20', '80']
MODS = {'PORT_FEEL': '1', 'PORT_CAMERA': '1', 'PORT_BETTER_ENEMIES': '1', 'PORT_WATER': '15', 'PORT_CLEAN': '15'}
KINDS = {'plain': {}, 'mods': MODS, 'wide': {'PORT_VIEW': '568'}, 'far': {'PORT_VIEW': '900', **MODS}, 'pauses': {}}


def buttons(seed, steps, pauses):
    r, t, out = random.Random(seed), 60, []
    while t < steps:
        d = r.randint(8, 90)
        out.append(f'{t}-{t + d}:{r.choice(WAYS)}')
        for _ in range(d // 25 + 1):
            a = t + r.randint(0, d)
            out.append(f'{a}-{a + r.randint(2, 20)}:{r.choice(BUTTONS)}')
        t += d
        if pauses and r.random() < 0.3:
            out += [f'{t}-{t + 3}:800', f'{t + 45}-{t + 48}:800']
            t += 60
    return ','.join(out)


def run(port, log, steps, **settings):
    env = {k: v for k, v in os.environ.items() if not k.startswith('PORT_')}
    env.update(SDL_VIDEODRIVER='offscreen', PORT_NO_AUDIO='1', PORT_FAST='1', PORT_MAX_FRAMES=str(steps), **settings)
    with open(log, 'w') as f:
        code = subprocess.run(['timeout', '60', port], cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=f, stderr=f).returncode
    with open(log, errors='replace') as f:
        return code, [l.strip() for l in f if 'replay:' in l]


def play(port, file, log, view):
    """The recording's own length and a little more: what follows it is not the matter here."""
    with open(file) as f:
        steps = int(re.search(r'^steps (\d+)', f.read(), re.M)[1])
    return steps, run(port, log, steps + 40, PORT_LEVEL='2', PORT_REPLAY=file, **view)


def check(port, out, kind, level, steps):
    name, extra = f'{out}/{kind}-{level}', KINDS[kind]
    code, _ = run(port, name + '.first', steps, PORT_LEVEL=str(level), PORT_RECORD=name + '.replay',
                  PORT_AUTOINPUT=buttons(level, steps, kind == 'pauses'), **extra)
    if code or not os.path.exists(name + '.replay'):
        return f'{kind}, level {level}: recording failed, exit {code}'
    length, (code, said) = play(port, name + '.replay', name + '.second', extra)
    if code or not said or 'the same in all' not in said[-1]:
        return f'{kind}, level {level}: ' + (f'exit {code}; ' if code else '') + ('; '.join(said) or 'nothing was played')
    return length


def spoilt(port, out, level):
    """One press less has to be noticed."""
    with open(f'{out}/plain-{level}.replay') as f:
        lines = f.read().split('\n')
    at = [i for i, l in enumerate(lines) if l.startswith('k ') and int(l.split()[2], 16) & 0x2000 and int(l.split()[1]) > 5]
    for i in at[2:3]:
        lines[i] = f'k {lines[i].split()[1]} 0 0'
    with open(f'{out}/spoilt.replay', 'w') as f:
        f.write('\n'.join(lines))
    _, (code, said) = play(port, f'{out}/spoilt.replay', f'{out}/spoilt.log', {})
    return at and any('another game' in s for s in said)


def haunted(port, out, level, steps):
    """The same input with a ghost beside him: the same buttons, sums and places."""
    runs = []
    for name, extra in (('alone', {}), ('haunted', {'PORT_GHOST': f'{out}/ghost.replay'})):
        run(port, f'{out}/{name}.log', steps, PORT_LEVEL=str(level), PORT_RECORD=f'{out}/{name}.replay',
            PORT_AUTOINPUT=buttons(level, steps, False), **extra)
        with open(f'{out}/{name}.replay') as f:
            runs.append([l for l in f if not l.startswith('set ')])     # the option itself
    return runs[0] == runs[1]


def commands(port, out):
    """--check with the settings of a new installation, --verify with a true run and a spoilt one."""
    env = {k: v for k, v in os.environ.items() if not k.startswith('PORT_')}
    env.update(SDL_VIDEODRIVER='offscreen', PORT_CONFIG=f'{out}/new.ini')
    with open(f'{out}/new.ini', 'w') as f:
        f.write('wide = 0\nphantoms = 1\n')         # the first changes the game, and is known to
    bad = []
    for want, *args in ((0, '--check'), (0, '--verify', f'{out}/ghost.replay'), (1, '--verify', f'{out}/spoilt.replay')):
        done = subprocess.run(['timeout', '100', port, *args], cwd=ROOT, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True)
        if done.returncode != want:
            bad.append(f'{" ".join(args)}: exit {done.returncode} and not {want}\n{done.stdout}')
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('port')
    ap.add_argument('--levels', default='2,3,4,5,6,7,8,9,11,13,16,17,18')
    ap.add_argument('--kinds', default=','.join(KINDS))
    ap.add_argument('--steps', type=int, default=2000)
    ap.add_argument('--jobs', type=int, default=min(6, os.cpu_count() or 1))
    ap.add_argument('--out')
    args = ap.parse_args()
    port, levels = os.path.abspath(args.port), [int(l) for l in args.levels.split(',')]
    with tempfile.TemporaryDirectory() as temp:
        out = os.path.abspath(args.out or temp)
        os.makedirs(out, exist_ok=True)
        jobs = [(k, l) for k in args.kinds.split(',') for l in levels]
        with ThreadPoolExecutor(args.jobs) as pool:
            done = list(pool.map(lambda j: check(port, out, *j, args.steps), jobs))
        bad = [d for d in done if isinstance(d, str)]
        print('\n'.join(bad + [f'{len(done) - len(bad)} of {len(done)} the same, {sum(d for d in done if isinstance(d, int))} steps']))
        if 'plain' in args.kinds and not spoilt(port, out, levels[0]):
            bad.append('')
            print('a recording with a press less was not noticed')
        if 'plain' in args.kinds:
            run(port, f'{out}/ghost.log', args.steps, PORT_LEVEL=str(levels[0]), PORT_RECORD=f'{out}/ghost.replay',
                PORT_AUTOINPUT=buttons(99, args.steps, False))
            if not haunted(port, out, levels[0], args.steps):
                bad.append('')
                print('a ghost changes the game')
            for said in commands(port, out):
                bad.append(said)
                print(said)
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
