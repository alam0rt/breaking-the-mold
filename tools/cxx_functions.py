#!/usr/bin/env python3
"""Turn a maspsx'd cc1plus .s into one includable .s per function.

Usage: cxx_functions.py SOURCE.cc IN.s OUTDIR
       cxx_functions.py SOURCE.cc IN.s --whole > OUT.s

Whole objects need only symbol names reconciled with the mixed-language
link. Keep all compiler sections and local functions, including switches.

The original game was C++, but the translation units in src/ are still C. This
lets a function be written in C++ (src/cxx/*.cc) and dropped into its C file at
the right place with INCLUDE_ASM("build/cxx", Func).

Comment lines in the source tell it how compiler names map to project symbols:

  @symbol <compiler name> <symbol>
      Rename a mangled name that tools/cxx_symbols.txt does not have. A destructor is _._<len><Class> and a vtable is
      _vt.<len><Class>, e.g. "@symbol _vt.6Entity g_EntityVtable_Destroyed".
  @const <function> <symbol>
      Point a pooled &Class::Method literal ($LCn) at the existing small-data
      symbol. A literal used without such a line is an error, not a silent
      extra constant.
      Also covers a function's only other literal (an initialised local table).
  @switch <function> <jtbl symbol>
      Use the switch table that splat extracted into asm/data instead of the
      compiler's own. The case labels its entries name are defined in the
      function, so a wrong case order changes the table and fails the SHA1.
      One line per switch, in the order they appear in the function.

Functions left with a mangled name (out-of-line copies of inline methods) are
skipped. Local labels are renamed so they cannot collide with the C file's.
"""
import glob
import os
import re
import struct
import sys

import cxx_symbols

ROM = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'bin/SLES_010.90')
TABLE = r'^\s*\.section\s+\.rodata\s*\n(?:\s*\.align\s+\d+\s*\n|\s*\n)*(\$L\w+):\s*\n((?:\s*\.word\s+\$L\w+[ \t]*\n|[ \t]*\n)+)\s*\.text[ \t]*$'


def same_place(body, a, b):
    """True if only labels and blank lines separate labels a and b."""
    at = sorted(body.index(f'\n{x}:') for x in (a, b))
    return all(re.fullmatch(r'\s*(\$L\w+:)?\s*', line) for line in body[at[0]:at[1]].split('\n'))


def use_rom_tables(body, func, tables):
    """Replace each compiled switch table by the ROM's, see @switch."""
    found = list(re.finditer(TABLE, body, re.M))
    if len(found) != len(tables):
        sys.exit(f'{func} has {len(found)} switch tables but {len(tables)} "@switch" lines')
    body = re.sub(TABLE, '', body, flags=re.M)
    names = {}
    for m, symbol in zip(found, tables):
        cases = re.findall(r'\$L\w+', m[2])
        with open(ROM, 'rb') as f:
            f.seek(int(symbol.split('_')[-1], 16) - 0x80010000 + 0x800)
            entries = struct.unpack(f'<{len(cases)}I', f.read(4 * len(cases)))
        for case, addr in zip(cases, entries):
            first = names.setdefault(addr, case)
            if first != case and not same_place(body, first, case):
                sys.exit(f'{func}: {symbol} sends two different cases to {addr:#x}')
        body = re.sub(re.escape(m[1]) + r'(?!\w)', symbol, body)
    for addr, case in names.items():
        label = f'.L{addr:08X}'
        body = re.sub(rf'^{re.escape(case)}:', f'.globl {label}\n{label}:\n{case}:', body, flags=re.M)
    return body


def check_notes(source, src):
    """A mistyped line would otherwise be ignored and its function lost."""
    for line in re.findall(r'^ \* (@\w+.*)$', src, re.M):
        if not re.fullmatch(r'@(symbol|const|switch)\s+\S+\s+\w+\s*', line):
            sys.exit(f'{source}: expected "@symbol|@const|@switch <name> <symbol>", got "{line}"')


def main():
    source, asm_path, outdir = sys.argv[1:4]
    src = open(source).read()
    check_notes(source, src)
    consts = dict(re.findall(r'@const\s+(\S+)\s+(\w+)', src))
    switches = re.findall(r'@switch\s+(\S+)\s+(\w+)', src)
    symbols = cxx_symbols.names(os.path.basename(source)[:-3])
    symbols.update(re.findall(r'@symbol\s+(\S+)\s+(\w+)', src))
    text = open(asm_path).read()
    text = re.sub(r'(?<![\w.$])[\w.$]+(?![\w.$])', lambda m: symbols.get(m[0], m[0]), text)

    literals = {}
    pattern = r'^(\$LC\d+):\s*\n\s*\.(?:half|short)\s+0\s*\n\s*\.(?:half|short)\s+(?:-1|65535|0xffff)\s*\n\s*\.word\s+(\S+)'
    for label, func in re.findall(pattern, text, re.M):
        literals[label] = consts.get(func)
    if outdir == '--whole':
        # Preserve the names the per-function checker uses for the pooled
        # constants, without substituting external data for their definitions.
        text = re.sub(r'\$LC\d+\b', lambda m: literals.get(m[0]) or m[0], text)
        # cc1plus gives the size of each extern variable, which makes GNU as reach
        # small ones through $gp. The ROM does that only within the defining file.
        text = re.sub(r'^\s*\.extern\s.*\n', '', text, flags=re.M)
        # The original assembler filled each file's sections up to a word.
        sys.stdout.write(text + '\n\t.sdata\n\t.align\t2\n\t.data\n\t.align\t2\n')
        return

    # A function's only other literal, such as an initialised local table.
    for body, func in re.findall(r'^(\s*\.ent\s+(\S+).*?^\s*\.end\s+\2\s*?$)', text, re.M | re.S):
        labels = set(re.findall(r'\$LC\d+', body))
        if func in consts and len(labels) == 1:
            literals.setdefault(labels.pop(), consts[func])

    os.makedirs(outdir, exist_ok=True)
    bodies = re.findall(r'^(\s*\.ent\s+(\S+).*?^\s*\.end\s+\2\s*?$)', text, re.M | re.S)
    if not bodies:
        sys.exit(f'{asm_path}: no functions found')
    made, origin = set(), f'# From {source}\n'
    for body, func in bodies:
        if not re.fullmatch(r'\w+', func) or '__' in func:
            continue
        for label in set(re.findall(r'\$LC\d+', body)):
            if not literals.get(label):
                sys.exit(f'{source}: {func} uses literal {label} with no "@const <function> <symbol>"')
            body = re.sub(re.escape(label) + r'\b', literals[label], body)
        body = use_rom_tables(body, func, [t for f, t in switches if f == func])
        body = re.sub(r'\$L(\w+)', rf'$Lcxx_{func}_\1', body)
        # maspsx numbers its division labels by line, so two files can share one.
        body = re.sub(r'(\.L_(?:NOT_DIV_BY_ZERO|DIV_BY_POSITIVE_SIGN)_\d+)', rf'\1_{func}', body)
        with open(os.path.join(outdir, func + '.s'), 'w') as f:
            f.write(f'{origin}.set reorder\n.set at\n.globl {func}\n{body}\n')
        made.add(func + '.s')
    # Otherwise a function this file no longer has would still link from the last build.
    for path in glob.glob(os.path.join(outdir, '*.s')):
        if os.path.basename(path) not in made:
            with open(path, errors='replace') as f:
                stale = f.readline() == origin
            if stale:
                os.remove(path)


if __name__ == '__main__':
    main()
