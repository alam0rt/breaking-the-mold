#!/usr/bin/env python3
"""Names of the C++ compiler's symbols in this project.

Usage: cxx_symbols.py [NAMES...]

The C++ in src/cxx is compiled whole, and gcc 2.7.2 names what it makes in its
own way: _._6Player is ~Player, _vt.6Player its vtable. The rest of the project,
the PC port and Ghidra know those functions by the names in symbol_addrs.txt.
A method is simply Class_Method there (see by_rule). tools/cxx_symbols.txt has
everything else, a section for each source file: constructors, destructors,
vtables, overloaded methods, and the copies a file has of methods written inside
their class. The PC port needs those listed: C code and vtables use the copies.

    [player]
    _._6Player Player_dtor
    _vt.6Player D_80011AB4 32               (a vtable also has its size)

Run without arguments, this writes the file again from the last matching build:
each symbol of a unit has an address there, and symbol_addrs.txt the name for
it. The section [elsewhere] is kept by hand: functions outside those files. A
name that symbol_addrs.txt lacks is kept from the old file, or taken from the
files given ("address type name" lines, as nm prints).
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIST = os.path.join(ROOT, 'tools/cxx_symbols.txt')


def load():
    """{unit: {compiler's name: (project's name, size or None)}}"""
    units, here = {}, None
    if not os.path.exists(LIST):
        return units
    for line in open(LIST):
        line = line.split('#')[0].split()
        if not line:
            continue
        if line[0][0] == '[':
            here = units.setdefault(line[0][1:-1], {})
        else:
            here[line[0]] = (line[1], int(line[2]) if len(line) > 2 else None)
    return units


def by_rule(name):
    """Class_Method for the compiler's name of a method, or None."""
    m = re.match(r'([A-Za-z]\w*?)__(\d+)([A-Za-z]\w*)$', name)
    return m and len(m[3]) >= int(m[2]) and f'{m[3][:int(m[2])]}_{m[1]}' or None


def variables():
    """{variable of a C++ file: its address}, from the last part of symbol_addrs.txt"""
    text = open(os.path.join(ROOT, 'symbol_addrs.txt')).read().split('// Variables of the C++ files.')[1]
    return {name: int(address, 16) for name, address in re.findall(r'^(\w+) = 0x(\w+);', text, re.M)}


def names(unit):
    """The names that hold in one source file: its own, then every other file's.

    Each file has copies of its own of what EntityBase has inline, so a name
    that two files give to different functions says nothing about a third."""
    units, out, clash = load(), {}, set()
    for symbols in units.values():
        for old, (new, _) in symbols.items():
            if out.setdefault(old, new) != new:
                clash.add(old)
    for old in clash:
        del out[old]
    out.update({old: new for old, (new, _) in units.get(unit, {}).items()})
    return out


def main():
    units = sorted(f[:-3] for f in os.listdir(os.path.join(ROOT, 'src/cxx')) if f.endswith('.cc'))
    known = {}
    for path in sys.argv[1:]:
        for line in open(path):
            f = line.split()
            if len(f) == 3 and not f[2].endswith('.NON_MATCHING'):
                known.setdefault(int(f[0], 16), f[2])
    for line in open(os.path.join(ROOT, 'symbol_addrs.txt')):
        m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)', line)
        if m:
            known[int(m[2], 16)] = m[1]
    placed = {}
    for m in re.finditer(r'^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+build/src/(\w+)\.o$',
                         open(os.path.join(ROOT, 'build/SLES_010.90.map')).read(), re.M):
        if int(m[3], 16):
            placed[m[4], m[1]] = int(m[2], 16)
    old, out, missing = load(), {}, []
    for unit in units:
        section = out[unit] = []
        source = open(os.path.join(ROOT, f'src/cxx/{unit}.cc')).read()
        with tempfile.NamedTemporaryFile(suffix='.o') as obj:
            text = open(os.path.join(ROOT, f'build/cxx/{unit}.maspsx.s')).read()
            subprocess.run(['mipsel-unknown-linux-gnu-as', '-EL', '-march=r3000', '-mtune=r3000', '-G8', '-O1', '-no-pad-sections',
                            f'-I{ROOT}/include', '-o', obj.name], check=True, text=True,
                           input=re.sub(r'^\s*\.extern\s.*\n', '', text, flags=re.M))     # as in cxx_rename.py
            table = subprocess.run(['mipsel-unknown-linux-gnu-objdump', '-t', obj.name],
                                   check=True, capture_output=True, text=True).stdout
        found = []
        for line in table.splitlines():
            m = re.match(r'([0-9a-f]{8}) (.{7}) (\.\w+)\s+([0-9a-f]+)\s+(\S+)$', line)
            if m and m[3] in ('.text', '.rodata') and '$' not in m[5] and m[5] not in (m[3], '__gnu_compiled_cplusplus', 'gcc2_compiled.'):
                found.append((placed[unit, m[3]] + int(m[1], 16), m[5]))
        for address, name in sorted(set(found)):
            size = None
            if name.startswith('_vt.'):
                body = re.search(rf'^{re.escape(name)}:\n(.*?)(?=^[\w.$]+:|^\s*\.(?:globl|text|sdata|data|rdata|section)|\Z)', text, re.M | re.S)[1]
                size = sum({'word': 4, 'half': 2, 'short': 2, 'byte': 1}.get(d, 0) for d in re.findall(r'^\s*\.(\w+)', body, re.M))
                new = known.get(address, f'D_{address:08X}')
            else:
                new = known.get(address) or old.get(unit, {}).get(name, (None,))[0]
            if new is None and re.fullmatch(r'\w+', name) and not re.search(r'__[\dF]', name):
                continue                    # not a name the compiler made up
            if new is None:
                missing.append(f'{unit}: {name} at {address:#x}')
            elif new == by_rule(name) and re.search(rf'\b{new.replace("_", "::", 1)}\s*\(', source):
                continue                    # the rule is enough for it
            elif new != name:
                section.append((name, new, size))
    made = {name for section in out.values() for name, _, _ in section}
    out['elsewhere'] = [(name, new, size) for name, (new, size) in old.get('elsewhere', {}).items() if name not in made]
    if missing:
        sys.exit('no project name for:\n  ' + '\n  '.join(missing))
    with open(LIST, 'w') as f:
        f.write("# The C++ compiler's names and the project's, by source file.\n# Written by tools/cxx_symbols.py; see there.\n")
        for unit, section in out.items():
            if section:
                f.write(f'\n[{unit}]\n' + ''.join(' '.join(map(str, filter(None, s))) + '\n' for s in section))
    print(sum(map(len, out.values())), 'names')


if __name__ == '__main__':
    main()
