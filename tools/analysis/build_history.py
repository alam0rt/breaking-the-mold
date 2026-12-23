#!/usr/bin/env python3
"""Print what the PAL ROM and the SDK files say about the original tools.

Run from the repo root in the development shell. It writes nothing.
"""
import argparse
from collections import Counter
from hashlib import sha1
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROM = Path('bin/SLES_010.90')


def identify(rom):
    for m in re.finditer(rb'\$Id: [ -~]+?\$|Library Programs [ -~]+', rom):
        print(f'PAL file {m.start():#x}: {m[0].decode()}')
    releases = Counter()
    for h in Path('disks/psyq').rglob('*'):
        if h.suffix.lower() == '.h' and not h.is_symlink():
            m = re.search(rb'\$PSLibId: ([^$]+)\$', h.read_bytes())
            releases[m[1].decode() if m else 'unmarked'] += 1
    print('Header markers:', dict(releases))
    sn = Path('tools/gcc-2.7.2-sn32/wineprefix/drive_c/CC1PSX.EXE')
    if sn.exists():
        data = sn.read_bytes()
        print(sn.name, re.findall(rb'[\d.]+\.SN32[\d.]+', data), 'SHA1', sha1(data).hexdigest())
    for tool in ('wine', 'dosbox', 'ccpsx', 'aspsx', 'psylink'):
        print(tool, shutil.which(tool) or 'not on PATH')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--signatures', type=Path, default=Path('/tmp/psx_psyq_signatures'))
    args = parser.parse_args()
    rom = ROM.read_bytes()
    identify(rom)
    if any(args.signatures.glob('*/*.json')):
        subprocess.run([sys.executable, 'tools/psyq-version-detect.py', args.signatures], check=True)
    else:
        print('SDK signature packs unavailable:', args.signatures)


if __name__ == '__main__':
    main()
