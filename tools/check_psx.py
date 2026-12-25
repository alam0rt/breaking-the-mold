#!/usr/bin/env python3
"""Does Klassic do the same as the PSX game, step by step? The demo of the Science Center (SCIE).

    tools/check_psx.py PORT PSX.sqlite [--offset 6771] [--steps 1587]

PORT is the built program. PSX.sqlite is a recording of the game in PCSX-Redux (make trace, see the
mem-trace skill): the demo's step n is its frame n + offset. The port plays the same demo and the
GameState of every step is compared, byte for byte, but for EXCEPT. GameState has the camera, the
player's place, the level and the lists' first items; the other objects are not compared yet.

Then the check is checked: one step late, and one bit changed in one step, have to be found.
Exit code 1 if anything differs, or if a fault is not found.
"""
import argparse
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import pcsx_stream
import pcsx_trace

GS, SIZE = 0x8009DC40, 0x1A0
# (offset, bytes, steps or None for all, why)
EXCEPT = [
    (0x18, 4, None, 'address of the table of functions: another program'),
    (0x130, 1, (1,), 'colour of the background is set anew when the level comes after the menu; the port starts in the level'),
]
FIELDS = pcsx_trace.parse_struct_fields(pcsx_trace.GAME_STATE_HEADER)


def play(port, folder, steps):
    fifo, db = os.path.join(folder, 'port.fifo'), os.path.join(folder, 'port.sqlite')
    os.mkfifo(fifo)
    region = f'{GS:#x}:{SIZE:#x}'
    reader = subprocess.Popen([sys.executable, os.path.join(ROOT, 'tools/pcsx_stream.py'), 'consume', '--fifo', fifo, '--db', db,
                               '--region', region, '--gs', hex(GS)], stdout=subprocess.DEVNULL)
    env = {k: v for k, v in os.environ.items() if not k.startswith('PORT_')}
    env.update(SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', PORT_NO_AUDIO='1', PORT_FAST='1', PORT_CLASSIC='1', PORT_SAVES='0',
               PORT_RECORDS='0', PORT_FILMS='0', PORT_LEVEL='2', PORT_DEMO='1', PORT_MAX_FRAMES=str(steps + 5),
               PORT_TRACE_REGION=region, PORT_TRACE_FIFO=fifo)
    with open(os.path.join(folder, 'port.log'), 'w') as log:
        code = subprocess.run(['timeout', '90', port], cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=log).returncode
    if code:
        reader.kill()
        with open(os.path.join(folder, 'port.log'), errors='replace') as log:
            raise SystemExit(f'the port ended with {code}\n' + log.read()[-1500:])
    reader.wait(timeout=60)
    return pcsx_stream.Store(db)


def states(db, first, steps):
    have, at = set(db.frame_numbers()), db.gs_addr - db.base
    if gone := [n for n in range(first, first + steps) if n not in have]:
        raise SystemExit(f'{len(gone)} steps are missing in the recording, the first is {gone[0]}')
    out = []
    for step in range(1, steps + 1):
        b = bytearray(db.reconstruct(first + step - 1)[at:at + SIZE])
        for offset, n, only, _ in EXCEPT:
            if only is None or step in only:
                b[offset:offset + n] = bytes(n)
        out.append(bytes(b))
    return out


def differ(a, b):
    """[(step, field, port's byte, PSX's byte)], the first byte of each step that differs."""
    out = []
    for step, (x, y) in enumerate(zip(a, b), 1):
        if x != y:
            i = next(i for i in range(SIZE) if x[i] != y[i])
            out.append((step, pcsx_trace._annotate(GS + i, GS, FIELDS), x[i], y[i]))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('port')
    p.add_argument('psx')
    p.add_argument('--offset', type=int, default=6771)
    p.add_argument('--steps', type=int, default=1587, help='after these the PSX game leaves the level')
    args = p.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        port = states(play(os.path.abspath(args.port), folder, args.steps), 1, args.steps)
    psx = states(pcsx_stream.Store(args.psx), args.offset + 1, args.steps)
    bad = differ(port, psx)
    print(f'SCIE: the same in {args.steps - len(bad)} of {args.steps} steps')
    for step, field, x, y in bad[:5]:
        print(f'  step {step}: {field} is {x:02X} in the port, {y:02X} on the PSX')
    fault, middle = list(port), args.steps // 2
    changed = bytearray(fault[middle - 1])
    changed[0x44] ^= 1                                  # the camera, one pixel aside, for one step
    fault[middle - 1] = bytes(changed)
    late = len(differ(port[1:], psx[:-1]))
    found = {d[0] for d in differ(fault, psx)} - {d[0] for d in bad} == {middle} or any(d[0] == middle for d in bad)
    print(f'faults on purpose: one bit {"found" if found else "NOT FOUND"}; one step late, {late} of {args.steps - 1} steps differ')
    raise SystemExit(bool(bad) or not found or late < (args.steps - 1) * .9)


if __name__ == '__main__':
    main()
