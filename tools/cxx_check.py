#!/usr/bin/env python3
"""Compare one C++ file with the ROM, function by function, without a full build.

Usage: cxx_check.py UNIT [FILE.cc] [-v all | -v FUNC...]

Compiles src/cxx/UNIT.cc (or FILE.cc in its place), links it alone at the
addresses SLES_010.90.jsonnet gives its sections, and says what differs. A
function of the wrong length does not disturb the ones after it. -v shows the
instructions: T is the target (the ROM), M is mine.
"""
import difflib
import os
import re
import subprocess
import sys
import tempfile

import cxx_symbols

ROOT = cxx_symbols.ROOT
TOOLS = 'mipsel-unknown-linux-gnu-'
# Only cxx_toolchains.py changes these, to see what other tools make of the source.
COMPILER = os.environ.get('CXX_COMPILER', 'gcc-2.7.2-psx')
LEVEL = os.environ.get('CXX_LEVEL', '-O3')
ASPSX = os.environ.get('CXX_ASPSX_VERSION', '2.79')
SLOT = {'.text': r"c\('(\w+)', '%s'\)", '.rodata': r"subsegment\('(\w+)', '\.rodata', '%s'\)",
        '.data': r"dotdata\('(\w+)', '%s'\)", '.sdata': r"dotsdata\('(\w+)', '%s'\)"}


def run(*args, **kw):
    r = subprocess.run(args, cwd=ROOT, capture_output=True, text=True, stdin=subprocess.DEVNULL, **kw)
    if r.returncode:
        sys.exit(r.stderr)
    return r.stdout


def read(path):
    with open(os.path.join(ROOT, path)) as f:
        return f.read()


def addresses():
    """Every name the project gives an address."""
    known = {}
    for path in ('undefined_funcs_auto.txt', 'undefined_syms_auto.txt', 'undefined_syms.txt', 'symbol_addrs.txt'):
        for name, at in re.findall(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+)', read(path), re.M):
            known[name] = int(at, 16)
    return known


def compile_unit(unit, source, tmp):
    run('cpp', '-x', 'c++', '-P', '-Isrc/cxx', '-Iinclude', source, '-o', f'{tmp}/a.ii')
    run(f'tools/{COMPILER}/cc1plus', '-quiet', LEVEL, '-G8', '-fno-builtin', '-mno-abicalls', '-mcpu=3000',
        f'{tmp}/a.ii', '-o', f'{tmp}/a.s')
    for step, args in (('m.s', ('tools/maspsx/maspsx.py', f'--aspsx-version={ASPSX}', '-G8', '--expand-div', f'{tmp}/a.s')),
                       ('w.s', ('tools/cxx_rename.py', unit, f'{tmp}/m.s'))):
        with open(f'{tmp}/{step}', 'w') as f:
            f.write(run(sys.executable, *args))
    run(TOOLS + 'as', '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-G0', '-O1', '-Iinclude',
        '-o', f'{tmp}/w.o', f'{tmp}/w.s')


def symbols(path):
    return [(int(f[0], 16) & 0xFFFFFFFF, f[1], f[2]) for f in map(str.split, run(TOOLS + 'nm', '-n', path).splitlines())
            if len(f) == 3]


def disassemble(data, at, tmp):
    with open(f'{tmp}/x', 'wb') as f:
        f.write(data)
    out = run(TOOLS + 'objdump', '-Dz', '-b', 'binary', '-m', 'mips:3000', '-EL', '--no-show-raw-insn',
              f'--adjust-vma={at}', f'{tmp}/x')
    return [re.sub(r'\s+', ' ', m) for m in re.findall(r'^\s*[89]\w+:\s*(.*?)\s*$', out, re.M)]


