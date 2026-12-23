#!/usr/bin/env python3
"""List game functions that a build of the port has only as blank data.

Usage: check_functions.py BINARY

The port gives every ROM symbol that nothing defines some zeroed memory, so a
function whose name got lost still links, and crashes when it is called.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')
GAME = range(0x800131F0, 0x80083000)
# The host compiler makes its own start-up code for global objects.
EXPECTED = {'ConstructStaticPads', 'DestroyStaticScreen', 'ConstructStaticScreen',
            'DestroyStaticResidentSeqs', 'ConstructStaticResidentSeqs',
            # Inline, taking a member pointer, and nothing outside the C++ uses the copy.
            'Entity_QueueState', 'Placed_SetRender', 'Placed_SetXform', 'Placed_SetYform', 'Player_SetInput'}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    with open(os.path.join(ROOT, 'symbol_addrs.txt')) as f:
        known = {m[1] for m in re.finditer(r'^(\w+)\s*=\s*(0x\w+)', f.read(), re.M) if int(m[2], 16) in GAME}
    table = subprocess.run(['nm', sys.argv[1]], capture_output=True, text=True, check=True).stdout
    blank = sorted(set(re.findall(r'^[0-9a-f]+ [VvBbDd] (\w+)$', table, re.M)) & known - EXPECTED)
    print('\n'.join(blank + [f'{len(blank)} blank functions']))
    sys.exit(bool(blank))


if __name__ == '__main__':
    main()
