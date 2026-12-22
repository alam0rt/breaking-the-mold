#!/usr/bin/env python3
"""Turn a maspsx'd cc1plus .s into one includable .s per function.

Usage: cxx_functions.py SOURCE.cc IN.s OUTDIR

The original game was C++, but the translation units in src/ are still C. This
lets a function be written in C++ (src/cxx/*.cc) and dropped into its C file at
the right place with INCLUDE_ASM("build/cxx", Func).

- Local labels are renamed so they cannot collide with the including file's.
- Pooled member-pointer literals ($LCn) are pointed at the existing small-data
  symbols named by "@const <function> <symbol>" lines in the source. A literal
  with no such line is an error, not a silent extra constant.
"""
import os
import re
import sys


def main():
    source, asm_path, outdir = sys.argv[1:4]
    consts = dict(re.findall(r'@const\s+(\w+)\s+(\w+)', open(source).read()))
    text = open(asm_path).read()

    literals = {}
    pattern = r'^(\$LC\d+):\s*\n\s*\.(?:half|short)\s+0\s*\n\s*\.(?:half|short)\s+(?:-1|65535|0xffff)\s*\n\s*\.word\s+(\w+)'
    for label, func in re.findall(pattern, text, re.M):
        if func not in consts:
            sys.exit(f'{source}: no "@const {func} <symbol>" for {label}')
        literals[label] = consts[func]

    os.makedirs(outdir, exist_ok=True)
    found = re.findall(r'^\s*\.ent\s+(\w+).*?^\s*\.end\s+\1', text, re.M | re.S)
    if not found:
        sys.exit(f'{asm_path}: no functions found')
    for func in found:
        body = re.search(rf'^\s*\.ent\s+{func}\b.*?^\s*\.end\s+{func}\b.*?$', text, re.M | re.S)[0]
        body = re.sub(r'\$LC\d+', lambda m: literals[m[0]], body)
        body = re.sub(r'\$L(\w+)', rf'$Lcxx_{func}_\1', body)
        with open(os.path.join(outdir, func + '.s'), 'w') as f:
            f.write(f'.set reorder\n.set at\n.globl {func}\n{body}\n')


if __name__ == '__main__':
    main()
