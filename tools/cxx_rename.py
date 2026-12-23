#!/usr/bin/env python3
"""Give the symbols of a compiled C++ file the names the rest of the project uses.

Usage: cxx_rename.py UNIT IN.s > OUT.s

IN.s is what gcc 2.7.2's cc1plus made of src/cxx/UNIT.cc, after maspsx.
tools/cxx_symbols.py says what each of the compiler's names is called.
"""
import re
import sys

import cxx_symbols


def main():
    unit, path = sys.argv[1:]
    symbols = cxx_symbols.names(unit)
    with open(path) as f:
        text = f.read()
    text = re.sub(r'(?<![\w.$])[\w.$]+(?![\w.$])', lambda m: symbols.get(m[0]) or cxx_symbols.by_rule(m[0]) or m[0], text)
    # cc1plus gives the size of each extern variable, which makes GNU as reach
    # small ones through $gp. The ROM does that only within the defining file.
    text = re.sub(r'^\s*\.extern\s.*\n', '', text, flags=re.M)
    # The original assembler filled each file's sections up to a word.
    fill = ''.join(f'\n\t{s}\n\t.align\t2\n' for s in ('.section .rodata', '.sdata', '.data'))
    sys.stdout.write(text + fill)


if __name__ == '__main__':
    main()