def main():
    args = sys.argv[1:]
    show = args[args.index('-v') + 1:] if '-v' in args else []
    args = args[:args.index('-v')] if '-v' in args else args
    if not 1 <= len(args) <= 2:
        sys.exit(__doc__)
    unit = args[0]
    source = os.path.abspath(args[1]) if len(args) > 1 else f'src/cxx/{unit}.cc'
    layout, known = read('SLES_010.90.jsonnet'), addresses()
    with open(os.path.join(ROOT, 'bin/SLES_010.90'), 'rb') as f:
        image = f.read()

    def rom(at, n):
        return image[at - 0x80010000 + 0x800:][:n]
    place = {}
    for sec, pattern in SLOT.items():
        m = re.search(pattern % unit, layout)
        place[sec] = int(m[1], 16) + 0x8000F800 if m else None
    if not place['.text']:
        sys.exit(f'{unit} has no place in SLES_010.90.jsonnet')

    with tempfile.TemporaryDirectory() as tmp:
        compile_unit(unit, source, tmp)
        # Give each function its own address in the ROM's order, whatever its length.
        lost = []
        with open(f'{tmp}/l.ld', 'w') as f:
            f.write('_gp = 0x800A5954;\n')
            for name in re.findall(r'^\s+U (\S+)$', run(TOOLS + 'nm', f'{tmp}/w.o'), re.M):
                at = known.get(name) or (re.fullmatch(r'\w+_(8[0-9A-Fa-f]{7})', name) and int(name[-8:], 16))
                if not at:
                    lost.append(name)
                f.write(f'{name} = {at or 0:#x};\n')
            f.write('SECTIONS {\n')
            for i, sec in enumerate(SLOT):
                f.write(f'{sec} {place[sec] or 0x90000000 + i * 0x100000:#x} : SUBALIGN(4) {{ *({sec}) }}\n')
            f.write('.bss 0x91000000 : { *(.sbss) *(.bss) *(COMMON) *(.scommon) }\n/DISCARD/ : { *(*) } }\n')
        if lost:
            print('names with no address:', ', '.join(lost))
        subprocess.run([TOOLS + 'ld', '-nostdlib', '--noinhibit-exec', '-T', f'{tmp}/l.ld', '-o', f'{tmp}/w.elf', f'{tmp}/w.o'],
                       cwd=ROOT, capture_output=True, check=False)
        mine = {}
        for sec in SLOT:
            subprocess.run([TOOLS + 'objcopy', '-O', 'binary', '-j', sec, f'{tmp}/w.elf', f'{tmp}/s'],
                           cwd=ROOT, capture_output=True, check=False)
            with open(f'{tmp}/s', 'rb') as f:
                mine[sec] = f.read()
            os.remove(f'{tmp}/s')

        funcs = [(at, name) for at, kind, name in symbols(f'{tmp}/w.elf')
                 if kind in 'Tt' and re.match(r'[A-Za-z_]', name) and not name.startswith(('gcc2_', '__gnu_'))]
        ends = [at for at, _ in funcs[1:]] + [place['.text'] + len(mine['.text'])]
        targets = sorted(set(known.values()))
        bad = 0
        for (at, name), end in zip(funcs, ends):
            want_at = known.get(name)
            if want_at is None:
                print(f'  {name}: not in symbol_addrs.txt')
                bad += 1
                continue
            got = mine['.text'][at - place['.text']:end - place['.text']]
            size = min((t for t in targets if t > want_at), default=want_at + len(got)) - want_at
            want = rom(want_at, size)
            if want == got:
                continue
            a, b = disassemble(want, want_at, tmp), disassemble(got, want_at, tmp)
            ops = [x for x in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if x[0] != 'equal']
            moved = '' if want_at == at else ', and it is not at its place'
            print(f'  {name}: {len(b)} instructions, want {len(a)}; {sum(max(x[2] - x[1], x[4] - x[3]) for x in ops)} differ{moved}')
            bad += 1
            if name in show or 'all' in show:
                for _, i, j, k, l in ops:
                    print(f'    @{i}')
                    print(''.join(f'      T {x}\n' for x in a[i:j]) + ''.join(f'      M {x}\n' for x in b[k:l]), end='')
        for sec in ('.rodata', '.data', '.sdata'):
            if mine[sec] and not place[sec]:
                print(f'  {sec}: {len(mine[sec])} bytes, and no place for them in the layout')
                bad += 1
            elif mine[sec] and rom(place[sec], len(mine[sec])) != mine[sec]:
                n = next(i for i, (x, y) in enumerate(zip(rom(place[sec], len(mine[sec])), mine[sec])) if x != y)
                print(f'  {sec}: differs from {place[sec] + n:#x} on')
                bad += 1
    print(f"{unit}: {len(funcs)} functions, {'all match' if not bad else f'{bad} differences'}")
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
