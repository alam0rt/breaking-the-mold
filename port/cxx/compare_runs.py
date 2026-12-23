#!/usr/bin/env python3
"""Run two builds of the port on the same demo and compare PSX RAM every frame.

Usage: compare_runs.py OLD_BINARY NEW_BINARY [-f FRAMES] [-j JOBS] [-s OLD_SYMBOL_ADDRS.txt] [LEVEL ...]

A word may differ only if it is a pointer to the same symbol, at the same
offset, in both programs, or the rest of such a pointer after both programs wrote
the same bytes over part of it (freed memory in new use). Anything else is a real
difference, reported with its first frame and address. The builds should be windowless (configure with
-DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON), which also drops the frame delay.
-s names functions renamed since OLD was built: two names of one ROM address, there
and in symbol_addrs.txt, are the same symbol.
Set SKULLMONKEYS_BLB and PORT_PSX_EXE as for a normal run.
"""
import argparse
import array
import bisect
import os
import re
import struct
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor

BASE = 0x80000000
STALL = 10                                   # seconds


class Symbols:
    """Names in a binary; setarch -R makes a PIE load at a fixed address."""
    def __init__(self, path, same):
        table = {}
        for line in subprocess.run(['nm', path], capture_output=True, text=True, check=True).stdout.splitlines():
            m = re.fullmatch(r'([0-9a-f]+) \w (\S+)', line)
            if m:
                table.setdefault(int(m[1], 16), set()).update(same.get(m[2], {m[2]}))
        self.addresses = sorted(table)
        self.names = [table[a] for a in self.addresses]
        header = open(path, 'rb').read(18)
        self.base = 0x56555000 if struct.unpack('<H', header[16:18])[0] == 3 else 0

    def find(self, value):
        value -= self.base
        i = bisect.bisect_right(self.addresses, value) - 1
        if i < 0 or value > self.addresses[-1] + 0x10000:
            return set(), 0
        return self.names[i], value - self.addresses[i]


def start(binary, level, frames, fifo, log):
    env = dict(os.environ, PORT_NO_AUDIO='1', PORT_STUBS_NONFATAL='1', PORT_LEVEL=str(level), PORT_DEMO='1',
               PORT_MAX_FRAMES=str(frames), PORT_TRACE_REGION='full', PORT_TRACE_RAW='1', PORT_TRACE_FIFO=fifo)
    for display in ('DISPLAY', 'WAYLAND_DISPLAY'):
        env.pop(display, None)
    os.mkfifo(fifo)
    return subprocess.Popen(['setarch', '-R', os.path.abspath(binary)], env=env, stdin=subprocess.DEVNULL,
                            stdout=log, stderr=subprocess.STDOUT)


def release(run, fifo):
    """Let the reader go if the program dies before it opens the pipe."""
    run.wait()
    for _ in range(50):
        try:
            os.close(os.open(fifo, os.O_WRONLY | os.O_NONBLOCK))
        except OSError:
            pass
        time.sleep(0.1)


def frame(stream):
    header = stream.read(12)
    if len(header) < 12:
        return None
    data = stream.read(struct.unpack('<I', header[8:])[0])
    return data


def leftover(new, old):
    """Is each byte either the same in both programs or as it was in the pointers old?"""
    return all(x == y or (x, y) == was for x, y, was in
               zip(*(v.to_bytes(4, 'little') for v in new), zip(*(v.to_bytes(4, 'little') for v in old))))


def compare(level, frames, binaries, symbols, limit):
    pointers = {}                            # address: the last pointers there that agreed
    lines, known, counts, first, reported = [], {}, [0, 0], None, 0
    with tempfile.TemporaryDirectory() as tmp:
        logs = [open(os.path.join(tmp, f'log{i}'), 'w+', errors='replace') for i in (0, 1)]
        runs = [start(binaries[i], level, frames, os.path.join(tmp, f'fifo{i}'), logs[i]) for i in (0, 1)]
        for i in (0, 1):
            threading.Thread(target=release, args=(runs[i], os.path.join(tmp, f'fifo{i}')), daemon=True).start()
        streams = [open(os.path.join(tmp, f'fifo{i}'), 'rb') for i in (0, 1)]
        while True:
            # A run that stops producing frames is killed and shows as exit -9.
            watchdog = threading.Timer(STALL, lambda: [r.kill() for r in runs])
            watchdog.start()
            a, b = frame(streams[0]), frame(streams[1])
            watchdog.cancel()
            counts = [counts[0] + (a is not None), counts[1] + (b is not None)]
            if a is None and b is None:
                break
            if a is None or b is None or a == b:
                continue
            for at in range(0, len(a), 4096):
                if a[at:at + 4096] == b[at:at + 4096]:
                    continue
                for i, (x, y) in enumerate(zip(array.array('I', a[at:at + 4096]), array.array('I', b[at:at + 4096]))):
                    if x == y:
                        continue
                    if (x, y) not in known:
                        (nx, ox), (ny, oy) = symbols[0].find(x), symbols[1].find(y)
                        known[x, y] = bool(nx & ny) and ox == oy
                    if known[x, y]:
                        pointers[at + i * 4] = x, y
                        continue
                    if at + i * 4 in pointers and leftover((x, y), pointers[at + i * 4]):
                        continue
                    first = first or counts[0]
                    if reported < limit:
                        reported += 1
                        where = [f'{sorted(n)[0]}+{o:x}' if n else '' for n, o in (symbols[0].find(x), symbols[1].find(y))]
                        lines.append(f'    frame {counts[0]} {BASE + at + i * 4:08x}: {x:08x} {where[0]} -> {y:08x} {where[1]}')
        codes = [r.wait() for r in runs]
        stubs = []
        for log in logs:
            log.seek(0)
            stubs.append(set(re.findall(r'unimplemented: (\w+)', log.read())))
    good = first is None and counts[0] == counts[1] and codes[0] == codes[1]
    head = f'L{level}: frames {counts[0]}/{counts[1]}, exit {codes[0]}/{codes[1]}, ' + ('SAME' if good else f'first difference at frame {first}')
    if stubs[0] - stubs[1]:
        head += f'\n    no longer stubbed: {" ".join(sorted(stubs[0] - stubs[1]))}'
    if stubs[1]:
        head += f'\n    stubs reached: {" ".join(sorted(stubs[1]))}'
    return good, '\n'.join([head] + lines)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('old')
    p.add_argument('new')
    p.add_argument('levels', nargs='*', type=int)
    p.add_argument('-f', '--frames', type=int, default=400)
    p.add_argument('-j', '--jobs', type=int, default=4)
    p.add_argument('-n', '--limit', type=int, default=4, help='differences to print per level')
    p.add_argument('-s', '--symbols', action='append', default=[], help='an older symbol_addrs.txt')
    o = p.parse_args()
    places, same = {}, {}
    for path in o.symbols and o.symbols + [os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../symbol_addrs.txt')]:
        for name, address in re.findall(r'^(\w+)\s*=\s*(0x[0-9A-Fa-f]+)', open(path).read(), re.M):
            places.setdefault(int(address, 16), set()).add(name)
    for names in places.values():
        for name in names:
            same[name] = names
    symbols = [Symbols(o.old, same), Symbols(o.new, same)]
    good = 0
    levels = o.levels or range(1, 21)
    with ThreadPoolExecutor(o.jobs) as pool:
        for ok, text in pool.map(lambda l: compare(l, o.frames, (o.old, o.new), symbols, o.limit), levels):
            good += ok
            print(text, flush=True)
    print(f'{good} of {len(levels)} levels identical')
    sys.exit(good != len(levels))


if __name__ == '__main__':
    main()
