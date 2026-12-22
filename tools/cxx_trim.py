#!/usr/bin/env python3
"""Remove the C declarations a src/*.c file no longer needs.

    tools/cxx_trim.py src/FILE.c...

Run after tools/cxx_adopt.py has moved every C function of a file to src/cxx.
What stays: INCLUDE_ASM lines, comments, initialized data, and a declaration
for each function that the data points to. A file that still has C functions is
left alone. Check with `make check` afterwards.
"""
import re
import sys

COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)
FUNCTION = re.compile(r'^(?!typedef|struct|extern)\w[^;{}()=]*\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)
DATA = re.compile(r'^(?!extern|typedef|INCLUDE_ASM|#)\w[^;{}()]*(?:asm\("\w+"\))?\s*=\s*|^(?:__)?asm(?:__)?\s*\(', re.M)
DECLARATION = re.compile(
    r'^(#[^\n]*|extern [^;]*;|typedef (?:struct|union|enum)[^{;]*\{[^{}]*\}[^;{}]*;|typedef [^;{]*;'
    r'|(?!INCLUDE_ASM)\w[\w *]*\([^{};]*\)\s*;)[ \t]*\n', re.M | re.S)


def trim(path):
    text = open(path).read()
    text = text.replace('\\\n', '\\\x01')        # keep a macro on one line
    code = COMMENT.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    left = FUNCTION.findall(code)
    if left:
        return f'{path}: still has C functions: {" ".join(left)}'
    first = DATA.search(code)
    end = first.start() if first else len(text)
    head, data = text[:end], text[end:]
    for m in reversed(list(DECLARATION.finditer(code[:end]))):
        head = head[:m.start()] + head[m.end():]
    names = dict.fromkeys(re.findall(r'\(EntityCallback\)\s*&?(\w+)', data))
    prologue = '#include "common.h"\n'
    if 'EntityCallback' in data:
        prologue += '#include "Game/entity.h"\n'
    head += ''.join(f'extern void {n}();\n' for n in names)
    out = prologue + '\n' + head.lstrip('\n') + data
    out = re.sub(r'\n{3,}', '\n\n', out.replace('\x01', '\n'))
    before = text.count('\n') + text.count('\x01')
    open(path, 'w').write(out)
    return f'{path}: {before} -> {out.count(chr(10))} lines'


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        print(trim(name))
