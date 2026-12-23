#!/usr/bin/env python3
"""Remove the C declarations a src/*.c file no longer needs.

    tools/cxx_trim.py src/FILE.c...

Run after tools/cxx_adopt.py has moved every C function of a file to src/cxx.
What stays: INCLUDE_ASM lines, comments, initialized data, the types that data
uses, and a declaration for each function it points to. A file that still has C functions is
left alone. Check with `make check` afterwards.
"""
import re
import sys

COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)
FUNCTION = re.compile(r'^(?!typedef|struct|extern|static)\w[^;{}()=]*\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)
HELPER = re.compile(r'^static [^;{}=]*\([^;{}]*\)\s*\{.*?^\}\n', re.M | re.S)
DECLARATION = re.compile(
    r'^(#[^\n]*|extern [^;=]*;|typedef (?:struct|union|enum)[^{;]*\{[^{}]*\}[^;{}]*;|typedef [^;{]*;'
    r'|(?!INCLUDE_ASM|asm|__asm)\w[\w *]*\([^{};=]*\)\s*;)[ \t]*\n', re.M)
POINTER = re.compile(r'(?:=\s*|[{,]\s*)(?:\(EntityCallback\)\s*)?&?([A-Za-z_]\w*)\s*(?=[;,}])')

CONDITIONAL = re.compile(r'^#if.*?^#endif[^\n]*\n', re.M | re.S)
DATA = re.compile(r'^\w[\w *]*?\b\w+(?:\[[^\]]*\])*\s*(?:asm\("\w+"\))?\s*=', re.M)


def blank(text):
    return COMMENT.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


def trim(path):
    text = open(path).read()
    before = text.count('\n')
    text = text.replace('\\\n', '\\\x01')        # keep a macro on one line
    # An #if around data has to stay with it.
    text = CONDITIONAL.sub(lambda m: re.sub(r'^#', '\x02', m[0], flags=re.M) if DATA.search(blank(m[0])) else m[0], text)
    left = FUNCTION.findall(blank(text))
    if left:
        return f'{path}: still has C functions: {" ".join(left)}'
    for m in reversed(list(HELPER.finditer(blank(text)))):
        text = text[:m.start()] + text[m.end():]
    found = list(DECLARATION.finditer(blank(text)))
    data = blank(text)
    for m in reversed(found):
        data = data[:m.start()] + data[m.end():]
    data = re.sub(r'^INCLUDE_ASM[^\n]*\n', '', data, flags=re.M)
    kept = []
    for m in reversed(found):
        alias = re.search(r'(\w+)\s*;\s*$', m[0]) if m[0].startswith('typedef') else None
        if alias and re.search(rf'\b{alias[1]}\b', data):
            kept.insert(0, text[m.start():m.end()])
        text = text[:m.start()] + text[m.end():]
    defined = set(re.findall(r'^\w[\w *]*?\b(\w+)(?:\[[^\]]*\])*\s*(?:asm\("\w+"\))?\s*=', data, re.M))
    names = [n for n in dict.fromkeys(POINTER.findall(data)) if n not in defined and n != 'NULL' and not re.match('(SPR|FX|UI)_', n)]
    prologue = '#include "common.h"\n'
    if re.search(r'\bEntity(Callback)?\b', data):
        prologue += '#include "Game/entity.h"\n'
    if re.search(r'\b(SPR|FX|UI)_[A-Z]', data):
        prologue += '#include "Game/asset_ids.h"\n'
    prologue += ''.join(['\n', *kept]) + ''.join(f'extern void {n}();\n' for n in names)
    out = prologue + '\n' + text.lstrip('\n')
    out = re.sub(r'\n{3,}', '\n\n', out.replace('\x01', '\n').replace('\x02', '#'))
    open(path, 'w').write(out)
    return f'{path}: {before} -> {out.count(chr(10))} lines'


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        print(trim(name))
