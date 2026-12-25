#!/usr/bin/env python3
"""Make mods/replays/pc/check_runs.c: the runs that Options, Check Mods compares with.

    tools/make_check_runs.py PORT [--levels ...] [--steps N]

They are played by chance with every mod off, as in tools/check_replays.py, and are only buttons and
check sums. Make them again when the game's own code is found to differ from the console's.
"""
import argparse
import os
import tempfile
from concurrent.futures import ThreadPoolExecutor

from check_replays import ROOT, buttons, run


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('port')
    ap.add_argument('--levels', default='2,3,4,5,6,7,8,9,11,13,16,17,18')
    ap.add_argument('--steps', type=int, default=1200)
    args = ap.parse_args()
    port, levels = os.path.abspath(args.port), args.levels.split(',')
    with tempfile.TemporaryDirectory() as out:
        def one(level):
            file = f'{out}/{level}.replay'
            code, _ = run(port, f'{out}/{level}.log', args.steps, PORT_LEVEL=level, PORT_RECORD=file,
                          PORT_AUTOINPUT=buttons(int(level), args.steps, False))
            if code:
                raise SystemExit(f'level {level}: exit {code}')
            with open(file) as f:
                lines = f.read().split('\n')
            # Not how he looked, and no settings: all are off.
            return [l for l in lines if l and l[:2] not in ('g ', 'p ') and not l.startswith('set ')] + ['set 0 -']
        with ThreadPoolExecutor(4) as pool:
            runs = list(pool.map(one, levels))
    with open(f'{ROOT}/mods/replays/pc/check_runs.c', 'w') as f:
        f.write('/* Made by tools/make_check_runs.py: buttons and check sums of runs without mods. See check.c. */\n'
                '#include "replay.h"\n\nconst char *const g_checkRuns[] = {\n')
        for r in runs:
            for i in range(0, len(r), 6):
                f.write('    "' + ''.join(l + '\\n' for l in r[i:i + 6]) + '"\n')
            f.write('    ,\n')
        f.write('    0\n};\n')
    print(f'{len(runs)} runs')


if __name__ == '__main__':
    main()
