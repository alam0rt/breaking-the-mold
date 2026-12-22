#!/usr/bin/env python3
"""Replace C bodies with the C++ that matches the same functions.

Usage: cxx_adopt.py src/FILE.c src/cxx/FILE.cc

Every function that tools/cxx_check.py reports as MATCH and that src/FILE.c
still defines in C becomes INCLUDE_ASM("build/cxx", ...). The comment above it
stays. Declarations only the old body needed are left for you to remove.
"""
import os
import re
import subprocess
import sys


def main():
    path, cc = sys.argv[1:3]
    check = subprocess.run([sys.executable, os.path.join(os.path.dirname(__file__), 'cxx_check.py'), cc],
                           capture_output=True, text=True).stdout
    text = open(path).read()
    done = []
    for name in re.findall(r'^\s*MATCH (\w+):', check, re.M):
        found = list(re.finditer(rf'^(?!extern|typedef)[A-Za-z_][\w \t*]*?\b{name}\([^;{{}}]*\)\s*\{{.*?^\}}\n', text, re.M | re.S))
        if len(found) != 1:
            continue
        m = found[0]
        text = text[:m.start()] + f'INCLUDE_ASM("build/cxx", {name}); /* {cc} */\n' + text[m.end():]
        done.append(name)
    open(path, 'w').write(text)
    print(f'{path}: {len(done)} functions now come from {cc}: {" ".join(done)}')


if __name__ == '__main__':
    main()
