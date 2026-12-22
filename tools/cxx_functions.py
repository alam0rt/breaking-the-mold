#!/usr/bin/env python3
"""Turn a maspsx'd cc1plus .s into one includable .s per function.

Usage: cxx_functions.py SOURCE.cc IN.s OUTDIR

The original game was C++, but the translation units in src/ are still C. This
lets a function be written in C++ (src/cxx/*.cc) and dropped into its C file at
the right place with INCLUDE_ASM("build/cxx", Func).

Comment lines in the source tell it how compiler names map to project symbols:

  @symbol <compiler name> <symbol>
      Rename a mangled name. A destructor is _._<len><Class> and a vtable is
      _vt.<len><Class>, e.g. "@symbol _vt.6Entity g_EntityVtable_Destroyed".
  @const <function> <symbol>
      Point a pooled &Class::Method literal ($LCn) at the existing small-data
      symbol. A literal used without such a line is an error, not a silent
      extra constant.

Functions left with a mangled name (out-of-line copies of inline methods) are
skipped. Local labels are renamed so they cannot collide with the C file's.
"""
import os
import re
import sys


def main():
    source, asm_path, outdir = sys.argv[1:4]
    src = open(source).read()
    consts = dict(re.findall(r'@const\s+(\S+)\s+(\w+)', src))
    symbols = dict(re.findall(r'@symbol\s+(\S+)\s+(\w+)', src))
    text = open(asm_path).read()
    for old in sorted(symbols, key=len, reverse=True):
        text = re.sub(rf'(?<![\w.$]){re.escape(old)}(?![\w.$])', symbols[old], text)

    literals = {}
    pattern = r'^(\$LC\d+):\s*\n\s*\.(?:half|short)\s+0\s*\n\s*\.(?:half|short)\s+(?:-1|65535|0xffff)\s*\n\s*\.word\s+(\S+)'
    for label, func in re.findall(pattern, text, re.M):
        literals[label] = consts.get(func)

    os.makedirs(outdir, exist_ok=True)
    bodies = re.findall(r'^(\s*\.ent\s+(\S+).*?^\s*\.end\s+\2\s*?$)', text, re.M | re.S)
    if not bodies:
        sys.exit(f'{asm_path}: no functions found')
    for body, func in bodies:
        if not re.fullmatch(r'\w+', func) or '__' in func:
            continue
        for label in set(re.findall(r'\$LC\d+', body)):
            if not literals.get(label):
                sys.exit(f'{source}: {func} uses literal {label} with no "@const <function> <symbol>"')
            body = re.sub(re.escape(label) + r'\b', literals[label], body)
        body = re.sub(r'\$L(\w+)', rf'$Lcxx_{func}_\1', body)
        with open(os.path.join(outdir, func + '.s'), 'w') as f:
            f.write(f'.set reorder\n.set at\n.globl {func}\n{body}\n')


if __name__ == '__main__':
    main()
