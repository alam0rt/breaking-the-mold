#!/usr/bin/env python3
"""Compile src/cxx with every C++ compiler in tools/ and count what matches the ROM.

Usage: cxx_toolchains.py [JOBS]

One line for each setting: how many of the 30 files, and how many functions, come
out as in the ROM. A file the compiler rejects counts as nothing matched. The first
line is the setting the build uses. 30 settings take about two minutes with 10 jobs.
"""
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
units = sorted(os.path.basename(f)[:-3] for f in glob.glob(os.path.join(ROOT, 'src/cxx/*.cc')))
compilers = sorted(os.path.basename(os.path.dirname(f)) for f in glob.glob(os.path.join(ROOT, 'tools/gcc-*/cc1plus'))
                   if os.access(f, os.X_OK))
BUILD = ('gcc-2.7.2-psx', '-O3', '2.79')
settings = [BUILD] + [(c, '-O3', '2.79') for c in compilers if c != BUILD[0]]
settings += [(BUILD[0], level, '2.79') for level in ('-O2', '-O1')]
settings += [(BUILD[0], '-O3', v) for v in ('2.21', '2.34', '2.56', '2.67', '2.77', '2.81', '2.86')]


def check(job):
    (compiler, level, aspsx), unit = job
    env = dict(os.environ, CXX_COMPILER=compiler, CXX_LEVEL=level, CXX_ASPSX_VERSION=aspsx)
    try:
        out = subprocess.run([sys.executable, 'tools/cxx_check.py', unit], cwd=ROOT, env=env, timeout=60,
                             capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout
    except subprocess.TimeoutExpired:
        return 0, 0
    last = re.search(r'(\d+) functions, all match', out)
    if last:
        return 1, int(last[1])
    last = re.search(r'(\d+) functions, \d+ differences', out)
    differ = len(re.findall(r'instructions, want|not in symbol_addrs', out))
    return 0, max(0, int(last[1]) - differ) if last else 0


jobs = [(s, u) for s in settings for u in units]
with concurrent.futures.ThreadPoolExecutor(int(sys.argv[1]) if len(sys.argv) > 1 else 8) as pool:
    results = list(pool.map(check, jobs))
print(f'{"compiler":18} {"level":5} {"ASPSX":5}  files  functions')
for s in settings:
    mine = [r for (t, _), r in zip(jobs, results) if t == s]
    print(f'{s[0]:18} {s[1]:5} {s[2]:5}  {sum(r[0] for r in mine):5}  {sum(r[1] for r in mine):9}')
