#!/usr/bin/env python3
"""Check the files that are linked as whole C++ objects, section by section.

Usage: cxx_units.py UNIT...              compare each unit with the ROM
       cxx_units.py --progress UNIT...   count functions by how they are built

A matching SHA1 does not say where the bytes came from: a vtable may be
compiler output or a copy extracted from the ROM. This reads the link map and
fails unless each unit's .text, .rodata, .data and .sdata come from its own
object (sections that the object has none of are skipped), that object was built from the .cc file, and the linked bytes are the
ROM's. Names defined twice would already have stopped the link.

Progress counts each function once. "spliced" is C++ compiled per function and
included into a C file; its vtables and constants still come from elsewhere.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASE, HEADER = 0x80010000, 0x800
SECTIONS = ('.text', '.rodata', '.data', '.sdata')
LINK = re.compile(r'^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o)\s*$', re.M)
ASM = re.compile(r'^\s*INCLUDE_ASM\s*\(\s*"([^"]*)"\s*,\s*(\w+)\s*\)', re.M)


def read(path, mode='r'):
    with open(os.path.join(ROOT, path), mode) as f:
        return f.read()


def link_map():
    # ld breaks the line after a long section name; join those first.
    text = re.sub(r'^( \.\S+)\n\s+', r'\1 ', read('build/SLES_010.90.map'), flags=re.M)
    placed = {}
    for sec, addr, size, obj in LINK.findall(text):
        if int(size, 16):
            placed.setdefault((obj, sec), []).append((int(addr, 16), int(size, 16)))
    return placed


def section_sizes(obj):
    out = subprocess.run(['mipsel-unknown-linux-gnu-objdump', '-h', obj], cwd=ROOT,
                         capture_output=True, text=True, check=True).stdout
    return {m[1]: int(m[2], 16) for m in re.finditer(r'^\s*\d+ (\.\w+)\s+([0-9a-f]{8})', out, re.M)}


def check(units):
    rom, built, placed = read('bin/SLES_010.90', 'rb'), read('build/SLES_010.90.bin', 'rb'), link_map()
    bad = 0
    for unit in units:
        obj, errors, sizes = f'build/src/{unit}.o', [], []
        source = read(f'build/cxx/{unit}.s')
        if '__gnu_compiled_cplusplus' not in source:
            errors.append('not cc1plus output')
        for sec in SECTIONS:
            spans = placed.get((obj, sec), [])
            if not spans and not section_sizes(obj).get(sec):
                continue                    # the source has nothing for this section
            if len(spans) != 1:
                errors.append(f'{sec}: linked {len(spans)} times, expected once')
                continue
            addr, size = spans[0]
            sizes.append(f'{sec} {addr:08X}+{size:X}')
            at = addr - BASE + HEADER
            want, got = rom[at:at + size], built[at:at + size]
            if len(want) != size or len(got) != size:
                errors.append(f'{sec}: outside the image')
            elif want != got:
                first = next(i for i in range(size) if want[i] != got[i])
                count = sum(a != b for a, b in zip(want, got))
                errors.append(f'{sec}: {count} bytes differ, first at {addr + first:08X}')
        # Other objects must not supply part of the unit under its own name.
        for (other, sec), _ in placed.items():
            if re.fullmatch(rf'build/asm/(data/)?{unit}(\.\w+)?\.o', other) and sec in SECTIONS \
                    and not (unit == 'soar' and sec == '.rodata'):  # menu/level tables, named after soar
                errors.append(f'{sec}: also linked from {other}')
        print(f"{'FAIL' if errors else 'ok  '} {unit}: {', '.join(sizes)}")
        for e in errors:
            print('     ', e)
        bad += bool(errors)
    return bad


def functions(obj):
    out = subprocess.run(['mipsel-unknown-linux-gnu-nm', os.path.join(ROOT, obj)],
                         capture_output=True, text=True, check=True).stdout
    return {l.split()[2] for l in out.splitlines()
            if len(l.split()) == 3 and l.split()[1] in 'Tt' and re.match(r'[A-Za-z_]', l.split()[2])}


def progress(units):
    whole = spliced = c = asm = 0
    for name in sorted(os.listdir(os.path.join(ROOT, 'src'))):
        if not name.endswith('.c'):
            continue
        unit = name[:-2]
        funcs = functions(f'build/src/{unit}.o')
        if unit in units:
            whole += len(funcs)
            continue
        kinds = {fn: path for path, fn in ASM.findall(read(f'src/{name}'))}
        n_cxx = sum(kinds.get(f) == 'build/cxx' for f in funcs)
        n_asm = sum(f in kinds and kinds[f] != 'build/cxx' for f in funcs)
        spliced += n_cxx
        asm += n_asm
        c += len(funcs) - n_cxx - n_asm
    total = whole + spliced + c + asm
    print(f'Game functions in src/*.c and whole C++ units: {total}')
    for label, n in (('C++, whole object', whole), ('C++, spliced', spliced), ('C', c), ('assembly', asm)):
        print(f'  {label:18} {n:5}  {100 * n / total:5.1f}%')


if __name__ == '__main__':
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    if args[0] == '--progress':
        progress(args[1:])
    else:
        sys.exit(1 if check(args) else 0)
