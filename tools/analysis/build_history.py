#!/usr/bin/env python3
"""Read PAL tool fingerprints and compare recovered C++ with retail code.

Run from the repo root in the development shell. Only temporary files are
written. The existing ELF supplies addresses, never reference instructions.
"""
import argparse
from collections import Counter
from hashlib import sha1
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROM = Path('bin/SLES_010.90')
ELF = Path('build/SLES_010.90.elf')
CROSS = 'mipsel-unknown-linux-gnu-'
SOURCE = 'src/cxx/playst.cc'
SAMPLES = ('PlayerCallback_RidingPlatformPhysics', 'PlayerCallback_WalkingOnPlatform',
           'PlayerCallback_IdleOnPlatform')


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


def run(*cmd):
    return subprocess.run(cmd, check=True, stdin=subprocess.DEVNULL,
                          capture_output=True, text=True)


def compare(rom, tmp, compiler, profile, targets, addresses):
    run(compiler, '-quiet', '-O3', '-G8', '-fno-builtin', '-mno-abicalls', '-mcpu=3000',
        tmp/'game.ii', '-o', tmp/'game.s')
    asm = run(sys.executable, 'tools/maspsx/maspsx.py', '--aspsx-version='+profile,
              '-G8', '--expand-div', tmp/'game.s').stdout
    (tmp/'expanded.s').write_text(asm)
    run(sys.executable, 'tools/cxx_functions.py', SOURCE, tmp/'expanded.s', tmp/'split')
    result = []
    for name, addr, size in targets:
        run(CROSS+'as', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-G8', '-O1',
            '-o', tmp/'one.o', tmp/'split'/(name+'.s'))
        undefined = run(CROSS+'nm', '-u', tmp/'one.o').stdout.splitlines()
        bindings = ''.join(f'{sym} = {addresses[sym]:#x};\n'
                           for line in undefined if (sym := line.split()[-1]) in addresses)
        (tmp/'one.ld').write_text(bindings + f'_gp = 0x800A5954; SECTIONS {{ .text {addr:#x} : '
                                  'SUBALIGN(4) { *(.text) } /DISCARD/ : { *(*) } }')
        run(CROSS+'ld', '-nostdlib', '-T', tmp/'one.ld', '-o', tmp/'one.elf', tmp/'one.o')
        run(CROSS+'objcopy', '-O', 'binary', '-j', '.text', tmp/'one.elf', tmp/'one.bin')
        actual = (tmp/'one.bin').read_bytes()
        off = addr - 0x80010000 + 0x800
        expected = rom[off:off+size]
        result.append('exact' if len(actual) == size and actual == expected else f'different ({len(actual)} B)')
    return result


def probe(rom):
    symbols = Path('symbol_addrs.txt').read_text()
    targets = []
    for name in SAMPLES:
        m = re.search(rf'^{name} = (0x\w+);.*size:(0x\w+)', symbols, re.M)
        targets.append((name, int(m[1], 16), int(m[2], 16)))
        print(name, m[1], int(m[2], 16), 'bytes')
    for tool in ('as', 'ld'):
        print(run(CROSS+tool, '--version').stdout.splitlines()[0])
    baseline = False
    addresses = runpy.run_path('tools/cxx_check.py')['syms']()
    for variant in ('2.7.2-psx', '2.7.2-cdk', '2.5.7-psx', '2.6.3-psx', '2.8.1-psx'):
        compiler = Path('tools')/('gcc-'+variant)/'cc1plus'
        if not shutil.which(compiler):
            print(compiler, 'missing or not executable')
            continue
        print(variant, run(compiler, '-version', '-o', '/dev/null').stderr.splitlines()[0])
        for profile in (('2.86', '2.56') if variant == '2.7.2-psx' else ('2.86',)):
            with TemporaryDirectory() as directory:
                tmp = Path(directory)
                run('cpp', '-x', 'c++', '-P', '-Iinclude', '-Ipsyq', '-D_LANGUAGE_C',
                    SOURCE, '-o', tmp/'game.ii')
                try:
                    result = compare(rom, tmp, compiler, profile, targets, addresses)
                except subprocess.CalledProcessError as error:
                    print(profile, 'incompatible pipeline:', error.cmd[0],
                          (error.stderr or error.stdout)[:300])
                    continue
                print('maspsx', profile, *result, sep=' | ')
                if (variant, profile) == ('2.7.2-psx', '2.86'):
                    baseline = all(r == 'exact' for r in result)
    return baseline


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--signatures', type=Path, default=Path('/tmp/psx_psyq_signatures'))
    parser.add_argument('--identify-only', action='store_true', help='do not compile or require an ELF')
    args = parser.parse_args()
    rom = ROM.read_bytes()
    identify(rom)
    if any(args.signatures.glob('*/*.json')):
        subprocess.run([sys.executable, 'tools/psyq-version-detect.py', args.signatures], check=True)
    else:
        print('SDK signature packs unavailable:', args.signatures)
    if not args.identify_only:
        if not ELF.exists():
            parser.error(f'{ELF} needed for relocations; use --identify-only without a build')
        if not probe(rom):
            sys.exit('Default C++ probe did not match all samples')


if __name__ == '__main__':
    main()
