#!/usr/bin/env python3
"""Rank matched C functions that look like C++ written out by hand.

Usage: cxx_candidates.py [--files] [-n COUNT] [FILE.c ...]

Runs the rules in tools/ast-grep/cxx and adds up the evidence per
function. A high score is a hint that C++ will match with less code, not proof:
check a conversion with tools/cxx_check.py.
"""
import argparse
import collections
import glob
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# Fences also appear in ordinary matched C, so they count for little.
WEIGHT = {'cxx-register-pin': 3, 'cxx-callback-relay': 5, 'cxx-slot-install': 3,
          'cxx-deleting-destructor': 5, 'cxx-vtable-store': 2, 'cxx-fence': 1}
FUNCTION = re.compile(r'^(?!typedef|extern|struct|#)[A-Za-z_][\w \t*]*?\**\b(\w+)\([^;{}]*\)\s*\{', re.M)


def functions(path):
    text = open(path).read()
    out = []
    for m in FUNCTION.finditer(text):
        end = text.find('\n}', m.start())
        out.append((text.count('\n', 0, m.start()) + 1, text.count('\n', 0, end) + 2, m[1]))
    return out


def main():
    p = argparse.ArgumentParser()
    p.add_argument('files', nargs='*')
    p.add_argument('--files', dest='by_file', action='store_true', help='total per file')
    p.add_argument('-n', type=int, default=40)
    o = p.parse_args()
    os.chdir(ROOT)
    files = o.files or sorted(glob.glob('src/*.c'))
    run = subprocess.run(['ast-grep', 'scan', '-c', 'tools/ast-grep/cxx/sgconfig.yml', '--json=stream', *files],
                         capture_output=True, text=True)
    if run.returncode and not run.stdout:
        raise SystemExit(run.stderr)
    where = {f: functions(f) for f in files}
    found = collections.defaultdict(lambda: collections.defaultdict(set))
    for line in run.stdout.splitlines():
        hit = json.loads(line)
        at = hit['range']['start']['line'] + 1
        for start, end, name in where.get(hit['file'], []):
            if start <= at <= end:
                found[hit['file'], start, name][hit['ruleId']].add(at)
    rows = sorted(((sum(WEIGHT[r] * len(n) for r, n in rules.items()), key, rules) for key, rules in found.items()),
                  key=lambda r: (-r[0], r[1]))
    if o.by_file:
        total = collections.Counter()
        count = collections.Counter()
        for score, (path, _, _), _ in rows:
            total[path] += score
            count[path] += 1
        for path, score in total.most_common():
            print(f'{score:5} {count[path]:4} functions  {path}')
    else:
        for score, (path, line, name), rules in rows[:o.n]:
            why = ', '.join(f'{len(n)} {r[4:]}' for r, n in sorted(rules.items()))
            print(f'{score:4}  {path}:{line} {name}  ({why})')
    print(f'{len(rows)} candidate functions')


if __name__ == '__main__':
    main()
